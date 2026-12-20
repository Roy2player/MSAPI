/**************************
 * @file        log.inl
 * @date        2023-09-24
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
 */

#ifndef MSAPI_LOG_INL
#define MSAPI_LOG_INL

#include "macros.inl"
#include "meta.inl"
#include "time.h"
#include <cstring>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string.h>
#include <string>
#include <thread>

#define STRINGIZE(x) std::string(STRINGIZE2(x))
#define STRINGIZE2(x) #x
#define LINE_STRING STRINGIZE(__LINE__)
#define FILE_STRING STRINGIZE(__FILE__)

#define LOG_PLACE _F + "(" + LINE_STRING + ") "

#define _F std::string(__func__)

#define RED_BEGIN "\033[0;31m"
#define YELLOW_BEGIN "\033[0;33m"
#define GREEN_BEGIN "\033[0;32m"
#define COLOR_END "\033[0m"

// https://stackoverflow.com/questions/78802843/build-error-caused-by-interaction-of-gcc-ub-sanitiser-and-std-format
//
// Unfortunately, that function cannot be used with GCC sanitizer null, undefined and bounds options.
// It sets checks even inside consteval function what makes them not consteval anymore.
// This code will be saved as convenient way for creating compilation-time strings, but not used for now.
template <uint64_t... Size> consteval auto Concatenate(const char (&... strings)[Size])
{
	const auto size = (... + (Size - 1));
	std::array<char, size> result;

	auto it = result.begin();
	((it = std::copy_n(strings, Size - 1, it)), ...);

	return result;
}

#define CONCATENATE(name, ...)                                                                                         \
	static constexpr auto name##_tmp = Concatenate(__VA_ARGS__);                                                       \
	static constexpr auto name = std::string_view(name##_tmp.data(), name##_tmp.size())

#define BI(str, pattern, ...) std::format_to(std::back_inserter(str), pattern, __VA_ARGS__);

#define INT64(v) static_cast<int64_t>(v)
#define UINT64(v) static_cast<uint64_t>(v)

namespace MSAPI {
FORCE_INLINE [[nodiscard]] std::string_view CatchAnyException() noexcept
{
	const std::exception_ptr exPtr{ std::current_exception() };
	if (exPtr) [[unlikely]] {
		return "No active exception handled";
	}

	try {
		std::rethrow_exception(exPtr);
	}
	catch (const std::exception& e) {
		try {
			return e.what();
		}
		catch (...) {
			return "Cannot parse exception description";
		}
	}
	catch (...) {
		return "Unknown exception type";
	}
}

inline constexpr bool TO_BUFFER{ true };
inline constexpr bool DIRECTLY{};

enum class Level : int8_t { Undefined, Error, Warning, Info, Debug, Protocol, Max };

[[nodiscard]] constexpr std::string_view EnumToString(const Level value) noexcept
{
	static_assert(U(Level::Max) == 6, "Absence of level enum transcription");

	switch (value) {
	case Level::Undefined:
		return "Undefined";
	case Level::Error:
		return "Error";
	case Level::Warning:
		return "Warning";
	case Level::Info:
		return "Info";
	case Level::Debug:
		return "Debug";
	case Level::Protocol:
		return "Protocol";
	case Level::Max:
		return "Max";
	default:
		return "Unknown";
	}
}

[[nodiscard]] constexpr std::string_view EnumToLogString(const Level value) noexcept
{
	static_assert(U(Level::Max) == 6, "Absence of level enum transcription");

	switch (value) {
	case Level::Undefined:
		return "Undefined";
	case Level::Error:
		return "\033[0;31mERROR   \033[0m";
	case Level::Warning:
		return "\033[0;33mWARNING \033[0m";
	case Level::Info:
		return "INFO    ";
	case Level::Debug:
		return "DEBUG   ";
	case Level::Protocol:
		return "PROTOCOL";
	case Level::Max:
		return "";
	default:
		return "UNKNOWN ";
	}
}

constexpr std::string_view EXCEPTION_BEGINNING{ "# <ERROR   > : " };

/**
 * Static continuous data container, provides accessor abstraction to its data.
 */
template <typename T, uint64_t Size>
	requires(Size > 0)
class CircleContainer {
public:
	/**
	 * Dynamic pointer inside circle container.
	 */
	class Accessor {
	private:
		std::array<T, Size>& m_elements;
		std::atomic<uint32_t> m_counter{};

	public:
		FORCE_INLINE explicit Accessor(CircleContainer<T, Size>& container) noexcept
			: m_elements{ container.m_elements }
		{
		}

		Accessor(const Accessor&) = delete;
		Accessor(Accessor&&) = delete;
		Accessor& operator=(const Accessor&) = delete;
		Accessor& operator=(Accessor&&) = delete;

		FORCE_INLINE [[nodiscard]] T& GetCurrent() noexcept
		{
			const auto currentIndex{ m_counter.fetch_add(1, std::memory_order_relaxed) % Size };
			return m_elements[currentIndex];
		};
	};

private:
	std::array<T, Size> m_elements;

	// Access to elemets
	friend class Accessor;
};

/**
 * Storage abstraction with write->read concurrency synchronization and write FIFO ordering.
 * Buffer is dynamically allocated, contains 4096 bytes and aligns to 4096 addresses.
 *
 * This is the point of multiply write and single read access synchronization based on three counters: writes, write
 * tickets and reads.
 * - Read condition is number of writes is greater than taken read index - "Buffer contains data to be read";
 * - Write condition is number of reads is equal to taken write ticket - "Buffer is empty and that is my turn to write".
 *
 * @attention Read access concurrency is not supposed and should be controlled externally.
 *
 * @tparam BufferSize One buffer size.
 */
template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0))
class Buffer {
private:
	uint64_t m_size{};
	void* m_buffer{};
	std::atomic<uint64_t> m_readsCounter{};
	std::atomic<uint64_t> m_writesCounter{};
	std::atomic<uint64_t> m_writeTicketsCounter{};

public:
	FORCE_INLINE Buffer() noexcept = default;

