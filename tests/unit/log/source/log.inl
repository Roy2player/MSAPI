/**************************
 * @file        log.inl
 * @date        2026-12-29
 * @author      msapi.info@mail.ru
 * @copyright   © 2021–2026 Maksim Andreevich Leonov
 *
 * This file is part of MSAPI.
 * License: see LICENSE.md
 * Contributor terms: see CONTRIBUTING.md
 *
 * This software is licensed under the Polyform Noncommercial License 1.0.0.
 * You may use, copy, modify, and distribute it for noncommercial purposes only.
 *
 * For commercial use, please contact: msapi.info@mail.ru
 *
 * Required Notice: MSAPI, copyright © 2021–2026 Maksim Andreevich Leonov, msapi.info@mail.ru
 *
 * @brief Unit tests for the logger and its circular queue.
 *
 * 1. Closing a full ring waits for the remaining parts of an accepted message across counter wraparound.
 * 2. The logger protects its settings, drains concurrent writers on stop and restarts with a clean queue.
 * 3. The logger drains both destinations on destruction.
 * 4. Logging macros evaluate arguments only for enabled levels.
 * 5. Queue admission, UTF-8 boundaries and formatting errors preserve record order and actions.
 * 6. Direct output remains available when both buffered destinations are disabled.
 * 7. The logger handles both throwing and nonthrowing console errors and preserves the caller's settings.
 * 8. A write failure closes the file immediately and a restart restores file output.
 * 9. A console callback on the reader cannot stop its logger during startup or shutdown.
 * 10. Level names, record prefixes, read actions and exception descriptions retain their expected text.
 * 11. Accessing ring storage preserves tickets and partially allocated rings release their buffers.
 * 12. Wait statistics accumulate counts and nanoseconds across calls.
 * 13. Only the daily timer rotates the file, after the reader prints the rotation record.
 * 14. The last lap hands each slot to ticket zero, including rings with a partial last lap.
 */

#ifndef MSAPI_UNIT_TEST_LOG_INL
#define MSAPI_UNIT_TEST_LOG_INL

#include "../../../../library/source/help/log.inl"
#include "../../../../library/source/test/test.inl"
#include <algorithm>
#include <barrier>
#include <chrono>
#include <filesystem>
#include <limits>
#include <semaphore>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace MSAPI {

