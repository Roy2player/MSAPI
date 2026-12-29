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
 * @brief Unit tests for buffered logger shutdown.
 *
 * 1. Closing a full ring waits for the remaining parts of an accepted message.
 * 2. Writers sharing a group finish accepted messages before shutdown and leave a clean queue for restart.
 */

#ifndef MSAPI_UNIT_TEST_LOG_INL
#define MSAPI_UNIT_TEST_LOG_INL

#include "../../../../library/source/help/log.inl"
#include "../../../../library/source/test/test.inl"
#include <algorithm>
#include <barrier>
#include <semaphore>

namespace MSAPI {

namespace Test {

namespace Unit {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Exercises shutdown with a single slot so every continuation must wait for the reader.
 *
 * @param path Test log directory with a trailing slash.
 *
 * @locking Is not required.
 *
 * @return True if all assertions pass.
 */
FORCE_INLINE [[nodiscard]] bool Logger(const std::string& path);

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
	const std::string message(/*size=*/1024, '~');

	// 1. Hold the first part while closing the queue. Only the last part carries the rotation action.
	{
		using Slot = Log::Buffer<128, 64>;
		Log::Buffers<1, 128, 64> buffers;
		Log::CircleContainer<Slot, 1>::Accessor reader{ buffers.GetContainer() };
		Log::WaitStatistics waits;
		RETURN_IF_FALSE(t.Assert(buffers.Allocate(), true, "Allocate a single slot"));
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
			if (reader.GetCounter() == 1) {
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
		Log::Logger<1, 128, 64, 1024> logger;
		RETURN_IF_FALSE(t.Assert(logger.Start("Writers", path), true, "Start the logger"));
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

		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "late", "skipped");
		RETURN_IF_FALSE(t.Assert(logger.Start("Restart", path), true, "Restart the logger"));
		logger.Write<Log::TO_BUFFER>(Log::Level::Info, "next", "after restart");
		logger.Stop();

		std::vector<std::string> files;
		RETURN_IF_FALSE(t.Assert(IO::List<IO::FileType::Regular>(files, path.c_str()), true, "List log files"));
		for (const std::string_view name : { "Writers_", "Restart_" }) {
			const auto file{ std::ranges::find_if(
				files, [name](const auto& entry) { return entry.starts_with(name); }) };
			RETURN_IF_FALSE(t.Assert(file != files.end(), true, "Find the log file"));
			std::ifstream stream{ path + *file };
			const std::string text{ std::istreambuf_iterator<char>{ stream }, std::istreambuf_iterator<char>{} };
			RETURN_IF_FALSE(t.Assert(text.contains("Logger is stopping"), true, "Stop announcement present"));
			RETURN_IF_FALSE(t.Assert(text.contains("Diagnostic statistics:"), bool{ MSAPI_LOGGER_DIAGNOSTIC },
				"Diagnostic record follows the configured shutdown policy"));
			const auto markerPosition{ text.find(
				MSAPI_LOGGER_DIAGNOSTIC ? "Diagnostic statistics:" : "Logger is stopping") };
			RETURN_IF_FALSE(t.Assert(text.find("Logger is stopping") <= markerPosition, true,
				"Stop announcement precedes diagnostics when enabled"));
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

	return t.Passed<bool>();
}

} // namespace Unit

} // namespace Test

} // namespace MSAPI

#endif // MSAPI_UNIT_TEST_LOG_INL