	FORCE_INLINE ~Buffer() noexcept
	{
		if (m_buffer != nullptr) [[likely]] {
			free(m_buffer);
		}
	}

	Buffer(const Buffer&) = delete;
	Buffer(Buffer&&) = delete;
	Buffer& operator=(const Buffer&) = delete;
	Buffer& operator=(Buffer&&) = delete;

	FORCE_INLINE [[nodiscard]] bool Allocate() noexcept
	{
		m_buffer = aligned_alloc(BufferAlign, BufferSize);
		return m_buffer != nullptr;
	}

	FORCE_INLINE [[nodiscard]] bool IsValid() const noexcept { return m_buffer != nullptr; }

	FORCE_INLINE [[nodiscard]] uint64_t GetSize() const noexcept { return m_size; }

	FORCE_INLINE [[nodiscard]] const void* GetBuffer() const noexcept { return m_buffer; }

	template <typename... Ts>
		requires(sizeof...(Ts) > 0)
	FORCE_INLINE void Write(
		const Level level, std::string&& place, const std::format_string<Ts...>& pattern, Ts&&... args) noexcept
	{
		WriteBegin();

		try {
			const auto resultBegin{ std::format_to_n(static_cast<char*>(m_buffer), BufferSize,
				"# {} {} {} : ", "2024-03-23 21:22:21.123456789", EnumToLogString(level), place) };

			const auto sizeBegin{ resultBegin.out - static_cast<char*>(m_buffer) };
			const auto resultEnd{ std::format_to_n(resultBegin.out,
				static_cast<int64_t>(BufferSize - static_cast<uint64_t>(sizeBegin)), pattern,
				std::forward<Ts>(args)...) };

			m_size = static_cast<uint64_t>(resultEnd.out - static_cast<char*>(m_buffer));
		}
		catch (...) {
			const auto exceptionDescription{ CatchAnyException() };

			if constexpr (EXCEPTION_BEGINNING.size() <= BufferSize) {
				memcpy(m_buffer, EXCEPTION_BEGINNING.data(), BufferSize);
				m_size = BufferSize;
				WriteEnd();
			}
			else {
				const auto exceptionBeginningSize{ EXCEPTION_BEGINNING.size() };
				memcpy(m_buffer, EXCEPTION_BEGINNING.data(), exceptionBeginningSize);
				const auto toWrite{ std::min(BufferSize - exceptionBeginningSize, exceptionDescription.size()) };
				memcpy(m_buffer + exceptionBeginningSize, exceptionDescription.data(), toWrite);
				m_size = exceptionBeginningSize + toWrite;
				WriteEnd();
			}

			return;
		}


		WriteEnd();
	}

	FORCE_INLINE void Write(const Level level, std::string&& place, const std::string_view arg) noexcept
	{
		WriteBegin();

		std::format_to_n_result<char*> resultBegin;
		try {
			resultBegin = std::format_to_n(static_cast<char*>(m_buffer), BufferSize,
				"# {} {} {} : ", "2024-03-23 21:22:21.123456789", EnumToLogString(level), place);
		}
		catch (...) {
			const auto exceptionDescription{ CatchAnyException() };

			if constexpr (EXCEPTION_BEGINNING.size() <= BufferSize) {
				memcpy(m_buffer, EXCEPTION_BEGINNING.data(), BufferSize);
				m_size = BufferSize;
				WriteEnd();
			}
			else {
				const auto exceptionBeginningSize{ EXCEPTION_BEGINNING.size() };
				memcpy(m_buffer, EXCEPTION_BEGINNING.data(), exceptionBeginningSize);
				const auto toWrite{ std::min(BufferSize - exceptionBeginningSize, exceptionDescription.size()) };
				memcpy(m_buffer + exceptionBeginningSize, exceptionDescription.data(), toWrite);
				m_size = exceptionBeginningSize + toWrite;
				WriteEnd();
			}

			return;
		}

		const auto sizeBegin{ resultBegin.out - static_cast<char*>(m_buffer) };
		if (arg.size() <= BufferSize - static_cast<uint64_t>(sizeBegin)) [[likely]] {
			memcpy(resultBegin.out, arg.data(), arg.size());
			m_size = static_cast<uint64_t>(sizeBegin) + arg.size();
		}
		else {
			memcpy(resultBegin.out, arg.data(), BufferSize - static_cast<uint64_t>(sizeBegin));
			m_size = BufferSize;
		}

		WriteEnd();
	}