namespace Test {

namespace Unit {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

// Declared in log.inl for access to the daily timer callback.

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
Free
---------------------------------------------------------------------------------*/

FORCE_INLINE [[nodiscard]] bool Logger(const std::string& path)
{
	LOG_INFO("MSAPI UNIT TEST Log");

	MSAPI::Test::Test t;
	using TestLogger = Log::Logger<1, 128, 64, 1024>;
	static_assert(std::is_nothrow_default_constructible_v<TestLogger>);
	static_assert(std::is_nothrow_destructible_v<TestLogger>);
	static_assert(requires(TestLogger& logger, std::string_view text, std::format_string<int32_t> pattern) {
		{ logger.Start("Test", text) } noexcept;
		{ logger.Stop() } noexcept;
		{ logger.IsRunning() } noexcept;
		{ logger.SetLevel(logger.GetLevel()) } noexcept;
		{ logger.SetToFile(logger.GetToFile()) } noexcept;
		{ logger.SetToConsole(logger.GetToConsole()) } noexcept;
		{ logger.SetDoSeparateDays(logger.GetDoSeparateDays()) } noexcept;
		{ logger.WriteToConsole(text) } noexcept;
		{ logger.Write<Log::DIRECTLY>(Log::Level::Info, text, text) } noexcept;
		{ logger.Write<Log::DIRECTLY>(Log::Level::Info, text, pattern, 42) } noexcept;
		{ logger.Write<Log::TO_BUFFER>(Log::Level::Info, text, text) } noexcept;
		{ logger.Write<Log::TO_BUFFER>(Log::Level::Info, text, pattern, 42) } noexcept;
	});

	const std::string message(/*size=*/1024, '~');
	const auto readFile{ [&path](const std::string& file) -> std::string {
		std::ifstream stream{ path + file };
		return { std::istreambuf_iterator<char>{ stream }, std::istreambuf_iterator<char>{} };
	} };
	const auto readLog{ [&path, &readFile](const std::string_view name) -> std::string {
		std::vector<std::string> files;
		if (!IO::List<IO::FileType::Regular>(files, path.c_str())) {
			return {};
		}
		const auto file{ std::ranges::find_if(files, [name](const auto& entry) { return entry.starts_with(name); }) };
		if (file == files.end()) {
			return {};
		}
		return readFile(*file);
	} };

	// Reproduce a drained queue just before its final reservation for each slot.
	const auto seedLastLap{ []<uint64_t Count>(Log::Buffers<Count, 128, 64>& buffers, auto& reader) noexcept {
		constexpr auto last{ std::numeric_limits<uint64_t>::max() };
		constexpr auto first{ last - (Count - 1) };
		// Friend access. No reader or writer has started yet.
		buffers.m_accessor.m_counter.store(first, std::memory_order_relaxed);
		reader.m_counter.store(first, std::memory_order_relaxed);
		for (uint64_t index{}; index < Count; ++index) {
			auto& slot{ reader.GetElements()[index] };
			// Friend access. Count the previous visits to this slot independently of the handoff formula.
			const auto ticket{ (last - index) / Count };
			slot.m_turn.store(ticket, std::memory_order_relaxed);
			slot.m_writesCounter.store(ticket, std::memory_order_relaxed);
		}
	} };

	// 1. Hold the first part while closing the queue. The next part must reuse the slot with ticket zero.
	{
		using Slot = Log::Buffer<128, 64>;
		Log::Buffers<1, 128, 64> buffers;
		Log::CircleContainer<Slot, 1>::Accessor reader{ buffers.GetContainer() };
		Log::WaitStatistics waits;
		RETURN_IF_FALSE(t.Assert(buffers.Allocate(), true, "Allocate a single slot"));
		seedLastLap(buffers, reader);
		buffers.SetRunning(true);

		std::binary_semaphore closing{ 0 };
		std::binary_semaphore closed{ 0 };
		std::jthread closer;
		std::jthread writer{ [&buffers, &message]() {
			buffers.Write(Log::ReadAction::Rotate, Log::Level::Info, "writer", std::string_view{ message });
		} };

		bool closedEarly{};
		uint64_t bytes{};
		while (true) {
			auto& slot{ reader.GetCurrent<Log::UNSYNCED>() };
			const Slot::ReadGuard guard{ slot, waits };
			if (reader.GetCounter() == 0) {
				closer = std::jthread{ [&buffers, &closing, &closed]() {
					closing.release();
					buffers.SetRunning(false);
					closed.release();
				} };
				closing.acquire();
				closedEarly = closed.try_acquire_for(std::chrono::milliseconds{ 10 });
			}

			const std::string_view record{ slot.GetBuffer(), slot.GetSize() };
			bytes += static_cast<uint64_t>(std::ranges::count(record, '~'));
			if (slot.GetAction() == Log::ReadAction::Rotate) {
				break;
			}
		}

		writer.join();
		closer.join();
		RETURN_IF_FALSE(t.Assert(closedEarly, false, "Closing waits while a writer needs the occupied slot"));
		RETURN_IF_FALSE(t.Assert(bytes, message.size(), "All message parts were published"));
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, "late", std::string_view{ message });
		RETURN_IF_FALSE(t.Assert(buffers.GetSkippedWritesCounter(), 1U, "Skip late write once per message"));
		RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), reader.GetCounter(), "No unread records"));
	}

	// 2. Race formatted writes with Stop(), then reuse the same ring for a separate log file.
	{
		TestLogger logger;
		RETURN_IF_FALSE(t.Assert(logger.IsRunning(), false, "New logger is stopped"));
		RETURN_IF_FALSE(t.Assert(logger.GetLevel(), Log::Level::Warning, "Default level is Warning"));
		RETURN_IF_FALSE(t.Assert(logger.GetToFile(), true, "File output is enabled by default"));
		RETURN_IF_FALSE(t.Assert(logger.GetToConsole(), false, "Console output is disabled by default"));
		RETURN_IF_FALSE(t.Assert(logger.GetDoSeparateDays(), false, "Daily rotation is disabled by default"));
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "early", "before start");
		RETURN_IF_FALSE(t.Assert(logger.Start("Writers", path), true, "Start the logger"));
		RETURN_IF_FALSE(t.Assert(logger.Start("Duplicate", path), false, "Reject a second start"));
		RETURN_IF_FALSE(t.Assert(logger.IsRunning(), true, "Original reader remains running"));
		RETURN_IF_FALSE(t.Assert(logger.SetToFile(false), false, "Cannot disable file output while running"));
		RETURN_IF_FALSE(t.Assert(logger.SetToConsole(true), false, "Cannot enable console output while running"));
		RETURN_IF_FALSE(t.Assert(logger.SetDoSeparateDays(true), false, "Cannot enable rotation while running"));
		RETURN_IF_FALSE(t.Assert(logger.SetToFile(true), true, "Accept unchanged file setting"));
		RETURN_IF_FALSE(t.Assert(logger.SetToConsole(false), true, "Accept unchanged console setting"));
		RETURN_IF_FALSE(t.Assert(logger.SetDoSeparateDays(false), true, "Accept unchanged rotation setting"));
		RETURN_IF_FALSE(t.Assert(logger.SetLevel(Log::Level::Error), true, "Change level while running"));
		RETURN_IF_FALSE(t.Assert(logger.SetLevel(Log::Level::Undefined), false, "Reject an undefined level"));
		RETURN_IF_FALSE(t.Assert(logger.SetLevel(Log::Level::Max), false, "Reject the level sentinel"));
		RETURN_IF_FALSE(t.Assert(logger.GetLevel(), Log::Level::Error, "Invalid levels leave the level unchanged"));

		// Seventeen live writers guarantee a collision among the sixteen groups, regardless of thread IDs.
		constexpr std::string_view markers{ "~^|@$%&*+=?!<>/[]" };
		std::array<std::jthread, markers.size()> writers;
		std::barrier start{ static_cast<int64_t>(writers.size() + 1) };
		for (uint64_t index{}; index < writers.size(); ++index) {
			writers[index] = std::jthread{ [&logger, &start, payload = std::string(message.size(), markers[index])]() {
				start.arrive_and_wait();
				logger.Write<Log::TO_BUFFER>(Log::Level::Info, "writer", std::string_view{ payload });
				start.arrive_and_wait();
				logger.Write<Log::TO_BUFFER>(Log::Level::Info, "writer", "{}", payload);
			} };
		}
		// Start all writers together, then race their second writes with Stop().
		start.arrive_and_wait();
		start.arrive_and_wait();
		logger.Stop();
		for (auto& writer : writers) {
			writer.join();
		}

		RETURN_IF_FALSE(t.Assert(logger.IsRunning(), false, "Stop joins the reader"));
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "late", "skipped");
		RETURN_IF_FALSE(t.Assert(logger.Start("Restart", path), true, "Restart the logger"));
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "next", "after restart");
		logger.Stop();

		for (const std::string_view name : { "Writers_", "Restart_" }) {
			const auto text{ readLog(name) };
			RETURN_IF_FALSE(t.Assert(text.empty(), false, "Read the log file"));
			RETURN_IF_FALSE(t.Assert(text.contains("Logger is stopping"), true, "Stop announcement present"));
			RETURN_IF_FALSE(t.Assert(text.contains("Diagnostic statistics:"), bool{ MSAPI_LOGGER_DIAGNOSTIC },
				"Diagnostic record follows the configured shutdown policy"));
			const auto markerPosition{ text.find(
				MSAPI_LOGGER_DIAGNOSTIC ? "Diagnostic statistics:" : "Logger is stopping") };
			RETURN_IF_FALSE(t.Assert(text.find("Logger is stopping") <= markerPosition, true,
				"Stop announcement precedes diagnostics when enabled"));
			RETURN_IF_FALSE(t.Assert(text.contains("early before start"), false, "Pre-start write was skipped"));
			RETURN_IF_FALSE(t.Assert(text.contains("late skipped"), false, "Stopped write was skipped"));
			if (name == "Writers_") {
				const auto first{ text.find(" writer ") };
				RETURN_IF_FALSE(t.Assert(first != std::string::npos, true, "Found the queued messages"));
				const auto records{ std::string_view{ text }.substr(first) };
				for (const auto marker : markers) {
					const auto bytes{ static_cast<uint64_t>(std::ranges::count(records, marker)) };
					RETURN_IF_FALSE(t.Assert(bytes == message.size() || bytes == 2 * message.size(), true,
						"Each writer published one or two complete messages"));
				}
				RETURN_IF_FALSE(t.Assert(text.rfind(" writer ") < markerPosition, true, "Marker follows payloads"));
			}
			else {
				RETURN_IF_FALSE(t.Assert(text.contains(" writer "), false, "No previous payload after restart"));
				RETURN_IF_FALSE(t.Assert(text.contains("after restart"), true, "Restarted logger accepts writes"));
			}
		}
	}

	// 3. The global test logger writes only to its file. Restore std::cout before making any assertions.
	{
		std::string name{ "Mirror test" };
		const auto directory{ std::string_view{ path }.substr(0, path.size() - 1) };
		std::stringbuf console;
		std::streambuf* previous{};
		bool started{};
		{
			TestLogger logger;
			RETURN_IF_FALSE(t.Assert(logger.SetToConsole(true), true, "Enable console output while stopped"));
			RETURN_IF_FALSE(t.Assert(logger.GetToConsole(), true, "Console output is enabled"));

			previous = std::cout.rdbuf(&console);
			logger.WriteToConsole("Console only");
			started = logger.Start(name, directory);
			logger.Write<Log::DIRECTLY>(Log::Level::Info, "direct", "plain");
			logger.Write<Log::DIRECTLY>(Log::Level::Info, "direct", "formatted {}", 42);
			logger.Write<Log::TO_BUFFER>(Log::Level::Info, "queued", "first");
			logger.Write<Log::TO_BUFFER>(Log::Level::Info, "queued", "last {}", 42);
		}
		std::cout.rdbuf(previous);

		RETURN_IF_FALSE(t.Assert(started, true, "Start with a directory without a trailing slash"));
		RETURN_IF_FALSE(t.Assert(name, "Mirror test", "Start preserves an lvalue name"));
		const auto text{ readLog("Mirror_test_") };
		RETURN_IF_FALSE(t.Assert(text.empty(), false, "Spaces in the file name become underscores"));
		RETURN_IF_FALSE(
			t.Assert(console.view(), "Console only\n" + text, "Both destinations share records and timestamps"));
		RETURN_IF_FALSE(t.Assert(text.contains(" direct plain.\n"), true, "Direct write bypasses the level"));
		RETURN_IF_FALSE(t.Assert(text.contains(" direct formatted 42.\n"), true, "Direct formatting"));
		const auto last{ text.find(" queued last 42.\n") };
		RETURN_IF_FALSE(t.Assert(last != std::string::npos, true, "Destructor drains the final queued record"));
		RETURN_IF_FALSE(t.Assert(text.find(" queued first.\n") < last, true, "Queued writes preserve FIFO order"));
		const auto stopped{ text.find("Logger is stopped, statistics:") };
		RETURN_IF_FALSE(
			t.Assert(stopped != std::string::npos && last < stopped, true, "Statistics follow the payload"));
	}

	// 4. The test runner sets the global level to Info.
	{
		RETURN_IF_FALSE(t.Assert(Log::IsLevelEnabled(Log::Level::Undefined), false, "Undefined is never enabled"));
		RETURN_IF_FALSE(t.Assert(Log::IsLevelEnabled(Log::Level::Error), true, "Lower levels are enabled"));
		uint64_t evaluations{};
		LOG_DEBUG("Disabled argument evaluation: {}", ++evaluations);
		LOG_PROTOCOL("Disabled argument evaluation: {}", ++evaluations);
		RETURN_IF_FALSE(t.Assert(evaluations, 0U, "Disabled macros skip argument evaluation"));
		LOG_INFO("Enabled argument evaluation: {}", ++evaluations);
		RETURN_IF_FALSE(t.Assert(evaluations, 1U, "The configured level evaluates its argument once"));
	}

	// 5. Publish synchronously and inspect each record before reusing its slot.
	{
		constexpr uint64_t bufferSize{ 128 };
		constexpr std::string_view place{ "utf8" };
		using Slot = Log::Buffer<bufferSize, 64>;
		Log::Buffers<3, bufferSize, 64> buffers;
		Log::CircleContainer<Slot, 3>::Accessor reader{ buffers.GetContainer() };
		Log::WaitStatistics waits;
		const auto read{ [&reader, &waits]() -> std::pair<std::string, Log::ReadAction> {
			uint64_t ticket{};
			auto& slot{ reader.GetCurrent<Log::UNSYNCED>(ticket) };
			// A missing record must fail the assertion instead of blocking the only thread.
			if (slot.GetWritesCounter() == ticket) {
				return {};
			}
			const Slot::ReadGuard guard{ slot, waits };
			return { std::string{ slot.GetBuffer(), slot.GetSize() }, slot.GetAction() };
		} };

		const auto oversized{ std::string_view{ message }.substr(0, bufferSize) };
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, place, oversized);
		RETURN_IF_FALSE(t.Assert(buffers.Allocate(), true, "Allocate the queue"));
		RETURN_IF_FALSE(t.Assert(buffers.Allocate(), true, "Allocation is idempotent"));
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, place, oversized);
		RETURN_IF_FALSE(t.Assert(buffers.GetSkippedWritesCounter(), 2U, "Skip once per message before startup"));
		RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), 0U, "Rejected messages publish no records"));
		buffers.SetRunning(true);

		// Measure the prefix so the boundary cases do not depend on the timestamp or thread ID width.
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, place, std::string_view{});
		const auto prefix{ read().first };
		RETURN_IF_FALSE(t.Assert(prefix.ends_with(" utf8 "), true, "An empty message publishes only the prefix"));
		RETURN_IF_FALSE(t.Assert(prefix.size() + 4 <= bufferSize, true, "A four-byte code point fits"));
		const auto capacity{ bufferSize - prefix.size() };
		const std::string exact(capacity, 'x');
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, place, std::string_view{ exact });
		RETURN_IF_FALSE(t.Assert(read().first.ends_with(exact), true, "Exact fit preserves the last byte"));
		RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), reader.GetCounter(), "Exact fit uses one slot"));

		constexpr std::format_string<std::string_view> pattern{ "{}" };
		for (const std::string_view symbol : { "é", "界", "🚀" }) {
			// Put the last byte of each code point just beyond the end of the first slot.
			const std::string head(capacity + 1 - symbol.size(), 'a');
			const auto payload{ head + std::string{ symbol } };
			for (const bool formatted : { false, true }) {
				if (formatted) {
					buffers.Write(
						Log::ReadAction::Rotate, Log::Level::Info, place, pattern, std::string_view{ payload });
				}
				else {
					buffers.Write(Log::ReadAction::Rotate, Log::Level::Info, place, std::string_view{ payload });
				}
				RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), reader.GetCounter() + 2, "Two records per split"));
				const auto [first, firstAction]{ read() };
				const auto [last, lastAction]{ read() };
				RETURN_IF_FALSE(t.Assert(firstAction, Log::ReadAction::Undefined, "No action on the first part"));
				RETURN_IF_FALSE(t.Assert(lastAction, Log::ReadAction::Rotate, "Only the last part requests rotation"));
				const auto shared{ first.substr(0, prefix.size()) };
				RETURN_IF_FALSE(t.Assert(first, shared + head, "First part ends before the UTF-8 code point"));
				RETURN_IF_FALSE(t.Assert(last, shared + std::string{ symbol },
					"Continuation repeats the prefix and keeps the code point intact"));
			}
		}
		RETURN_IF_FALSE(t.Assert(buffers.GetExceptionsCounter(), 0U, "Valid splits report no errors"));

		// With one byte left per slot, the first part fits but the next code point cannot be published.
		const std::string widePlace(place.size() + capacity - 1, 'p');
		buffers.Write(Log::ReadAction::Rotate, Log::Level::Info, widePlace, std::string_view{ "xé" });
		const auto [partial, partialAction]{ read() };
		RETURN_IF_FALSE(t.Assert(partial.ends_with(" x"), true, "Keep the part published before the error"));
		RETURN_IF_FALSE(t.Assert(partialAction, Log::ReadAction::Undefined, "The partial record has no action"));
		const auto [error, action]{ read() };
		RETURN_IF_FALSE(
			t.Assert(error.starts_with(Log::EXCEPTION_BEGINNING), true, "Report a code point that cannot fit"));
		RETURN_IF_FALSE(t.Assert(action, Log::ReadAction::Rotate, "An error record preserves the action"));

		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, oversized, std::string_view{ "discarded" });
		RETURN_IF_FALSE(t.Assert(
			read().first.starts_with(Log::EXCEPTION_BEGINNING), true, "Replace an oversized prefix with an error"));
		RETURN_IF_FALSE(t.Assert(buffers.GetExceptionsCounter(), 2U, "Count each failed message once"));

		// A negative dynamic width throws during formatting, after the writer reserves the slot.
		constexpr std::format_string<int32_t, int32_t> invalidWidth{ "{:{}}" };
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, place, invalidWidth, 42, /*width=*/-1);
		RETURN_IF_FALSE(
			t.Assert(read().first.starts_with(Log::EXCEPTION_BEGINNING), true, "Publish a formatting error"));
		RETURN_IF_FALSE(t.Assert(buffers.GetExceptionsCounter(), 3U, "Count a thrown formatting error once"));
		buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, place, std::string_view{ "recovered" });
		RETURN_IF_FALSE(t.Assert(read().first.ends_with(" recovered"), true, "Writes continue after a buffer error"));
		buffers.SetRunning(false);
		RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), reader.GetCounter(), "Every published record was read"));
		RETURN_IF_FALSE(t.Assert(waits.GetCounter(), 0U, "Reading published slots requires no waits"));
		RETURN_IF_FALSE(
			t.Assert(buffers.GetWriteWaitStatistics().GetCounter(), 0U, "Writing free slots requires no waits"));
	}

	// 6. The reader can run without an output destination. Direct writes still fall back to the console.
	{
		TestLogger logger;
		RETURN_IF_FALSE(t.Assert(logger.SetToFile(false), true, "Disable file output while stopped"));
		RETURN_IF_FALSE(t.Assert(logger.GetToFile(), false, "File output is disabled"));
		std::stringbuf console;
		auto* const previous{ std::cout.rdbuf(&console) };
		const auto invalidStart{ logger.Start("Disabled", /*parentDirectory=*/{}) };
		const auto started{ logger.Start("Disabled", path) };
		logger.Write<Log::TO_BUFFER>(Log::Level::Error, "disabled", "hidden");
		logger.Write<Log::DIRECTLY>(Log::Level::Info, "direct", "{:{}}", 42, /*width=*/-1);
		logger.Stop();
		logger.Write<Log::DIRECTLY>(Log::Level::Info, "stopped", "visible");
		logger.WriteToConsole("Unprefixed");
		std::cout.rdbuf(previous);

		RETURN_IF_FALSE(t.Assert(invalidStart, false, "Reject an empty parent directory"));
		RETURN_IF_FALSE(t.Assert(started, true, "Start with both destinations disabled after a rejected start"));
		std::vector<std::string> files;
		RETURN_IF_FALSE(t.Assert(IO::List<IO::FileType::Regular>(files, path.c_str()), true, "List log files"));
		RETURN_IF_FALSE(
			t.Assert(std::ranges::none_of(files, [](const auto& file) { return file.starts_with("Disabled_"); }), true,
				"Disabled file output creates no log"));
		RETURN_IF_FALSE(
			t.Assert(console.view().contains("disabled hidden"), false, "Disabled console skips queued output"));
		const auto exceptions{ console.view().find("Exceptions counter") };
		const auto count{ console.view().find(':', exceptions) };
		RETURN_IF_FALSE(t.Assert(count != std::string_view::npos && console.view().substr(count).starts_with(": 1\n"),
			true, "Shutdown statistics count the direct formatting exception once"));
		RETURN_IF_FALSE(t.Assert(console.view().ends_with(" stopped visible.\nUnprefixed\n"), true,
			"Direct and unprefixed console writes work after stop"));
	}

	// 7. An input-only buffer refuses writes. Restore the original stream before the test framework logs.
	{
		TestLogger logger;
		std::stringbuf readOnly{ std::ios::in };
		std::stringbuf recovered;
		auto* const previous{ std::cout.rdbuf(&readOnly) };
		logger.WriteToConsole("Rejected");
		const bool failed{ std::cout.fail() };
		std::cout.clear();
		const auto previousMask{ std::cout.exceptions() };
		constexpr auto mask{ std::ios::failbit | std::ios::badbit };
		std::cout.exceptions(mask);
		logger.WriteToConsole("Throws");
		const bool preserved{ std::cout.fail() && std::cout.exceptions() == mask };
		std::cout.exceptions(previousMask);
		std::cout.rdbuf(&recovered);
		logger.WriteToConsole("Recovered");
		std::cout.rdbuf(previous);

		RETURN_IF_FALSE(t.Assert(failed, true, "The logger preserves the console error state"));
		RETURN_IF_FALSE(t.Assert(preserved, true, "The logger catches stream exceptions and preserves the mask"));
		RETURN_IF_FALSE(t.Assert(recovered.view(), "Recovered\n", "The output lock is released after failure"));
	}

	// 8. Redirect only this logger's file to /dev/full to simulate a full disk.
	{
		TestLogger logger;
		RETURN_IF_FALSE(t.Assert(logger.Start("FailedWrite", path), true, "Start a file-only logger"));
		const auto prefix{ (std::filesystem::canonical(path) / "FailedWrite_").string() };
		int fd{ -1 };
		for (const auto& entry : std::filesystem::directory_iterator{ "/proc/self/fd" }) {
			std::error_code error;
			if (std::filesystem::read_symlink(entry.path(), error).native().starts_with(prefix)) {
				fd = std::stoi(entry.path().filename().string());
				break;
			}
		}

		RETURN_IF_FALSE(t.Assert(fd >= 0, true, "Find the open log file descriptor"));
		const IO::FileGuard full{ "/dev/full", O_WRONLY, /*mode=*/0 };
		RETURN_IF_FALSE(t.Assert(full.value >= 0, true, "Open /dev/full"));
		RETURN_IF_FALSE(t.Assert(dup2(full.value, fd), fd, "Redirect the log file to /dev/full"));

		std::stringbuf console;
		auto* const previous{ std::cout.rdbuf(&console) };
		// The message fills the stream buffer, forcing a write before Stop().
		logger.Write<Log::DIRECTLY>(Log::Level::Info, "direct", std::string_view{ message });
		const bool closed{ fcntl(fd, F_GETFD) == -1 && errno == EBADF };
		logger.Write<Log::DIRECTLY>(Log::Level::Info, "direct", "fallback {}", 42);
		logger.Stop();
		std::cout.rdbuf(previous);

		RETURN_IF_FALSE(t.Assert(closed, true, "A failed write closes the file before shutdown"));
		RETURN_IF_FALSE(
			t.Assert(console.view().contains("direct fallback 42"), true, "Direct output falls back to the console"));
		RETURN_IF_FALSE(t.Assert(
			console.view().contains("Exceptions counter            : 1\n"), true, "Count the failed write once"));
		RETURN_IF_FALSE(t.Assert(logger.Start("Recovered", path), true, "Restart after a file failure"));
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "queued", "file output restored");
		logger.Stop();
		RETURN_IF_FALSE(
			t.Assert(readLog("Recovered_").contains("queued file output restored"), true, "Write to the new file"));
	}

	// 9. Start() waits for the only slot and Stop() waits for the reader. Both hold the lifecycle lock.
	{
		struct StopOnWrite final : std::stringbuf {
			TestLogger& m_logger;

			explicit StopOnWrite(TestLogger& logger)
				: m_logger{ logger }
			{
			}

			[[nodiscard]] std::streamsize xsputn(const char* const data, const std::streamsize size) final
			{
				const std::string_view record{ data, static_cast<size_t>(size) };
				if (record.contains("Logging loop is started") || record.contains("Logger is stopping")) {
					m_logger.Stop();
				}
				return std::stringbuf::xsputn(data, size);
			}
		};

		TestLogger logger;
		RETURN_IF_FALSE(t.Assert(logger.SetToFile(false), true, "Disable file output"));
		RETURN_IF_FALSE(t.Assert(logger.SetToConsole(true), true, "Enable the console callback"));
		StopOnWrite console{ logger };
		auto* const previous{ std::cout.rdbuf(&console) };
		const bool started{ logger.Start("ReaderStop", path) };
		const bool running{ logger.IsRunning() };
		logger.Stop();
		std::cout.rdbuf(previous);

		RETURN_IF_FALSE(t.Assert(started && running, true, "The reader rejects its own stop request"));
		RETURN_IF_FALSE(t.Assert(console.view().contains("Exceptions counter            : 2\n"), true,
			"Reject both reader requests and finish shutdown from the caller"));
	}

	// 10. The log column includes padding and, for errors and warnings, console colors.
	{
		using Log::Level;
		using Log::ReadAction;
		static_assert(MSAPI_LOG_PLACE(42) == "Logger(42)");
		static_assert(Log::EnumToString(Level::Undefined) == "Undefined");
		static_assert(Log::EnumToString(Level::Error) == "Error");
		static_assert(Log::EnumToString(Level::Warning) == "Warning");
		static_assert(Log::EnumToString(Level::Info) == "Info");
		static_assert(Log::EnumToString(Level::Debug) == "Debug");
		static_assert(Log::EnumToString(Level::Protocol) == "Protocol");
		static_assert(Log::EnumToString(Level::Max) == "Max");
		static_assert(Log::EnumToLogString(Level::Undefined) == "Undefined");
		static_assert(Log::EnumToLogString(Level::Error) == RED_BEGIN "ERROR   " COLOR_END);
		static_assert(Log::EnumToLogString(Level::Warning) == YELLOW_BEGIN "WARNING " COLOR_END);
		static_assert(Log::EnumToLogString(Level::Info) == "INFO    ");
		static_assert(Log::EnumToLogString(Level::Debug) == "DEBUG   ");
		static_assert(Log::EnumToLogString(Level::Protocol) == "PROTOCOL");
		static_assert(Log::EnumToLogString(Level::Max).empty());
		static_assert(Log::EnumToString(ReadAction::Undefined) == "Undefined");
		static_assert(Log::EnumToString(ReadAction::Rotate) == "Rotate");
		static_assert(Log::EnumToString(ReadAction::Stop) == "Stop");
		static_assert(Log::EnumToString(ReadAction::Max) == "Max");
		static_assert(Log::EnumToString(static_cast<ReadAction>(255)) == "Unknown");
		constexpr auto unknown{ static_cast<Level>(-1) };
		RETURN_IF_FALSE(t.Assert(Log::EnumToString(unknown), "Unknown", "Unknown level name"));
		RETURN_IF_FALSE(t.Assert(Log::EnumToLogString(unknown), "UNKNOWN ", "Unknown level column"));

		RETURN_IF_FALSE(t.Assert(Log::CatchAnyException(), "No active exception handled", "No active exception"));
		try {
			throw std::runtime_error{ "formatting failed" };
		}
		catch (...) {
			RETURN_IF_FALSE(t.Assert(Log::CatchAnyException(), "formatting failed", "Preserve the exception text"));
		}
		try {
			throw 42;
		}
		catch (...) {
			RETURN_IF_FALSE(t.Assert(Log::CatchAnyException(), "Unknown exception type", "Nonstandard exception"));
		}
	}

	// 11. Leave the second slot unallocated to exercise cleanup after partial allocation.
	{
		using Slot = Log::Buffer<128, 64>;
		Log::CircleContainer<Slot, 2> ring;
		Log::CircleContainer<Slot, 2>::Accessor writer{ ring };
		auto& slots{ writer.GetElements() };
		RETURN_IF_FALSE(t.Assert(slots.front().GetWritesCounter(), 0U, "New slots have no published records"));
		RETURN_IF_FALSE(t.Assert(slots.front().Allocate(), true, "Allocate only the first slot"));
		RETURN_IF_FALSE(t.Assert(writer.GetCounter(), 0U, "Accessing the storage reserves no tickets"));

		uint64_t ticket{};
		uint64_t nextTicket{};
		auto& slot{ writer.GetCurrent<Log::SYNCED>(ticket, nextTicket) };
		RETURN_IF_FALSE(t.Assert(&slot == &slots.front() && ticket == 0, true, "First ticket owns the first slot"));
		Log::WaitStatistics waits;
		std::atomic<uint64_t> errors{};
		slot.Write(
			writer, ticket, nextTicket, waits, errors, Log::ReadAction::Undefined, Log::Level::Info, "slot", "payload");
		RETURN_IF_FALSE(t.Assert(slot.GetWritesCounter(), 1U, "The slot publishes its first record"));
		const Slot::ReadGuard guard{ slot, waits };
		RETURN_IF_FALSE(t.Assert(reinterpret_cast<uintptr_t>(slot.GetBuffer()) % 64, 0U, "Slot storage is aligned"));
		RETURN_IF_FALSE(t.Assert(std::string_view{ slot.GetBuffer(), slot.GetSize() }.ends_with(" slot payload"), true,
			"The allocated slot holds the complete record"));
	}

	// 12. Backdate the start so the test needs no sleeps or assumptions about scheduling latency.
	{
		Log::WaitStatistics waits;
		RETURN_IF_FALSE(t.Assert(waits.GetNanoseconds(), 0U, "No wait time before the first record"));
		const Timer start{ std::chrono::system_clock::now() - std::chrono::seconds{ 1 } };
		constexpr uint64_t second{ std::chrono::nanoseconds{ std::chrono::seconds{ 1 } }.count() };
		waits.Record(start);
		const auto first{ waits.GetNanoseconds() };
		RETURN_IF_FALSE(t.Assert(first >= second, true, "Wait duration is measured in nanoseconds"));
		waits.Record(start);
		RETURN_IF_FALSE(t.Assert(waits.GetCounter(), 2U, "Count both waits"));
		RETURN_IF_FALSE(t.Assert(waits.GetNanoseconds() >= first + second, true, "Wait durations accumulate"));
	}

	// 13. Deliver events synchronously. The reader must still process rotation in queue order.
	{
		TestLogger logger;
		int data{};
		const Timer::Event unrelated{ [](int*) {}, &data };
		RETURN_IF_FALSE(t.Assert(logger.Start("Rotation", path), true, "Start a file logger for rotation"));
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "rotate", "before rotation");
		// Friend access to simulate an unrelated event and the daily callback without arming a timer.
		logger.HandleEvent(unrelated);
		logger.HandleEvent(logger.m_timerToSeparate);
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "rotate", "after rotation");
		logger.Stop();

		std::vector<std::string> files;
		RETURN_IF_FALSE(t.Assert(IO::List<IO::FileType::Regular>(files, path.c_str()), true, "List rotated files"));
		std::erase_if(files, [](const auto& file) { return !file.starts_with("Rotation_"); });
		RETURN_IF_FALSE(t.Assert(files.size(), 2U, "Only the daily event creates another file"));
		auto before{ readFile(files.front()) };
		auto after{ readFile(files.back()) };
		if (after.contains("before rotation")) {
			before.swap(after);
		}
		RETURN_IF_FALSE(t.Assert(before.contains("before rotation"), true, "Keep earlier records in the first file"));
		RETURN_IF_FALSE(t.Assert(before.contains("Unknown timer event with id"), true, "Warn for an unrelated event"));
		RETURN_IF_FALSE(t.Assert(before.ends_with("Rotating log file.\n"), true, "The marker ends the first file"));
		RETURN_IF_FALSE(t.Assert(after.contains("after rotation"), true, "Write later records to the new file"));
		RETURN_IF_FALSE(t.Assert(after.contains("Logger is stopped"), true, "Close the new file on shutdown"));

		std::stringbuf console;
		auto* const previous{ std::cout.rdbuf(&console) };
		// Friend access to deliver late notifications after shutdown.
		logger.HandleEvent(logger.m_timerToSeparate);
		logger.HandleEvent(unrelated);
		std::cout.rdbuf(previous);
		RETURN_IF_FALSE(t.Assert(console.view().contains("logger is not running"), true, "Reject a late rotation"));
		RETURN_IF_FALSE(t.Assert(console.view().contains("Unknown timer event with id"), true, "Warn after shutdown"));
	}

	// 14. With three slots UINT64_MAX and zero both select slot zero. With four slots the last lap is full.
	const auto checkWrap{ [&t, &seedLastLap]<uint64_t Count>() {
		using SlotT = Log::Buffer<128, 64>;
		Log::Buffers<Count, 128, 64> buffers;
		typename Log::CircleContainer<SlotT, Count>::Accessor reader{ buffers.GetContainer() };
		Log::WaitStatistics waits;
		RETURN_IF_FALSE(t.Assert(buffers.Allocate(), true, "Allocate the rollover ring"));
		seedLastLap(buffers, reader);
		buffers.SetRunning(true);

		for (uint64_t index{}; index < 2 * Count; ++index) {
			const auto position{ reader.GetCounter() };
			const auto payload{ std::to_string(position) };
			buffers.Write(Log::ReadAction::Undefined, Log::Level::Info, "wrap", std::string_view{ payload });
			auto& slot{ reader.template GetCurrent<Log::UNSYNCED>() };
			RETURN_IF_FALSE(t.Assert(slot.GetWritesCounter(), index / Count, "Publish zero, then one on reuse"));
			RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), position + 1, "Count reservations across rollover"));
			const typename SlotT::ReadGuard guard{ slot, waits };
			RETURN_IF_FALSE(t.Assert(std::string_view{ slot.GetBuffer(), slot.GetSize() }.ends_with(" wrap " + payload),
				true, "Read the expected record in FIFO order"));
		}
		buffers.SetRunning(false);
		RETURN_IF_FALSE(t.Assert(reader.GetCounter(), Count, "The reader completed one lap after rollover"));
		RETURN_IF_FALSE(t.Assert(buffers.GetWritesCounter(), reader.GetCounter(), "Drained counters agree"));
		return true;
	} };
	RETURN_IF_FALSE(checkWrap.template operator()<3>());
	RETURN_IF_FALSE(checkWrap.template operator()<4>());

	return t.Passed<bool>();
}

} // namespace Unit

} // namespace Test

} // namespace MSAPI

#endif // MSAPI_UNIT_TEST_LOG_INL