	/**
	 * Read condition is number of writes is greater than taken read index - "Buffer contains data to be read".
	 */
	FORCE_INLINE void ReadBegin() noexcept
	{
		const auto targetWritesIndex{ m_readsCounter.load(std::memory_order_acquire) };
		while (true) {
			const auto writesCounter{ m_writesCounter.load(std::memory_order_acquire) };
			if (writesCounter > targetWritesIndex) [[likely]] {
				return;
			}

			m_writesCounter.wait(writesCounter, std::memory_order_acquire);
		}
	}

	FORCE_INLINE void ReadEnd() noexcept
	{
		(void)m_readsCounter.fetch_add(1, std::memory_order_release);
		m_readsCounter.notify_all();
	}

private:
	/**
	 * Write condition is number of reads is equal to taken write ticket - "Buffer is empty and that is my turn to
	 * write".
	 */
	FORCE_INLINE void WriteBegin() noexcept
	{
		const auto writeTicket{ m_writeTicketsCounter.fetch_add(1, std::memory_order_relaxed) };
		while (true) {
			const auto readsCounter{ m_readsCounter.load(std::memory_order_acquire) };
			if (readsCounter == writeTicket) [[likely]] {
				break;
			}

			m_readsCounter.wait(writeTicket - 1, std::memory_order_acquire);
		}
	}

	FORCE_INLINE void WriteEnd() noexcept
	{
		(void)m_writesCounter.fetch_add(1, std::memory_order_release);
		m_writesCounter.notify_one();
	}
};

/**
 * Functional wrapper under circle container with accessor for writing.
 * This is the point of synchronization reading via total writes counter.
 * Reading cycle reads as much buffers as available at the moment of checking.
 */
template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
class Buffers {
private:
	CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount> m_container;
	CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>::Accessor m_accessor{ m_container };
	std::atomic<uint64_t> m_writesCounter{};
	bool m_isValid{};

public:
	FORCE_INLINE Buffers() noexcept
	{
		for (uint64_t index{}; index < BuffersCount; ++index) {
			auto& current{ m_accessor.GetCurrent() };
			if (!current.Allocate()) [[unlikely]] {
				return;
			}
		}

		m_isValid = true;
	}

	Buffers(const Buffers&) = delete;
	Buffers(Buffers&&) = delete;
	Buffers& operator=(const Buffers&) = delete;
	Buffers& operator=(Buffers&&) = delete;

	FORCE_INLINE [[nodiscard]] uint64_t GetWritesCounter() noexcept
	{
		return m_writesCounter.load(std::memory_order_acquire);
	}

	FORCE_INLINE void WaitWritesCounter(const uint64_t value) noexcept
	{
		m_writesCounter.wait(value, std::memory_order_acquire);
	}

	FORCE_INLINE [[nodiscard]] bool IsValid() const noexcept { return m_isValid; }

	FORCE_INLINE CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>& GetContainer() noexcept
	{
		return m_container;
	}

	FORCE_INLINE [[nodiscard]] Buffer<BufferSize, BufferAlign>& GetCurrent() noexcept
	{
		return m_accessor.GetCurrent();
	}

	FORCE_INLINE void IncrementWriteCounter() noexcept
	{
		(void)m_writesCounter.fetch_add(1, std::memory_order_release);
		m_writesCounter.notify_one();
	}
};

/**
 * Logger based on "Multiply writers - one reader" functional model.
 * Logging cost:
 * - One compare in case of disabled logging level;
 * - Copying a message in buffer and formatting if any on enabled logging level and available buffer.
 *
 * Provides number buffers and has no locking overhead on writing in case at least one buffer is available.
 * Writers can try to write in one buffer in case of high load and single Buffer abstraction guaranties FIFO ordering.
 * Logger spawns thread with reading loop.
 */
template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign> class Logger {
private:
	uint64_t m_readsCounter{};
	Buffers<BuffersCount, BufferSize, BufferAlign> m_buffers;
	CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>::Accessor m_accessor{ m_buffers.GetContainer() };
	std::thread m_thread;
	std::string m_name;
	std::string m_directory;
	std::ofstream m_fd;
	std::mutex m_directWriteLock;
	std::atomic<bool> m_isRunning{};
	std::atomic<bool> m_doSeparateDays{};
	std::atomic<bool> m_toConsole{};
	std::atomic<Level> m_level{ Level::Undefined };

	inline static thread_local char T_THREAD_BUFFER[BufferSize];

public:
	FORCE_INLINE Logger() noexcept { std::ios_base::sync_with_stdio(false); }

	FORCE_INLINE ~Logger() noexcept { Stop(); }

	Logger(const Logger&) = delete;
	Logger(Logger&&) = delete;
	Logger& operator=(const Logger&) = delete;
	Logger& operator=(Logger&&) = delete;

	FORCE_INLINE void Stop() noexcept
	{
		if (!m_isRunning.load(std::memory_order_acquire)) [[unlikely]] {
			Write<DIRECTLY>(Level::Debug, LINE_STRING, "Logger already stopped");
			return;
		}

		Write<TO_BUFFER>(Level::Debug, LINE_STRING, "Logger is stopping");
		m_isRunning.store(false, std::memory_order_release);
		m_buffers.IncrementWriteCounter();
		m_thread.join();
		m_fd.close();
		Write<DIRECTLY>(Level::Debug, LINE_STRING,
			"Logger is stopped, statistics:\n{{"
			"\n\tWrites counter : {}"
			"\n\tReads counter  : {}"
			"\n}}",
			m_buffers.GetWritesCounter(), m_readsCounter);
	}

	FORCE_INLINE [[nodiscard]] bool Start(std::string&& name, std::string&& directory = {}) noexcept
	{
		if (!m_buffers.IsValid()) [[unlikely]] {
			Write<DIRECTLY>(Level::Warning, LINE_STRING, "Logger cannot start due to buffers are not allocated");
			return false;
		}

		if (m_isRunning.load(std::memory_order_acquire)) [[unlikely]] {
			Write<DIRECTLY>(Level::Debug, LINE_STRING, "Logger is already started");
			return false;
		}

		const auto level{ m_level.load(std::memory_order_acquire) };
		if (level < Level::Error || level > Level::Protocol) [[unlikely]] {
			Write<DIRECTLY>(
				Level::Warning, LINE_STRING, "Logger cannot start due to unexpected level: {}", EnumToString(level));
			return false;
		}

		if (name.empty()) [[unlikely]] {
			m_name = "unnamed";
		}
		else {
			m_name = std::move(name);
		}
		m_directory = std::move(directory);

		const auto sessionId{ "0" };

		try {
			if (!m_directory.empty()) {
				std::string name{ std::format("{}", m_name) };
				auto pos{ name.find(" ") };
				while (true) {
					if (pos == std::string::npos) {
						break;
					}
					name[pos] = '-';
					pos = name.find(" ");
				}

				const std::string path{ std::format("{}{}_{}.log", m_directory, name, sessionId) };

				if (m_fd.is_open()) [[unlikely]] {
					m_fd.close();
				}

				m_fd = std::ofstream{ path, std::ios::app };
				if (!m_fd.is_open()) [[unlikely]] {
					const auto error{ errno };
					Write<TO_BUFFER>(Level::Error, LINE_STRING, "Log file is not opened: {}. Error №{}: {}", path,
						error, std::strerror(error));
					return false;
				}
			}
		}
		catch (...) {
			Write<TO_BUFFER>(Level::Error, LINE_STRING, CatchAnyException());
			return false;
		}


		try {
			m_thread = std::thread{ [this]() {
				Write<TO_BUFFER>(Level::Debug, LINE_STRING,
					"Logging loop is started. Logger parameters:\n{{"
					"\n\tBuffers count : {}"
					"\n\tBuffer size   : {}"
					"\n\tBuffer align  : {}"
					"\n}}",
					BuffersCount, BufferSize, BufferAlign);
				m_isRunning.store(true, std::memory_order_release);
				m_isRunning.notify_one();
				auto currentCounter{ m_buffers.GetWritesCounter() };

				while (m_isRunning.load(std::memory_order_acquire)) {
					if (currentCounter <= m_readsCounter) [[unlikely]] {
						m_buffers.WaitWritesCounter(currentCounter);
						currentCounter = m_buffers.GetWritesCounter();
						if (!m_isRunning.load(std::memory_order_acquire)) [[unlikely]] {
							break;
						}
					}

					auto newWrites{ currentCounter - m_readsCounter };
					do {
						auto& current{ m_accessor.GetCurrent() };
						current.ReadBegin();
						++m_readsCounter;
						Print(std::string_view{ static_cast<const char*>(current.GetBuffer()), current.GetSize() });
						current.ReadEnd();
					} while (--newWrites != 0);

					currentCounter = m_buffers.GetWritesCounter();
				}

				--currentCounter;
				if (currentCounter <= m_readsCounter) [[unlikely]] {
					Write<DIRECTLY>(Level::Debug, LINE_STRING, "Logging loop is finished");
					return;
				}

				auto newWrites{ currentCounter - m_readsCounter };
				do {
					auto& current{ m_accessor.GetCurrent() };
					current.ReadBegin();
					++m_readsCounter;
					Print(std::string_view{ static_cast<const char*>(current.GetBuffer()), current.GetSize() });
					current.ReadEnd();
				} while (--newWrites != 0);

				Write<DIRECTLY>(Level::Debug, LINE_STRING, "Logging loop is finished");
			} };
		}
		catch (...) {
			Write<DIRECTLY>(Level::Error, LINE_STRING, CatchAnyException());
			return false;
		}

		if (!m_isRunning.load(std::memory_order_acquire)) {
			m_isRunning.wait(false, std::memory_order_acquire);
		}

		return true;
	}

	FORCE_INLINE [[nodiscard]] bool IsRunning() const noexcept { return m_isRunning.load(std::memory_order_acquire); }

	FORCE_INLINE [[nodiscard]] bool GetDoSeparate() const noexcept
	{
		return m_doSeparateDays.load(std::memory_order_acquire);
	}

	FORCE_INLINE [[nodiscard]] bool SetDoSeparate(const bool value) noexcept
	{
		m_doSeparateDays.store(value, std::memory_order_release);
		return true;
	}

	FORCE_INLINE [[nodiscard]] Level GetLevel() const noexcept { return m_level.load(std::memory_order_acquire); }

	FORCE_INLINE [[nodiscard]] bool SetLevel(const Level value) noexcept
	{
		if (value < Level::Error || value > Level::Protocol) [[unlikely]] {
			return false;
		}

		const auto current{ m_level.load(std::memory_order_acquire) };
		if (value != current) {
			m_level.store(value, std::memory_order_release);
		}

		return true;
	}

	FORCE_INLINE [[nodiscard]] bool GetToConsole() const noexcept
	{
		return m_toConsole.load(std::memory_order_acquire);
	}

	FORCE_INLINE [[nodiscard]] bool SetToConsole(const bool value) noexcept
	{
		m_toConsole.store(value, std::memory_order_release);
		return true;
	}

	FORCE_INLINE [[nodiscard]] std::string_view GetName() const noexcept { return m_name; }

	FORCE_INLINE [[nodiscard]] std::string_view GetDirectory() const noexcept { return m_directory; }

	/**
	 * Messages to buffer destination are self synced by single reader and have length limitations
	 * which is handled by the buffer itself.
	 * Messages to direct destination are written immediately without buffering and synced via specific locker.
	 */
	template <bool Destination, typename... Ts>
		requires(sizeof...(Ts) > 0)
	FORCE_INLINE void Write(
		const Level level, std::string&& place, const std::format_string<Ts...>& pattern, Ts&&... args) noexcept
	{
		if constexpr (Destination == TO_BUFFER) {
			auto& buffer{ m_buffers.GetCurrent() };
			buffer.template Write<Ts...>(level, std::move(place), pattern, std::forward<Ts>(args)...);
			m_buffers.IncrementWriteCounter();
			return;
		}


		try {
			// Perform formatting only once
			if (m_fd.is_open()) {
				if (m_toConsole) {
					const auto resultBegin{ std::format_to_n(T_THREAD_BUFFER, BufferSize,
						"# {} {} {} : ", "2024-03-23 21:22:21.123456789", EnumToLogString(level), place) };

					const auto resultEnd{ std::format_to_n(resultBegin.out,
						static_cast<int64_t>(BufferSize - static_cast<uint64_t>(resultBegin.out - T_THREAD_BUFFER)),
						pattern, std::forward<Ts>(args)...) };

					const std::string_view message{ T_THREAD_BUFFER, resultEnd.out };

					m_fd << message << ".\n";
					std::cout << message << ".\n";
					return;
				}

				std::format_to(std::ostream_iterator<char>(m_fd), "# {} {} {} : ", "2024-03-23 21:22:21.123456789",
					EnumToLogString(level), place);
				std::format_to(std::ostream_iterator<char>(m_fd), pattern, std::forward<Ts>(args)...);
				m_fd << ".\n";
				return;
			}

			std::format_to(std::ostream_iterator<char>(std::cout), "# {} {} {} : ", "2024-03-23 21:22:21.123456789",
				EnumToLogString(level), place);
			std::format_to(std::ostream_iterator<char>(std::cout), pattern, std::forward<Ts>(args)...);
			std::cout << ".\n";
		}
		catch (...) {
			const auto description{ CatchAnyException() };

			try {
				m_fd << description << ".\n";
				std::cout << description << ".\n";
			}
			catch (...) {
				return;
			}
		}
	}

	/**
	 * Messages to buffer destination are self synced by single reader and have length limitations
	 * which is handled by the buffer itself.
	 * Messages to direct destination are written immediately without buffering and synced via specific locker.
	 */
	template <bool Destination>
	FORCE_INLINE void Write(const Level level, std::string&& place, const std::string_view message) noexcept
	{
		if constexpr (Destination == TO_BUFFER) {
			auto& buffer{ m_buffers.GetCurrent() };
			buffer.Write(level, std::move(place), message);
			m_buffers.IncrementWriteCounter();
			return;
		}


		try {
			// Perform formatting only once
			if (m_fd.is_open()) {
				if (m_toConsole) {
					const auto resultBegin{ std::format_to_n(T_THREAD_BUFFER, BufferSize,
						"# {} {} {} : ", "2024-03-23 21:22:21.123456789", EnumToLogString(level), place) };

					const std::string_view messageBegin{ T_THREAD_BUFFER,
						static_cast<uint64_t>(resultBegin.out - T_THREAD_BUFFER) };

					m_fd << messageBegin << message << ".\n";
					std::cout << messageBegin << message << ".\n";

					return;
				}

				std::format_to(std::ostream_iterator<char>(m_fd), "# {} {} {} : {}.\n", "2024-03-23 21:22:21.123456789",
					EnumToLogString(level), place, message);

				return;
			}

			std::format_to(std::ostream_iterator<char>(std::cout), "# {} {} {} : {}.\n",
				"2024-03-23 21:22:21.123456789", EnumToLogString(level), place, message);
		}
		catch (...) {
			const auto description{ CatchAnyException() };

			try {
				m_fd << description << ".\n";
				std::cout << description << ".\n";
			}
			catch (...) {
				return;
			}
		}
	}

private:
	FORCE_INLINE void Print(const std::string_view message) noexcept
	{
		if (m_fd.is_open()) {
			try {
				m_fd << message << ".\n";
			}
			catch (...) {
				const auto exceptionDescription{ CatchAnyException() };

				try {
					if (m_toConsole) {
						std::cout << EXCEPTION_BEGINNING << exceptionDescription << ".\n";
					}
					m_fd << EXCEPTION_BEGINNING << exceptionDescription << ".\n";
				}
				catch (...) {
					// Skip
				}
			}
		}

		if (m_toConsole) {
			try {
				std::cout << message << ".\n";
			}
			catch (...) {
				const auto exceptionDescription{ CatchAnyException() };

				try {
					if (m_fd.is_open()) {
						m_fd << EXCEPTION_BEGINNING << exceptionDescription << ".\n";
					}
					std::cout << EXCEPTION_BEGINNING << exceptionDescription << ".\n";
				}
				catch (...) {
					// Skip
				}
			}
		}
	}
};

constexpr inline uint64_t BUFFERS_COUNT{ 1024 };
constexpr inline uint64_t BUFFER_SIZE{ 4096 };
constexpr inline uint64_t BUFFER_ALIGN{ 4096 };
extern Log1::Logger<Log1::BUFFERS_COUNT, Log1::BUFFER_SIZE, Log1::BUFFER_ALIGN> logger1;
inline Log1::Logger<MSAPI::Log1::BUFFERS_COUNT, MSAPI::Log1::BUFFER_SIZE, MSAPI::Log1::BUFFER_ALIGN> logger1{};

/**************************
 * @brief For logging. Class is common for all calls inside a builded unit, disable syncronization between C and C++ I/O
 * buffers.
 *
 * @note If logging in file is enabled, logs will be saved in "parent path + logs/file name".
 * @note INFO - level for logging in production. Main work process information. Goal: Client understand what all are
 * going well and in problem situation a developer understand in which part of program was problem.
 * @note DEBUG - level for logging all useful information about program work process. Goal: Developer understand
 * whole picture.
 * @note PROTOCOL - level like debug, but for protocols. Goal: Developer understand why and how parts are chatting.
 * @note WARNING - messages for signal something happen, but not critical, program will work as well.
 * @note ERROR - messages about something really bad, what can has large impact to work process.
 * @note ERROR, WARNING, DEBUG and PROTOCOL levels included line number and function name for fast debugging.
 *
 * @attention First part of log should include main information, next part - all additional text.
 * @attention Avoid duplicating messages in different levels.
 */
class Log : Timer {
public:
	enum class Level : int16_t { Undefined, ERROR, WARNING, INFO, DEBUG, PROTOCOL, Max };

private:
	bool m_active{};
	bool m_separateDays{};
	bool m_toConsole;
	bool m_toFile;
	Level m_levelSave;
	std::ofstream m_ofstreamLog;
	std::string m_name;
	std::string m_path;
	Timer::Event m_timerToSeparate{ { [](int* parameter) {
									   reinterpret_cast<Log*>(parameter)->Stop();
									   reinterpret_cast<Log*>(parameter)->Start();
								   } },
		reinterpret_cast<int*>(this) };

public:
	/**************************
	 * @brief Construct a new Log object.
	 *
	 * @note SetName() is required to start logging.
	 * @note Need set path for write separately.
	 *
	 * @param toConsole Write logs in console.
	 * @param toFile Write logs in file.
	 * @param levelSave Logging level, if print level is higher than this level, action will miss.
	 *
	 * @todo SetName() may not be as required if add name in constructor.
	 * @todo Change toFile flag in constructor to path to save, if not empty == flag is true.
	 * @todo Messages by email.
	 * @todo Messages in Telegram.
	 */
	Log(bool toConsole, bool toFile, Level levelSave) noexcept;

	/**************************
	 * @brief Destroy the Log object
	 *
	 * @note Call Stop() inside
	 */
	~Log() noexcept;

	Log(const Log&) = delete;
	Log(Log&&) = delete;
	Log& operator=(const Log&) = delete;
	Log& operator=(Log&&) = delete;

	/**************************
	 * @brief Synchrony request to write str by particular level.
	 *
	 * @todo Format message directly into the logger buffer by std::format_to, e.g.
	 * Print(std::format_to(Log.GetBuffer(), ..., Level::INFO)).
	 */
	void Print(std::string&& str, Level level) noexcept;

	/**************************
	 * @return Current level to save.
	 */
	Level GetLevelSave() const noexcept;

	/**************************
	 * @brief Change level to save
	 */
	void SetLevelSave(Level levelSave) noexcept;

	/**************************
	 * @return Current flag of save to file.
	 */
	bool GetToFile() const noexcept;

	/**************************
	 * @brief Change flag of save to file.
	 *
	 * @attention Set path is required.
	 */
	void SetToFile(bool toFile) noexcept;

	/**************************
	 * @return Current flag of print to console.
	 */
	bool GetToConsole() const noexcept;

	/**************************
	 * @return Change flag of print to console.
	 */
	void SetToConsole(bool toConsole) noexcept;

	/**************************
	 * @brief Set the Name of program which will be logged.
	 */
	void SetName(const std::string& name) noexcept;

	/**************************
	 * @brief Change flag of separate days mode.
	 *
	 * @note In this mode logger will create new log file every day at 00:00:00 UTC+0.
	 * @attention Logs between close old file and create new on will be lost.
	 */
	void SetSeparateDays(bool separate) noexcept;

	/**************************
	 * @return Current flag of separate days mode.
	 */
	bool GetSeparateDays() const noexcept;

	/**************************
	 * @return Current logging process state.
	 */
	bool IsActive() const noexcept;

	/**************************
	 * @brief Start logging.
	 *
	 * @note Interrupt if logging is active.
	 * @note Interrupt if name is empty.
	 */
	void Start() noexcept;

	/**************************
	 * @brief Interrupt logging.
	 *
	 * @note Close file to save logs if open.
	 * @note Stop timer to separate. Parameter will not change.
	 */
	void Stop() noexcept;

	/**************************
	 * @return Current parent path for logger data, if doesn't set will return empty string.
	 */
	const std::string& GetPath() const noexcept;

	/**************************
	 * @brief Set parent path for logger.
	 *
	 * @note If dir doesn't exist, it will be created.
	 *
	 * @attention '/' symbol at the end is required.
	 *
	 * @todo Override for static string.
	 */
	void SetParentPath(const std::string& path) noexcept;

	/**************************
	 * @return String interpretation of Level enum.
	 */
	static std::string_view EnumToString(Level level) noexcept;

private:
	/**************************
	 * @return String interpretation of Level enum with static width between '<' and '>' symbols.
	 */
	static std::string_view GetStringLevel(Level level) noexcept;
};

extern Log logger;

} // namespace MSAPI

#define LOG_ERROR_NEW(...)                                                                                             \
	MSAPI::logger1.Write<MSAPI::Log1::TO_BUFFER>(MSAPI::Log1::Level::Error, LOG_PLACE, __VA_ARGS__);
#define LOG_WARNING_NEW(...)                                                                                           \
	MSAPI::logger1.Write<MSAPI::Log1::TO_BUFFER>(MSAPI::Log1::Level::Warning, LOG_PLACE, __VA_ARGS__);
#define LOG_INFO_NEW(...)                                                                                              \
	MSAPI::logger1.Write<MSAPI::Log1::TO_BUFFER>(MSAPI::Log1::Level::Info, LOG_PLACE, __VA_ARGS__);
#define LOG_DEBUG_NEW(...)                                                                                             \
	MSAPI::logger1.Write<MSAPI::Log1::TO_BUFFER>(MSAPI::Log1::Level::Debug, LOG_PLACE, __VA_ARGS__);
#define LOG_PROTOCOL_NEW(...)                                                                                          \
	MSAPI::logger1.Write<MSAPI::Log1::TO_BUFFER>(MSAPI::Log1::Level::Protocol, LOG_PLACE, __VA_ARGS__);

#define LOG_ERROR(text) MSAPI::logger.Print(LOG_PLACE + text, MSAPI::Log::Level::ERROR)
#define LOG_WARNING(text) MSAPI::logger.Print(LOG_PLACE + text, MSAPI::Log::Level::WARNING)
#define LOG_INFO(text) MSAPI::logger.Print(LOG_PLACE + text, MSAPI::Log::Level::INFO)
#define LOG_DEBUG(text) MSAPI::logger.Print(LOG_PLACE + text, MSAPI::Log::Level::DEBUG)
#define LOG_PROTOCOL(text) MSAPI::logger.Print(LOG_PLACE + text, MSAPI::Log::Level::PROTOCOL)

template <typename T> FORCE_INLINE std::string _S(const T x)
{
#define suppress
#pragma GCC diagnostic push
// Because of std::to_string() has not declared for types less than int.
#pragma GCC diagnostic ignored "-Wsign-promo"
	if constexpr (MSAPI::is_integer_type<T>) {
		return std::to_string(x);
	}
	else if constexpr (std::is_enum_v<T>) {
		using S = std::underlying_type_t<T>;
		return std::to_string(static_cast<S>(x));
	}
	else if constexpr (MSAPI::is_integer_type_ptr<T> || MSAPI::is_integer_type_const_ptr<T>) {
		return std::to_string(*x);
	}
	else if constexpr (std::is_pointer_v<T> && std::is_enum_v<std::remove_pointer_t<T>>) {
		using S = std::underlying_type_t<std::remove_pointer_t<T>>;
		return std::to_string(static_cast<S>(*x));
	}
	else if constexpr (MSAPI::is_integer_type_optional<T>) {
		return x.has_value() ? std::to_string(x.value()) : "";
	}
	else if constexpr (MSAPI::is_integer_type_optional_ptr<T> || MSAPI::is_integer_type_optional_const_ptr<T>) {
		return x->has_value() ? std::to_string(x->value()) : "";
	}
	else if constexpr (std::is_same_v<T, float>) {
		static_assert(
			std::numeric_limits<float>::max_digits10 == 9, "std::numeric_limits<float>::max_digits10 is unexpected");
		return std::format("{:.9f}", x);
	}
	else if constexpr (std::is_same_v<T, double>) {
		static_assert(
			std::numeric_limits<double>::max_digits10 == 17, "std::numeric_limits<double>::max_digits10 is unexpected");
		return std::format("{:.17f}", x);
	}
	else if constexpr (std::is_same_v<T, long double>) {
		static_assert(std::numeric_limits<long double>::max_digits10 == 21,
			"std::numeric_limits<long double>::max_digits10 is unexpected");
		return std::format("{:.21Lf}", x);
	}
	else if constexpr (std::is_pointer_v<T> && std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, float>) {
		return std::format("{:.9f}", *x);
	}
	else if constexpr (std::is_pointer_v<T> && std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, double>) {
		return std::format("{:.17f}", *x);
	}
	else if constexpr (std::is_pointer_v<T>
		&& std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, long double>) {

		return std::format("{:.21Lf}", *x);
	}
	else if constexpr (MSAPI::is_optional_v<T> && std::is_same_v<MSAPI::remove_optional_t<T>, float>) {
		return x.has_value() ? std::format("{:.9f}", x.value()) : "";
	}
	else if constexpr (MSAPI::is_optional_v<T> && std::is_same_v<MSAPI::remove_optional_t<T>, double>) {
		return x.has_value() ? std::format("{:.17f}", x.value()) : "";
	}
	else if constexpr (MSAPI::is_optional_v<T> && std::is_same_v<MSAPI::remove_optional_t<T>, long double>) {
		return x.has_value() ? std::format("{:.21Lf}", x.value()) : "";
	}
	else if constexpr (std::is_pointer_v<T> && MSAPI::is_optional_v<std::remove_cv_t<std::remove_pointer_t<T>>>
		&& std::is_same_v<MSAPI::remove_optional_t<std::remove_cv_t<std::remove_pointer_t<T>>>, float>) {

		return x->has_value() ? std::format("{:.9f}", x->value()) : "";
	}
	else if constexpr (std::is_pointer_v<T> && MSAPI::is_optional_v<std::remove_cv_t<std::remove_pointer_t<T>>>
		&& std::is_same_v<MSAPI::remove_optional_t<std::remove_cv_t<std::remove_pointer_t<T>>>, double>) {

		return x->has_value() ? std::format("{:.17f}", x->value()) : "";
	}
	else if constexpr (std::is_pointer_v<T> && MSAPI::is_optional_v<std::remove_cv_t<std::remove_pointer_t<T>>>
		&& std::is_same_v<MSAPI::remove_optional_t<std::remove_cv_t<std::remove_pointer_t<T>>>, long double>) {

		return x->has_value() ? std::format("{:.21Lf}", x->value()) : "";
	}
	else if constexpr (std::is_same_v<T, bool>) {
		return x ? "true" : "false";
	}
	else if constexpr (std::is_pointer_v<T> && std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, bool>) {
		return *x ? "true" : "false";
	}
	else if constexpr (std::is_same_v<T, std::string>) {
		return x;
	}
	else if constexpr (std::is_pointer_v<T>
		&& std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, std::string>) {
		return *x;
	}
	else if constexpr (std::is_same_v<T, MSAPI::Timer>) {
		return x.ToString();
	}
	else if constexpr (std::is_same_v<T, MSAPI::Timer::Duration>) {
		return x.ToString(MSAPI::Timer::Duration::Type::Nanoseconds);
	}
	else if constexpr (std::is_pointer_v<T>
		&& std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, MSAPI::Timer>) {

		return x->ToString();
	}
	else if constexpr (std::is_pointer_v<T>
		&& std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, MSAPI::Timer::Duration>) {

		return x->ToString(MSAPI::Timer::Duration::Type::Nanoseconds);
	}
	else {
		static_assert(sizeof(T) + 1 == 0, "Unsupported type");
	}
#pragma GCC diagnostic pop
#undef suppress
}

template <typename T>
	requires MSAPI::is_integer_type_optional<T>
struct std::formatter<T> {
	auto parse(std::format_parse_context& ctx) { return ctx.begin(); }

	template <typename FormatContext> auto format(const T& opt, FormatContext& ctx)
	{
		return opt.has_value() ? format_to(ctx.out(), "{}", opt.value()) : format_to(ctx.out(), "");
	}
};

template <typename T>
	requires MSAPI::is_integer_type_optional_ptr<T> || MSAPI::is_integer_type_optional_const_ptr<T>
struct std::formatter<T> {
	auto parse(std::format_parse_context& ctx) { return ctx.begin(); }

	template <typename FormatContext> auto format(const T opt, FormatContext& ctx)
	{
		return opt->has_value() ? format_to(ctx.out(), "{}", opt->value()) : format_to(ctx.out(), "");
	}
};

template <typename T>
	requires MSAPI::is_float_type_optional<T>
struct std::formatter<T> {
	auto parse(std::format_parse_context& ctx) { return ctx.begin(); }

	template <typename FormatContext> auto format(const T& opt, FormatContext& ctx) { return _S(opt); }
};

template <typename T>
	requires MSAPI::is_float_type_optional_ptr<T> || MSAPI::is_float_type_optional_const_ptr<T>
struct std::formatter<T> {
	auto parse(std::format_parse_context& ctx) { return ctx.begin(); }

	template <typename FormatContext> auto format(const T opt, FormatContext& ctx) { return _S(opt); }
};

#endif // MSAPI_LOG_INL