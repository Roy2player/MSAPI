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
#include <array>
#include <cstring>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <pthread.h>
#include <sstream>
#include <string.h>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>

namespace MSAPI {

namespace Test {

namespace Unit {

/**************************
 * @brief Exercises the logger lifecycle, output, level filtering and buffered writes.
 *
 * @param path Test log directory with a trailing slash.
 *
 * @locking Is not required.
 *
 * @return True if all assertions pass.
 */
FORCE_INLINE [[nodiscard]] bool Logger(const std::string& path);

} // namespace Unit

} // namespace Test

namespace Log {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @locking Is not required.
 *
 * @return Description of the active exception as a string view.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] std::string_view CatchAnyException() noexcept;

enum class Level : int8_t { Undefined, Error, Warning, Info, Debug, Protocol, Max };

/**************************
 * @param value The log level enum value.
 *
 * @locking Is not required.
 *
 * @return The string representation of the log level.
 *
 * @test Yes.
 */
[[nodiscard]] constexpr std::string_view EnumToString(Level value) noexcept;

/**************************
 * @param value The log level enum value.
 *
 * @locking Is not required.
 *
 * @return The string representation of the log level for logging purposes.
 *
 * @test Yes.
 */
[[nodiscard]] constexpr std::string_view EnumToLogString(Level value) noexcept;

/**************************
 * @brief Wrapper under similar Logger::Write call with TO_BUFFER destination.
 *
 * @tparam Ts The types of the arguments for the log message pattern.
 *
 * @param level The log level of the message.
 * @param place The call site in Function(Line) format.
 * @param pattern The format string pattern for the log message.
 * @param args The arguments for the format string pattern.
 *
 * @locking Locks in Logger::Write call.
 *
 * @test Yes.
 */
template <typename... Ts>
	requires(sizeof...(Ts) > 0)
FORCE_INLINE void WriteLog(
	Level level, std::string_view place, const std::format_string<Ts...>& pattern, Ts&&... args) noexcept;

/**************************
 * @brief Wrapper under similar Logger::Write call with TO_BUFFER destination.
 *
 * @param level The log level of the message.
 * @param place The call site in Function(Line) format.
 * @param arg The log message content.
 *
 * @locking Locks in Logger::Write call.
 *
 * @test Yes.
 */
FORCE_INLINE void WriteLog(Level level, std::string_view place, std::string_view message) noexcept;

/**************************
 * @brief Checks the global logger's current level before preparing a message.
 *
 * @note LOG_* macros check the level before evaluating their arguments. When preparation takes multiple
 * statements, guard those statements and the matching LOG_* call with IsLevelEnabled().
 *
 * @param level The message level.
 *
 * @locking Is not required.
 *
 * @return True if the global logger enables this level, regardless of whether the reader is running.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] bool IsLevelEnabled(Level level) noexcept;

#define MSAPI_LOG_IF_ENABLED(level, ...)                                                                               \
	do {                                                                                                               \
		if (::MSAPI::Log::IsLevelEnabled(::MSAPI::Log::Level::level)) {                                                \
			::MSAPI::Log::WriteLog(::MSAPI::Log::Level::level, LOG_PLACE, __VA_ARGS__);                                \
		}                                                                                                              \
	} while (false)

#define LOG_ERROR(...) MSAPI_LOG_IF_ENABLED(Error, __VA_ARGS__)
#define LOG_WARNING(...) MSAPI_LOG_IF_ENABLED(Warning, __VA_ARGS__)
#define LOG_INFO(...) MSAPI_LOG_IF_ENABLED(Info, __VA_ARGS__)
#define LOG_DEBUG(...) MSAPI_LOG_IF_ENABLED(Debug, __VA_ARGS__)
#define LOG_PROTOCOL(...) MSAPI_LOG_IF_ENABLED(Protocol, __VA_ARGS__)

} // namespace Log

} // namespace MSAPI

// Both headers use the logging macros and provide types and functions needed by Logger.
#include "io.inl"
#include "lock.inl"

/**************************
 * @brief Converts a supported value to its string representation.
 *
 * @tparam T Value type.
 *
 * @param x Value to convert.
 *
 * @locking Is not required.
 *
 * @return The formatted value or an empty string for an empty optional.
 */
template <typename T> FORCE_INLINE [[nodiscard]] std::string _S(T x);

namespace MSAPI {

namespace Log {

inline constexpr std::string_view EXCEPTION_BEGINNING{ "# LOGGER EXCEPTION ERROR : " };

inline constexpr bool SYNCED{ true };
inline constexpr bool UNSYNCED{};

/**************************
 * @brief Circular container that provides continuous storage with accessor abstraction.
 *
 * @tparam T Type of elements stored in the container.
 * @tparam Size Number of elements in the container.
 *
 * @concurrency Yes.
 */
template <typename T, uint64_t Size>
	requires(Size > 0)
class CircleContainer {
public:
	/**************************
	 * @brief Reserves positions in the ring and derives a separate ticket sequence for each slot.
	 *
	 * @note Positions wrap modulo 2^64. If Size does not divide 2^64, the last lap is partial.
	 * Each slot's last reservation hands off to ticket zero, even when the same slot occurs twice in a row.
	 * A reservation must finish before the same position is issued again after a full counter cycle.
	 *
	 * @concurrency Yes.
	 */
	class Accessor {
	private:
		std::array<T, Size>& m_elements;
		std::atomic<uint64_t> m_counter{};

	public:
		/**************************
		 * @brief Constructs an accessor for the given container.
		 *
		 * @param container The container instance to access.
		 *
		 * @locking Is not required.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE explicit Accessor(CircleContainer<T, Size>& container) noexcept;

		Accessor(const Accessor&) = delete;
		Accessor(Accessor&&) = delete;
		Accessor& operator=(const Accessor&) = delete;
		Accessor& operator=(Accessor&&) = delete;

		/**************************
		 * @locking External synchronization is required to ensure consistent access to the elements.
		 *
		 * @return Container of elements.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] std::array<T, Size>& GetElements() const noexcept;

		/**************************
		 * @locking Is not required.
		 *
		 * @return The number of positions reserved through this accessor modulo 2^64.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetCounter() const noexcept;

		/**************************
		 * @brief Reserves the next position without returning a ticket.
		 *
		 * @tparam Synced Reservation mode, SYNCED or UNSYNCED.
		 *
		 * @locking Same as GetCurrent<Synced>(ticket).
		 *
		 * @return The element at the reserved position.
		 *
		 * @test Yes.
		 */
		template <bool Synced> FORCE_INLINE [[nodiscard]] T& GetCurrent() noexcept;

		/**************************
		 * @brief Reserves the next position and returns its ticket.
		 *
		 * @tparam Synced Whether to reserve the position atomically.
		 *
		 * @param ticket Receives the slot's ticket in the current position cycle.
		 *
		 * @locking Same as GetCurrent<Synced>(ticket, nextTicket).
		 *
		 * @return The element at the reserved position.
		 *
		 * @test Yes.
		 */
		template <bool Synced> FORCE_INLINE [[nodiscard]] T& GetCurrent(uint64_t& ticket) noexcept;

		/**************************
		 * @brief Reserves a position and computes the handoff to the next writer of the same slot.
		 *
		 * @tparam Synced Whether to reserve the position atomically.
		 *
		 * @param ticket Receives the ticket required to write to this slot.
		 * @param nextTicket Receives the ticket to publish after writing.
		 *
		 * @locking SYNCED supports concurrent reservations. UNSYNCED requires external synchronization with
		 * all other reservations on this accessor.
		 *
		 * @return The element at the reserved position.
		 *
		 * @test Yes.
		 */
		template <bool Synced>
		FORCE_INLINE [[nodiscard]] T& GetCurrent(uint64_t& ticket, uint64_t& nextTicket) noexcept;

		// Seed both accessors near the position limit in the rollover test.
		friend bool MSAPI::Test::Unit::Logger(const std::string& path);
	};

private:
	std::array<T, Size> m_elements;
};

const inline thread_local auto T_PTHREAD_ID{ gettid() };

// The writer keeps the prefix here while the reader reuses earlier slots of a split message.
template <uint64_t Size> inline thread_local char T_THREAD_BUFFER[Size];

#ifndef MSAPI_LOGGER_DIAGNOSTIC
#define MSAPI_LOGGER_DIAGNOSTIC 0
#endif

/**************************
 * @brief Counts buffer operations that wait and tracks their total wait time.
 *
 * @concurrency Yes.
 */
class WaitStatistics {
private:
	std::atomic<uint64_t> m_counter{};
	std::atomic<uint64_t> m_nanoseconds{};

public:
	/**************************
	 * @brief Initializes both counters to zero.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE WaitStatistics() noexcept = default;

	WaitStatistics(const WaitStatistics&) = delete;
	WaitStatistics(WaitStatistics&&) = delete;
	WaitStatistics& operator=(const WaitStatistics&) = delete;
	WaitStatistics& operator=(WaitStatistics&&) = delete;

	/**************************
	 * @brief Records one completed wait.
	 *
	 * @param start Timestamp taken before checking the slot.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Record(const Timer& start) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Number of completed waits.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetCounter() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Total time spent waiting in nanoseconds.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetNanoseconds() const noexcept;
};

/**************************
 * @brief Action taken by the reader after printing a queued record.
 */
enum class ReadAction : uint8_t { Undefined, Rotate, Stop, Max };

/**************************
 * @param value The action taken by the reader.
 *
 * @locking Is not required.
 *
 * @return The action name or "Unknown" for an unrecognized value.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] constexpr std::string_view EnumToString(ReadAction value) noexcept;

/**************************
 * @brief Stores one record and hands the slot from a writer to the sole reader and then to the next writer.
 *
 * @note A writer waits until m_turn matches its ticket, then publishes the next ticket in m_writesCounter.
 * A record is ready when the published ticket differs from m_turn, even when that ticket is zero.
 * Only the reader advances m_turn to the published ticket after consuming the record.
 *
 * @tparam BufferSize Size of the buffer in bytes.
 * @tparam BufferAlign Power-of-two alignment in bytes that divides BufferSize.
 *
 * @concurrency Yes.
 */
template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
class Buffer {
public:
	/**************************
	 * @brief Gives the sole reader exclusive access to a published record until the guard releases the slot.
	 *
	 * @note Acquiring the write counter observes the payload. The next writer to the same buffer waits
	 * for the destructor to release its ticket.
	 *
	 * @concurrency Yes.
	 */
	class ReadGuard {
	private:
		Buffer& m_buffer;
		uint64_t m_nextTicket{};

	public:
		/**************************
		 * @brief Begins a read operation by waiting until there is data available to read.
		 *
		 * @note With MSAPI_LOGGER_DIAGNOSTIC enabled, the read operation will track waiting time and count unique
		 * reads.
		 *
		 * @param buffer The buffer to read from.
		 * @param waits Read wait statistics for this logger.
		 *
		 * @locking Is not required.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE explicit ReadGuard(Buffer& buffer, WaitStatistics& waits) noexcept;

		/**************************
		 * @brief Releases the published ticket and notifies waiting writers.
		 *
		 * @locking Is not required.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE ~ReadGuard() noexcept;

		ReadGuard(const ReadGuard&) = delete;
		ReadGuard(ReadGuard&&) = delete;
		ReadGuard& operator=(const ReadGuard&) = delete;
		ReadGuard& operator=(ReadGuard&&) = delete;
	};

private:
	/**************************
	 * @brief Gives one writer exclusive access to a slot until the guard publishes the record.
	 *
	 * @note Only the writer whose ticket matches m_turn may write to this slot.
	 *
	 * @concurrency Yes.
	 */
	class WriteGuard {
	private:
		Buffer& m_buffer;
		const uint64_t m_nextTicket;

	public:
		/**************************
		 * @brief Begins a write operation by waiting until it is this write ticket's turn.
		 *
		 * @note With MSAPI_LOGGER_DIAGNOSTIC enabled, the write operation will track waiting time and count unique
		 * waits.
		 *
		 * @param buffer Slot to publish when the guard leaves scope.
		 * @param ticket The write ticket number indicating the order of this write operation.
		 * @param nextTicket Ticket to publish when the guard leaves scope.
		 * @param waits Write wait statistics for this queue.
		 *
		 * @locking Is not required.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE explicit WriteGuard(
			Buffer& buffer, uint64_t ticket, uint64_t nextTicket, WaitStatistics& waits) noexcept;

		/**************************
		 * @brief Publishes the next ticket and notifies the reader.
		 *
		 * @locking Is not required.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE ~WriteGuard() noexcept;

		WriteGuard(const WriteGuard&) = delete;
		WriteGuard(WriteGuard&&) = delete;
		WriteGuard& operator=(const WriteGuard&) = delete;
		WriteGuard& operator=(WriteGuard&&) = delete;
	};

private:
	uint64_t m_size{};
	char* m_buffer{};
	std::atomic<uint64_t> m_turn{};
	std::atomic<uint64_t> m_writesCounter{};
	ReadAction m_action{};

public:
	/**************************
	 * @brief Constructs an empty buffer instance.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE Buffer() noexcept = default;

	/**************************
	 * @brief Releases the allocated buffer memory if it has been allocated.
	 *
	 * @pre The reader and all writers, including those waiting for their tickets, must have finished.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE ~Buffer() noexcept;

	Buffer(const Buffer&) = delete;
	Buffer(Buffer&&) = delete;
	Buffer& operator=(const Buffer&) = delete;
	Buffer& operator=(Buffer&&) = delete;

	/**************************
	 * @brief Allocates memory for the buffer with the specified alignment and size.
	 *
	 * @pre Allocation must finish before the first read or write.
	 *
	 * @locking The caller serializes allocation.
	 *
	 * @return True if the buffer was successfully allocated or already allocated, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Allocate() noexcept;

	/**************************
	 * @locking The sole reader holds a ReadGuard for this slot.
	 *
	 * @return The size of the buffer in bytes.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetSize() const noexcept;

	/**************************
	 * @locking The sole reader holds a ReadGuard for this slot.
	 *
	 * @return Pointer to the record data, valid until the reader releases the slot.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const char* GetBuffer() const noexcept;

	/**************************
	 * @locking The sole reader holds a ReadGuard for this slot.
	 *
	 * @return The action to take after printing this record.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] ReadAction GetAction() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return The number of records published in this slot modulo its ticket cycle.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetWritesCounter() const noexcept;

	/**************************
	 * @brief Writes the first record into this slot and reserves another slot for each remaining part.
	 *
	 * @note A formatted message that exceeds the available space is formatted again in full. All parts use
	 * the second result and the same prefix. The reader executes the action only after the last part.
	 *
	 * @tparam Accessor Producer accessor for this ring.
	 * @tparam Ts Types of the format arguments. An empty pack selects a ready-to-write string view.
	 *
	 * @param accessor Source of subsequent slots and tickets.
	 * @param ticket Writer's ticket for this slot.
	 * @param nextTicket Ticket to publish for the next writer to this slot.
	 * @param waits Write wait statistics for this queue.
	 * @param exceptionsCounter Formatting exceptions across all slots in this queue.
	 * @param action Action to take after printing the last part.
	 * @param level The log level of the message.
	 * @param place The call site in Function(Line) format.
	 * @param message Message text or checked format string.
	 * @param args Arguments for the format string.
	 *
	 * @pre The slot is allocated and the writer owns a unique ticket for it.
	 *
	 * @locking A WriteGuard publishes each part before the writer reserves the next slot.
	 *
	 * @test Yes.
	 */
	template <typename Accessor, typename... Ts>
	FORCE_INLINE void Write(Accessor& accessor, uint64_t ticket, uint64_t nextTicket, WaitStatistics& waits,
		std::atomic<uint64_t>& exceptionsCounter, ReadAction action, Level level, std::string_view place,
		const std::conditional_t<sizeof...(Ts) == 0, std::string_view, std::format_string<Ts...>>& message,
		Ts&&... args) noexcept;

private:
	/**************************
	 * @brief Finds the largest part that fits without splitting a UTF-8 code point.
	 *
	 * @param message Remaining message bytes.
	 * @param capacity Available bytes after the prefix.
	 *
	 * @locking Is not required.
	 *
	 * @return The part size in bytes, or zero if no complete code point fits.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] static uint64_t GetPartSize(std::string_view message, uint64_t capacity) noexcept;

	/**************************
	 * @brief Replaces the current record with a bounded error report and counts the failure.
	 *
	 * @param exceptionsCounter Formatting exceptions across all slots in this queue.
	 * @param description Error description.
	 *
	 * @locking The caller holds the slot's WriteGuard.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void WriteException(std::atomic<uint64_t>& exceptionsCounter, std::string_view description) noexcept;

	// Initialize an empty slot at its last ticket in the rollover test.
	friend bool MSAPI::Test::Unit::Logger(const std::string& path);
};

/**************************
 * @brief Queues records from multiple writers for one reader in FIFO order.
 *
 * @note Writers share a ticket sequence. They register in 16 groups so that unrelated threads can update
 * different cache lines when entering and leaving Write(). Threads whose IDs map to the same group share
 * a counter safely. The group count limits the space used for counters and the work Stop() does to check them.
 * The reader waits on individual slots. After draining, the producer position counts all published records.
 *
 * @see SetRunning() for how shutdown accounts for writers that race with queue closure.
 *
 * @tparam BuffersCount Count of buffers in the circular container.
 * @tparam BufferSize Size of each buffer.
 * @tparam BufferAlign Alignment of each buffer.
 *
 * @concurrency Yes.
 */
template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
class Buffers {
private:
	/**************************
	 * @brief Tracks active writers and a pending shutdown notification in one atomic word.
	 *
	 * @note Each group occupies its own cache line on targets with 64-byte cache lines.
	 *
	 * @concurrency Yes.
	 */
	class alignas(64) WriterGroup {
	private:
		std::atomic<uint64_t> m_count{};

	public:
		/**************************
		 * @brief Starts with no registered writers and no waiting shutdown thread.
		 *
		 * @locking Is not required.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE WriterGroup() noexcept = default;

		WriterGroup(const WriterGroup&) = delete;
		WriterGroup(WriterGroup&&) = delete;
		WriterGroup& operator=(const WriterGroup&) = delete;
		WriterGroup& operator=(WriterGroup&&) = delete;

		// The guard and SetRunning() coordinate through the same counter.
		friend class Buffers;
	};

	/**************************
	 * @brief Registers a writer before CanWrite() checks the shared queue flags.
	 *
	 * @concurrency No.
	 */
	class BusyWriterGuard {
	private:
		Buffers& m_buffers;
		std::atomic<uint64_t>& m_count;

	public:
		/**************************
		 * @brief Counts the writer until its last part is published or the write is skipped.
		 *
		 * @param buffers Queue that must outlive the writer.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE explicit BusyWriterGuard(Buffers& buffers) noexcept;

		BusyWriterGuard(const BusyWriterGuard&) = delete;
		BusyWriterGuard(BusyWriterGuard&&) = delete;
		BusyWriterGuard& operator=(const BusyWriterGuard&) = delete;
		BusyWriterGuard& operator=(BusyWriterGuard&&) = delete;

		/**************************
		 * @brief Wakes Stop() when the last writer leaves a group being drained.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE ~BusyWriterGuard() noexcept;

		/**************************
		 * @brief Checks whether the registered writer may reserve its first ticket.
		 *
		 * @param action Action requested by the writer.
		 *
		 * @return True if the buffers are allocated and either the queue is open or the action is Stop.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool CanWrite(ReadAction action) const noexcept;
	};

private:
	// All slots have storage. Stop() preserves this flag for the next run.
	static inline constexpr uint64_t ALLOCATED{ 1 << 0 };
	// The reader accepts ordinary writes. Only the final stop record can bypass this flag.
	static inline constexpr uint64_t RUNNING{ 1 << 1 };
	// Writers with the same thread ID modulo this count share a counter.
	static inline constexpr uint64_t GROUP_COUNT{ 16 };
	// The low bit requests a notification when this group drains.
	static inline constexpr uint64_t WAITING{ 1 };
	// The upper bits count writers, including writers waiting for slots.
	static inline constexpr uint64_t ONE_WRITER{ 2 };

private:
	CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount> m_container;
	CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>::Accessor m_accessor{ m_container };
	// Keep the shared flags off the cache line modified by each ticket reservation.
	alignas(WriterGroup) std::atomic<uint64_t> m_state{};
	std::atomic<uint64_t> m_skippedWritesCounter{};
	std::atomic<uint64_t> m_exceptionsCounter{};
	WaitStatistics m_writeWaitStatistics;
	std::array<WriterGroup, GROUP_COUNT> m_groups{};

public:
	/**************************
	 * @brief Constructs the Buffers object.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE Buffers() noexcept = default;

	Buffers(const Buffers&) = delete;
	Buffers(Buffers&&) = delete;
	Buffers& operator=(const Buffers&) = delete;
	Buffers& operator=(Buffers&&) = delete;

	/**************************
	 * @brief Allocates all slots before publishing the allocation flag to writers.
	 *
	 * @locking The caller serializes allocation. Logger::Start holds m_lifecycleLock.
	 *
	 * @return True if all buffers were successfully allocated, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Allocate() noexcept;

	/**************************
	 * @brief Enables buffered writes or closes the queue to new writers and waits for accepted messages.
	 *
	 * @note Shutdown clears RUNNING before setting WAITING in each group. A writer that registers before
	 * its group's update either finishes first or contributes to the count that shutdown waits on.
	 * Every counter change is a read-modify-write operation, so later registrations acquire the release
	 * sequence started by setting WAITING, even after shutdown clears that bit. These writers see the
	 * closed queue or a subsequent restart. Shutdown can therefore drain each group once.
	 *
	 * @param running Whether to accept new messages.
	 *
	 * @pre Keep the reader running until all accepted writers finish.
	 *
	 * @locking The caller serializes changes to the running state.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void SetRunning(bool running) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Reserved records modulo 2^64, including writes still in progress. After the writers drain,
	 * this is the number of published records. Individual slot counters can wrap at different positions.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetWritesCounter() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Total skipped writes.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetSkippedWritesCounter() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Number of formatting exceptions across all slots in this queue.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetExceptionsCounter() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Write wait statistics for this queue.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const WaitStatistics& GetWriteWaitStatistics() const noexcept;

	/**************************
	 * @locking External synchronization is required.
	 *
	 * @return The circular container of buffers.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>& GetContainer() noexcept;

	/**************************
	 * @brief Queues one complete message. Counts rejected writes without reserving a slot.
	 *
	 * @note Ordinary writes require allocated buffers and a running reader. The guard registers before
	 * checking these flags. An accepted writer stays registered while waiting for slots and publishing
	 * every part of the message, even if Stop() closes the queue in the meantime.
	 *
	 * @tparam Args Types of the checked message arguments.
	 *
	 * @param action Action to take after printing the last part.
	 * @param args Arguments for Buffer::Write.
	 *
	 * @pre Only Logger::Stop() may post ReadAction::Stop, after SetRunning(false) returns.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	template <typename... Args> inline void Write(ReadAction action, Args&&... args) noexcept;

	// Access the producer position before starting the rollover test.
	friend bool MSAPI::Test::Unit::Logger(const std::string& path);
};

inline constexpr bool TO_BUFFER{ true };
inline constexpr bool DIRECTLY{};

/**************************
 * @brief Logger based on "Multiply writers - one reader" functional model with FIFO ordering. Supports two
 * destinations: file and console. In file logging can be separated by days.
 *
 * @attention
 * - Logging is not async-signal-safe. Use SignalHandler to dispatch signals on a dedicated thread.
 * - The logger must outlive all potential writers. Stop it late in application shutdown. Continuous write
 *   attempts can delay Stop() even when the logger skips them.
 * - Constructing the logger disables synchronization between C and C++ I/O buffers.
 * - By default logging to file is enabled and logging to console is disabled, the default logging level is Warning,
 * separate days is disabled.
 * - Formatters must never log, directly or indirectly. A nested write can deadlock while the outer
 *   write holds a ring slot or the output lock.
 * - Use WriteToConsole() on the same logger instance for concurrent output to std::cout. Other instances
 *   and direct writes to std::cout do not share its lock.
 * - The logger preserves code point boundaries when splitting valid UTF-8. It does not validate the input
 *   or keep grapheme clusters together.
 *
 * @note Logger methods contain exceptions from formatting and output. Exceptions raised while evaluating
 * arguments before the call remain the caller's responsibility.
 * @note LOG_* macros filter by level before evaluating their arguments. For work performed solely to build
 * a message outside the macro, use IsLevelEnabled() with the same level. Write() bypasses level filtering.
 * @note Before the first Start() and after Stop() returns, the logger skips and counts TO_BUFFER writes until the
 * reader starts. These messages never enter the queue. DIRECTLY writes remain available.
 * @note The writer captures the timestamp just before formatting the prefix, after evaluating the arguments
 * and acquiring the first buffer slot (TO_BUFFER) or the output lock (DIRECTLY). Expensive arguments and
 * waits for the slot or lock can make the timestamp later than the event.
 * @note All parts of a long queued message share the same prefix and timestamp. Other writers can insert records
 * between parts. Each part counts as a separate write and read. If the next code point cannot fit after the
 * prefix, the logger records a buffer error and discards the remaining text. Earlier parts stay in the log.
 * @note Formatters and arguments must support repeated formatting. DIRECTLY formats the message once per
 * destination with the same timestamp. TO_BUFFER formats an oversized message again into a temporary string.
 * A formatting failure replaces a queued message with an error record before the first part is published.
 * The logger splits ready-to-write strings directly.
 * @note A disabled LOG_* call costs one level check. Each TO_BUFFER call registers in one writer group
 * and checks the queue flags. Accepted writers reserve one ticket per record and wait only for their own
 * slots to copy or format the message. A single reader consumes and releases the slots in ticket order.
 * @note Includes five logging levels: PROTOCOL, DEBUG, INFO, WARNING, and ERROR - from high to low priority. Higher
 * level includes all lower levels. Log entry pattern is: "# YYYY-MM-DD HH:MM:SS.NNNNNNNNN {:<8 Level} {:>7 Pthread id}
 * Function(Line) Message.\n"
 * @note At midnight UTC+0, the daily timer queues a rotation record. The reader switches files in FIFO order
 * without stopping the logger. If opening the next file fails, the reader keeps the current file if still usable.
 * A failed write or flush closes the file until a successful rotation or restart. The logger counts
 * directory creation and file open failures even when the reader starts successfully. It reports these failures
 * through DIRECTLY. It reports write, flush and close errors to std::cout only when console output is enabled.
 * @note Console write failures count as exceptions even when std::cout does not throw. Failures while reporting
 * errors count as suppressed exceptions. The logger leaves the stream state and exception mask to the caller.
 * @note Each logger accumulates its own statistics across restarts. Stop() prints them before the final file close
 * and console flush. Errors from these operations appear in the counters on the next run.
 * @note With MSAPI_LOGGER_DIAGNOSTIC enabled, the logger will track waiting times and counts for both unique reads and
 * writes. Results will be printed in info level at the successful stop.
 *
 * @see Buffers::Write() for admission rules, Buffers::SetRunning() for writer synchronization, Stop()
 * for shutdown behavior, and guidelines/logging.md for logging conventions.
 *
 * @tparam BuffersCount Count of buffers in the circular container.
 * @tparam BufferSize Size of each buffer.
 * @tparam BufferAlign Alignment of each buffer.
 * @tparam FileBufferSize Size of the file stream buffer in bytes.
 *
 * @concurrency Yes.
 */
template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
class Logger : private Timer::Event::IHandler {
private:
	// OpenFile prepares the log directory at startup.
	static inline constexpr bool NEW{};
	// OpenFile flushes the current stream before switching files.
	static inline constexpr bool ROTATE{ true };
	// Identify the logger served by this thread without reading m_thread outside m_lifecycleLock.
	static inline thread_local const Logger* T_READER_LOGGER{};

private:
	std::atomic<uint64_t> m_exceptionsCounter{};
	std::atomic<uint64_t> m_suppressedExceptionsCounter{};
	Buffers<BuffersCount, BufferSize, BufferAlign> m_buffers;
	CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>::Accessor m_accessor{ m_buffers.GetContainer() };
	WaitStatistics m_readWaitStatistics;
	pthread_t m_thread{};
	std::string m_name;
	std::string m_parentDirectory;
	Timer::Event m_timerToSeparate{ this };
	// The storage must outlive the stream that borrows it.
	std::array<char, FileBufferSize> m_fileBuffer;
	// OpenFile constructs the stream inside its exception handler. Only a usable stream stays engaged.
	std::optional<std::ofstream> m_fd;
	mutable Lock::Atomic m_directWriteLock;
	mutable Lock::Atomic m_lifecycleLock;
	std::atomic<bool> m_isRunning{};
	std::atomic<bool> m_doSeparateDays{};
	std::atomic<bool> m_toFile{ true };
	std::atomic<bool> m_toConsole{};
	std::atomic<Level> m_level{ Level::Warning };

public:
	/**************************
	 * @brief Requests independent C and C++ I/O buffers. Counts initialization failures without using the console.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE Logger() noexcept;

	/**************************
	 * @brief Stops the logger before destruction if it is still running.
	 *
	 * @pre All external writers must have finished.
	 *
	 * @locking Locks in Stop().
	 *
	 * @test Yes.
	 */
	FORCE_INLINE ~Logger() noexcept;

	Logger(const Logger&) = delete;
	Logger(Logger&&) = delete;
	Logger& operator=(const Logger&) = delete;
	Logger& operator=(Logger&&) = delete;

public:
	/**************************
	 * @brief Stops the logger if it is running. Prints final statistics about writes and reads from buffers on
	 * successful stop.
	 *
	 * @note This call does not deallocate the allocated buffers. A call from the reader itself is rejected
	 * before taking m_lifecycleLock because Start() and Stop() can both be waiting for the reader.
	 * If joining fails, Stop() waits for the reader to finish using the logger before returning.
	 * @note The reader snapshots the counters before writing the final statistics at debug level. Errors while
	 * printing the statistics, closing the file or flushing the console are counted after this snapshot.
	 * @note Stop() closes the queue and keeps the reader running while it waits for each writer group.
	 * It queues the stop marker only after writers publish every part of each accepted message.
	 * With MSAPI_LOGGER_DIAGNOSTIC enabled, the logger announces shutdown before closing the queue and
	 * attaches the marker to the Info-level diagnostic statistics. Otherwise the announcement carries the marker.
	 * The logger skips and counts later buffered writes until the next successful Start(). Direct output
	 * remains available.
	 *
	 * @see Buffers::SetRunning() for how writers synchronize with shutdown.
	 *
	 * @locking The reader returns without locking. Other callers hold m_lifecycleLock until the reader closes
	 * its output and exits. Direct writes take m_directWriteLock.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Stop() noexcept;

	/**************************
	 * @brief Starts the logger in own pthread if it is not started yet.
	 *
	 * @note Buffer allocation or reader creation failure prevents startup. Failure to open the file or
	 * start the rotation timer leaves the reader running.
	 * @note File path is: "{parentDirectory}/{name}_{YYYY-MM-DD_HH:MM:SS.NNNNNNNNN}.log"
	 *
	 * @tparam NameType Universal reference string type for name.
	 *
	 * @param name The name of the logger. If empty, the logger will be assigned a default name "Unnamed". All spaces in
	 * the name will be replaced with underscores.
	 * @param parentDirectory The parent directory where log files will be stored in own logs subdirectory. Must not be
	 * empty. Trailing slash will be added if missing. Will be created with 0755 permissions if it does not exist.
	 *
	 * @locking Holds m_lifecycleLock and takes m_directWriteLock for direct output and file operations.
	 *
	 * @return True if the reader started, false otherwise.
	 *
	 * @test Yes.
	 */
	template <typename NameType>
		requires std::is_same_v<std::decay_t<NameType>, std::string> || std::is_convertible_v<NameType, std::string>
	FORCE_INLINE [[nodiscard]] bool Start(NameType&& name, std::string_view parentDirectory) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return True if the logger is running, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool IsRunning() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return True if the logger is set to separate days, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool GetDoSeparateDays() const noexcept;

	/**************************
	 * @brief Set whether the logger should separate logs by days. Works only when the logger is not running.
	 *
	 * @param value The new value indicating whether to separate logs by days.
	 *
	 * @locking Tries to acquire m_lifecycleLock without waiting.
	 *
	 * @return False if the lock is busy or the running logger would need a setting change, true otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool SetDoSeparateDays(bool value) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return The current logging level.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] Level GetLevel() const noexcept;

	/**************************
	 * @brief Set the logging level. Works on started logger as well.
	 *
	 * @locking Is not required.
	 *
	 * @param value The new logging level to set.
	 *
	 * @return True if the logging level was updated or remained the same, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool SetLevel(Level value) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return True if logs are directed to the file, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool GetToFile() const noexcept;

	/**************************
	 * @brief Set whether logs should be directed to the file. Works only when the logger is not running.
	 *
	 * @param value The new value indicating whether to direct logs to the file.
	 *
	 * @locking Tries to acquire m_lifecycleLock without waiting.
	 *
	 * @return False if the lock is busy or the running logger would need a setting change, true otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool SetToFile(bool value) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return True if logs are directed to the console, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool GetToConsole() const noexcept;

	/**************************
	 * @brief Set whether logs should be directed to the console. Works only when the logger is not running.
	 *
	 * @param value The new value indicating whether to direct logs to the console.
	 *
	 * @locking Tries to acquire m_lifecycleLock without waiting.
	 *
	 * @return False if the lock is busy or the running logger would need a setting change, true otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool SetToConsole(bool value) noexcept;

	/**************************
	 * @brief Writes a line to std::cout and flushes it without adding a log prefix or writing to the file.
	 *
	 * @note Console output is available regardless of the logger state, level and console setting.
	 *
	 * @param message The text to print before the newline.
	 *
	 * @locking Holds m_directWriteLock for the entire line and flush.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void WriteToConsole(std::string_view message) noexcept;

	/**************************
	 * @brief Writes a log message to the specified destination based on the specified format string pattern and
	 * arguments.
	 *
	 * @note The sole reader prints queued messages one slot at a time. Long messages can span multiple slots.
	 * Direct messages bypass the queue and use the output lock.
	 * @note If exception reporting encounters other exception during logging, it will be skipped.
	 *
	 * @tparam Destination The destination type for the log message.
	 * @tparam Ts The types of the arguments for the log message pattern.
	 *
	 * @param level The log level of the message.
	 * @param place The call site in Function(Line) format.
	 * @param pattern The format string pattern for the log message.
	 * @param args The arguments for the format string pattern.
	 *
	 * @locking Holds m_directWriteLock during direct output.
	 *
	 * @test Yes.
	 */
	template <bool Destination, typename... Ts>
		requires(sizeof...(Ts) > 0)
	FORCE_INLINE void Write(
		Level level, std::string_view place, const std::format_string<Ts...>& pattern, Ts&&... args) noexcept;

	/**************************
	 * @brief Writes a complete log message to the specified destination.
	 *
	 * @note The sole reader prints queued messages one slot at a time. Long messages can span multiple slots.
	 * Direct messages bypass the queue and use the output lock.
	 * @note If exception reporting encounters other exception during logging, it will be skipped.
	 *
	 * @tparam Destination The destination type for the log message.
	 *
	 * @param level The log level of the message.
	 * @param place The call site in Function(Line) format.
	 * @param message The log message content.
	 *
	 * @locking Holds m_directWriteLock during direct output.
	 *
	 * @test Yes.
	 */
	template <bool Destination>
	FORCE_INLINE void Write(Level level, std::string_view place, std::string_view message) noexcept;

private:
	/**************************
	 * @brief Reads messages from buffers in the loop. Drains the queue through the stop record, prints statistics,
	 * closes the file and flushes the console.
	 *
	 * @note Each output operation handles its own errors so a failed record cannot stop the reader.
	 *
	 * @locking Takes m_directWriteLock for output and file closure.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void ReadLoop() noexcept;

	/**************************
	 * @brief Counts a console write failure when the stream sets an error flag without throwing.
	 *
	 * @param counter The exceptions counter for a log record or the suppressed exceptions counter for an error report.
	 *
	 * @locking The caller holds m_directWriteLock.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE static void CheckConsole(std::atomic<uint64_t>& counter) noexcept;

	/**************************
	 * @brief Closes the failed stream, counts the failure and reports it to the console when enabled.
	 *
	 * @note A failed report increments the suppressed exceptions counter.
	 *
	 * @param operation The file operation that failed.
	 *
	 * @locking The caller holds m_directWriteLock.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void HandleFileFailure(const char* operation) noexcept;

	/**************************
	 * @brief Closes an open stream and checks for errors while flushing pending data.
	 *
	 * @locking The caller holds m_directWriteLock.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void CloseFile() noexcept;

	/**************************
	 * @brief Opens the next log file and keeps the previous stream if it flushed successfully and opening fails.
	 *
	 * @tparam Mode Whether the reader is switching files during logging or creating a new log file.
	 *
	 * @locking Acquires m_directWriteLock when switching streams and during direct error reporting.
	 *
	 * @return The opened file path on success, otherwise an empty string.
	 *
	 * @test Yes.
	 */
	template <bool Mode> FORCE_INLINE [[nodiscard]] std::string OpenFile() noexcept;

	/**************************
	 * @brief Prints a queued record to the file and console if enabled.
	 *
	 * @note If exception reporting encounters other exception during logging, it will be skipped.
	 *
	 * @param message The log message content.
	 *
	 * @locking Holds m_directWriteLock for the entire record.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Print(std::string_view message) noexcept;

	// Timer::Event::IHandler
	/**************************
	 * @brief Handles timer events for separating log files by days.
	 *
	 * @param event The timer event to handle.
	 *
	 * @locking Takes m_lifecycleLock only for the stopped logger warning. Rotation can race with Stop().
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void HandleEvent(const Timer::Event& event) noexcept final;

	// Allow the unit test to deliver the daily timer event without waiting for midnight UTC+0.
	friend bool MSAPI::Test::Unit::Logger(const std::string& path);
};

constexpr inline uint64_t BUFFERS_COUNT{ 1024 };
constexpr inline uint64_t BUFFER_SIZE{ 4096 };
constexpr inline uint64_t BUFFER_ALIGN{ 4096 };
constexpr inline uint64_t FILE_BUFFER_SIZE{ 64 * 1024 };

inline Logger<BUFFERS_COUNT, BUFFER_SIZE, BUFFER_ALIGN, FILE_BUFFER_SIZE> logger{};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
CircleContainer::Accessor
---------------------------------------------------------------------------------*/

template <typename T, uint64_t Size>
	requires(Size > 0)
FORCE_INLINE CircleContainer<T, Size>::Accessor::Accessor(CircleContainer<T, Size>& container) noexcept
	: m_elements{ container.m_elements }
{
}

template <typename T, uint64_t Size>
	requires(Size > 0)
FORCE_INLINE [[nodiscard]] std::array<T, Size>& CircleContainer<T, Size>::Accessor::GetElements() const noexcept
{
	return m_elements;
}

template <typename T, uint64_t Size>
	requires(Size > 0)
FORCE_INLINE [[nodiscard]] uint64_t CircleContainer<T, Size>::Accessor::GetCounter() const noexcept
{
	return m_counter.load(std::memory_order_relaxed);
}

template <typename T, uint64_t Size>
	requires(Size > 0)
template <bool Synced>
FORCE_INLINE [[nodiscard]] T& CircleContainer<T, Size>::Accessor::GetCurrent() noexcept
{
	uint64_t ticket{};
	return GetCurrent<Synced>(ticket);
}

template <typename T, uint64_t Size>
	requires(Size > 0)
template <bool Synced>
FORCE_INLINE [[nodiscard]] T& CircleContainer<T, Size>::Accessor::GetCurrent(uint64_t& ticket) noexcept
{
	uint64_t nextTicket{};
	return GetCurrent<Synced>(ticket, nextTicket);
}

template <typename T, uint64_t Size>
	requires(Size > 0)
template <bool Synced>
FORCE_INLINE [[nodiscard]] T& CircleContainer<T, Size>::Accessor::GetCurrent(
	uint64_t& ticket, uint64_t& nextTicket) noexcept
{
	uint64_t position{};
	if constexpr (Synced) {
		position = m_counter.fetch_add(1, std::memory_order_relaxed);
	}
	else {
		position = m_counter.load(std::memory_order_relaxed);
		m_counter.store(position + 1, std::memory_order_relaxed);
	}

	ticket = position / Size;
	// Wrap before dividing. For each slot's last position the sum wraps into [0, Size), giving ticket zero.
	nextTicket = (position + Size) / Size;
	return m_elements[position % Size];
}

/*---------------------------------------------------------------------------------
WaitStatistics
---------------------------------------------------------------------------------*/

FORCE_INLINE void WaitStatistics::Record(const Timer& start) noexcept
{
	(void)m_counter.fetch_add(1, std::memory_order_relaxed);
	(void)m_nanoseconds.fetch_add(
		static_cast<uint64_t>(Timer::Duration{ Timer{} - start }.GetNanoseconds()), std::memory_order_relaxed);
}

FORCE_INLINE [[nodiscard]] uint64_t WaitStatistics::GetCounter() const noexcept
{
	return m_counter.load(std::memory_order_acquire);
}

FORCE_INLINE [[nodiscard]] uint64_t WaitStatistics::GetNanoseconds() const noexcept
{
	return m_nanoseconds.load(std::memory_order_acquire);
}

/*---------------------------------------------------------------------------------
Buffer::ReadGuard
---------------------------------------------------------------------------------*/

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE Buffer<BufferSize, BufferAlign>::ReadGuard::ReadGuard(Buffer& buffer, WaitStatistics& waits) noexcept
	: m_buffer{ buffer }
{
	const auto turn{ m_buffer.m_turn.load(std::memory_order_acquire) };

	if constexpr (MSAPI_LOGGER_DIAGNOSTIC) {
		const Timer timestamp{};
		bool waited{};
		while (true) {
			m_nextTicket = m_buffer.m_writesCounter.load(std::memory_order_acquire);
			if (m_nextTicket != turn) [[likely]] {
				if (waited) {
					waits.Record(timestamp);
				}
				return;
			}

			waited = true;
			m_buffer.m_writesCounter.wait(turn, std::memory_order_acquire);
		}
	}
	else {
		while (true) {
			m_nextTicket = m_buffer.m_writesCounter.load(std::memory_order_acquire);
			if (m_nextTicket != turn) [[likely]] {
				return;
			}

			m_buffer.m_writesCounter.wait(turn, std::memory_order_acquire);
		}
	}
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE Buffer<BufferSize, BufferAlign>::ReadGuard::~ReadGuard() noexcept
{
	m_buffer.m_turn.store(m_nextTicket, std::memory_order_release);
	m_buffer.m_turn.notify_all();
}

/*---------------------------------------------------------------------------------
Buffer::WriteGuard
---------------------------------------------------------------------------------*/

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
				&& BufferSize % BufferAlign == 0)
FORCE_INLINE Buffer<BufferSize, BufferAlign>::WriteGuard::WriteGuard(
	Buffer& buffer, const uint64_t ticket, const uint64_t nextTicket, WaitStatistics& waits) noexcept
	: m_buffer{ buffer }
	, m_nextTicket{ nextTicket }
{
	if constexpr (MSAPI_LOGGER_DIAGNOSTIC) {
		const Timer timestamp{};
		bool waited{};

		while (true) {
			const auto turn{ m_buffer.m_turn.load(std::memory_order_acquire) };
			if (turn == ticket) [[likely]] {
				if (waited) {
					waits.Record(timestamp);
				}
				return;
			}

			waited = true;
			m_buffer.m_turn.wait(turn, std::memory_order_acquire);
		}
	}
	else {
		while (true) {
			const auto turn{ m_buffer.m_turn.load(std::memory_order_acquire) };
			if (turn == ticket) [[likely]] {
				return;
			}

			m_buffer.m_turn.wait(turn, std::memory_order_acquire);
		}
	}
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE Buffer<BufferSize, BufferAlign>::WriteGuard::~WriteGuard() noexcept
{
	m_buffer.m_writesCounter.store(m_nextTicket, std::memory_order_release);
	m_buffer.m_writesCounter.notify_one();
}

/*---------------------------------------------------------------------------------
Buffer
---------------------------------------------------------------------------------*/

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE Buffer<BufferSize, BufferAlign>::~Buffer() noexcept
{
	if (m_buffer != nullptr) [[likely]] {
		free(m_buffer);
	}
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE [[nodiscard]] bool Buffer<BufferSize, BufferAlign>::Allocate() noexcept
{
	if (m_buffer != nullptr) [[likely]] {
		return true;
	}

	m_buffer = static_cast<char*>(aligned_alloc(BufferAlign, BufferSize));
	return m_buffer != nullptr;
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE [[nodiscard]] uint64_t Buffer<BufferSize, BufferAlign>::GetSize() const noexcept
{
	return m_size;
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE [[nodiscard]] const char* Buffer<BufferSize, BufferAlign>::GetBuffer() const noexcept
{
	return m_buffer;
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE [[nodiscard]] ReadAction Buffer<BufferSize, BufferAlign>::GetAction() const noexcept
{
	return m_action;
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE [[nodiscard]] uint64_t Buffer<BufferSize, BufferAlign>::GetWritesCounter() const noexcept
{
	return m_writesCounter.load(std::memory_order_relaxed);
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
template <typename Accessor, typename... Ts>
FORCE_INLINE void Buffer<BufferSize, BufferAlign>::Write(Accessor& accessor, uint64_t ticket, uint64_t nextTicket,
	WaitStatistics& waits, std::atomic<uint64_t>& exceptionsCounter, const ReadAction action, const Level level,
	const std::string_view place,
	const std::conditional_t<sizeof...(Ts) == 0, std::string_view, std::format_string<Ts...>>& message,
	Ts&&... args) noexcept
{
	constexpr std::string_view noSpace{ "No space for the next UTF-8 code point after the log prefix" };
	std::optional<std::string> formatted;
	std::string_view remaining;
	uint64_t prefixSize{};
	{
		const WriteGuard _{ *this, ticket, nextTicket, waits };
		m_action = action;
		try {
			const auto prefix{ std::format_to_n(m_buffer, BufferSize, "# {} {} {:>7} {} ", Timer{},
				EnumToLogString(level), /*6 is max PID digits on x64 + 1*/ T_PTHREAD_ID, place) };
			prefixSize = static_cast<uint64_t>(prefix.size);
			if (prefixSize > BufferSize) [[unlikely]] {
				WriteException(exceptionsCounter, "Log prefix exceeds the buffer size");
				return;
			}

			const auto capacity{ BufferSize - prefixSize };
			if constexpr (sizeof...(Ts) == 0) {
				remaining = message;
			}
			else {
				const auto result{ std::format_to_n(
					prefix.out, static_cast<int64_t>(capacity), message, std::forward<Ts>(args)...) };
				if (static_cast<uint64_t>(result.size) <= capacity) [[likely]] {
					m_size = static_cast<uint64_t>(result.out - m_buffer);
					return;
				}

				// format_to_n reports the full length but discards the tail. Never mix two formatter results.
				formatted.emplace();
				formatted->reserve(static_cast<uint64_t>(result.size));
				std::format_to(std::back_inserter(*formatted), message, std::forward<Ts>(args)...);
				remaining = *formatted;
			}

			// Second formatting can fit into the buffer.
			if (remaining.size() <= capacity) [[likely]] {
				if (!remaining.empty()) {
					memcpy(prefix.out, remaining.data(), remaining.size());
				}
				m_size = prefixSize + remaining.size();
				return;
			}

			const auto size{ GetPartSize(remaining, capacity) };
			if (size == 0) [[unlikely]] {
				WriteException(exceptionsCounter, noSpace);
				return;
			}

			// The reader can release this slot for reuse as soon as the guard publishes it.
			memcpy(T_THREAD_BUFFER<BufferSize>, m_buffer, prefixSize);
			memcpy(prefix.out, remaining.data(), size);
			remaining.remove_prefix(size);
			m_size = prefixSize + size;
			m_action = ReadAction::Undefined;
		}
		catch (...) {
			WriteException(exceptionsCounter, CatchAnyException());
			return;
		}
	}

	const auto capacity{ BufferSize - prefixSize };
	while (!remaining.empty()) {
		auto& next{ accessor.template GetCurrent<SYNCED>(ticket, nextTicket) };
		const WriteGuard _{ next, ticket, nextTicket, waits };
		const auto size{ GetPartSize(remaining, capacity) };
		if (size == 0) [[unlikely]] {
			next.m_action = action;
			next.WriteException(exceptionsCounter, noSpace);
			return;
		}

		memcpy(next.m_buffer, T_THREAD_BUFFER<BufferSize>, prefixSize);
		memcpy(next.m_buffer + prefixSize, remaining.data(), size);
		next.m_size = prefixSize + size;
		remaining.remove_prefix(size);
		next.m_action = remaining.empty() ? action : ReadAction::Undefined;
	}
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE [[nodiscard]] uint64_t Buffer<BufferSize, BufferAlign>::GetPartSize(
	const std::string_view message, const uint64_t capacity) noexcept
{
	if (message.size() <= capacity) {
		return message.size();
	}

	// The next part must not start with a UTF-8 continuation byte (10xxxxxx).
	auto size{ capacity };
	while ((static_cast<uint8_t>(message[size]) & 0xC0) == 0x80) {
		// More than three continuation bytes cannot belong to one code point. Keep the original byte split.
		if (size == 0 || capacity - size == 3) [[unlikely]] {
			return capacity;
		}
		--size;
	}
	return size;
}

template <uint64_t BufferSize, uint64_t BufferAlign>
	requires(BufferSize > 0 && BufferSize % 8 == 0 && BufferAlign > 0 && ((BufferAlign & (BufferAlign - 1)) == 0)
		&& BufferSize % BufferAlign == 0)
FORCE_INLINE void Buffer<BufferSize, BufferAlign>::WriteException(
	std::atomic<uint64_t>& exceptionsCounter, const std::string_view description) noexcept
{
	(void)exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
	constexpr auto prefixSize{ std::min(BufferSize, EXCEPTION_BEGINNING.size()) };
	memcpy(m_buffer, EXCEPTION_BEGINNING.data(), prefixSize);
	const auto size{ GetPartSize(description, BufferSize - prefixSize) };
	if (size != 0) {
		memcpy(m_buffer + prefixSize, description.data(), size);
	}
	m_size = prefixSize + size;
}

/*---------------------------------------------------------------------------------
Buffers::BusyWriterGuard
---------------------------------------------------------------------------------*/

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE Buffers<BuffersCount, BufferSize, BufferAlign>::BusyWriterGuard::BusyWriterGuard(Buffers& buffers) noexcept
	: m_buffers{ buffers }
	// Friendship access. Keep the same counter for the entire message, including all continuations.
	, m_count{ buffers.m_groups[static_cast<uint64_t>(T_PTHREAD_ID) % GROUP_COUNT].m_count }
{
	// Registration must precede the flag check so Stop() can account for a writer paused between them.
	(void)m_count.fetch_add(ONE_WRITER, std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE Buffers<BuffersCount, BufferSize, BufferAlign>::BusyWriterGuard::~BusyWriterGuard() noexcept
{
	const auto state{ m_count.fetch_sub(ONE_WRITER, std::memory_order_release) };
	if (state == (WAITING | ONE_WRITER)) [[unlikely]] {
		m_count.notify_one();
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE [[nodiscard]] bool Buffers<BuffersCount, BufferSize, BufferAlign>::BusyWriterGuard::CanWrite(
	const ReadAction action) const noexcept
{
	const auto flags{ m_buffers.m_state.load(std::memory_order_acquire) };
	return (flags & ALLOCATED) != 0 && ((flags & RUNNING) != 0 || action == ReadAction::Stop);
}

/*---------------------------------------------------------------------------------
Buffers
---------------------------------------------------------------------------------*/

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE [[nodiscard]] bool Buffers<BuffersCount, BufferSize, BufferAlign>::Allocate() noexcept
{
	if ((m_state.load(std::memory_order_acquire) & ALLOCATED) != 0) {
		return true;
	}

	for (auto& buffer : m_accessor.GetElements()) {
		if (!buffer.Allocate()) [[unlikely]] {
			return false;
		}
	}

	(void)m_state.fetch_or(ALLOCATED, std::memory_order_release);
	return true;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE void Buffers<BuffersCount, BufferSize, BufferAlign>::SetRunning(const bool running) noexcept
{
	if (running) {
		(void)m_state.fetch_or(RUNNING, std::memory_order_release);
		return;
	}

	(void)m_state.fetch_and(~RUNNING, std::memory_order_release);
	constexpr uint32_t spinCount{ 16 };
	for (auto& group : m_groups) {
		// Friendship access.
		auto& count{ group.m_count };

		// Publish closure even for idle groups. Add WAITING to the old value returned by fetch_or.
		auto state{ count.fetch_or(WAITING, std::memory_order_acq_rel) | WAITING };

		// Spin briefly for short writes, then let the last writer in this group wake us.
		uint32_t spin{};
		while (state != WAITING) {
			if (spin < spinCount) {
				++spin;
			}
			else {
				count.wait(state, std::memory_order_relaxed);
			}
			state = count.load(std::memory_order_acquire);
		}

		// A rejected write can register after the zero check. Preserve its count when clearing WAITING.
		(void)count.fetch_and(~WAITING, std::memory_order_release);
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE [[nodiscard]] uint64_t Buffers<BuffersCount, BufferSize, BufferAlign>::GetWritesCounter() const noexcept
{
	return m_accessor.GetCounter();
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE [[nodiscard]] uint64_t
Buffers<BuffersCount, BufferSize, BufferAlign>::GetSkippedWritesCounter() const noexcept
{
	return m_skippedWritesCounter.load(std::memory_order_relaxed);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE [[nodiscard]] uint64_t
Buffers<BuffersCount, BufferSize, BufferAlign>::GetExceptionsCounter() const noexcept
{
	return m_exceptionsCounter.load(std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE [[nodiscard]] const WaitStatistics&
Buffers<BuffersCount, BufferSize, BufferAlign>::GetWriteWaitStatistics() const noexcept
{
	return m_writeWaitStatistics;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
FORCE_INLINE CircleContainer<Buffer<BufferSize, BufferAlign>, BuffersCount>&
Buffers<BuffersCount, BufferSize, BufferAlign>::GetContainer() noexcept
{
	return m_container;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign>
	requires(BuffersCount > 0)
template <typename... Args>
inline void Buffers<BuffersCount, BufferSize, BufferAlign>::Write(const ReadAction action, Args&&... args) noexcept
{
	const BusyWriterGuard writer{ *this };
	if (!writer.CanWrite(action)) [[unlikely]] {
		m_skippedWritesCounter.fetch_add(1, std::memory_order_relaxed);
		return;
	}

	uint64_t ticket{};
	uint64_t nextTicket{};
	auto& buffer{ m_accessor.template GetCurrent<SYNCED>(ticket, nextTicket) };
	buffer.Write(m_accessor, ticket, nextTicket, m_writeWaitStatistics, m_exceptionsCounter, action,
		std::forward<Args>(args)...);
}

/*---------------------------------------------------------------------------------
Logger
---------------------------------------------------------------------------------*/

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::Logger() noexcept
{
	try {
		std::ios_base::sync_with_stdio(false);
	}
	catch (...) {
		// The console itself may be unavailable during initialization.
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::~Logger() noexcept
{
	if (IsRunning()) {
		// Read/Write lock inside.
		Stop();
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::Stop() noexcept
{
	if (T_READER_LOGGER == this) [[unlikely]] {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		return;
	}

	const Lock::Atomic::Guard _{ m_lifecycleLock };

	if (!m_isRunning.load(std::memory_order_acquire)) [[unlikely]] {
		Write<DIRECTLY>(Level::Debug, LOG_PLACE, "Logger already stopped");
		return;
	}

	try {
		if (m_timerToSeparate.IsRunning()) {
			m_timerToSeparate.Stop();
		}
	}
	catch (...) {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		Write<DIRECTLY>(Level::Error, LOG_PLACE, CatchAnyException());
	}

	constexpr std::string_view stopping{ "Logger is stopping" };
	if constexpr (MSAPI_LOGGER_DIAGNOSTIC) {
		// The diagnostic record carries the stop marker, so the announcement is an ordinary write.
		m_buffers.Write(ReadAction::Undefined, Level::Debug, LOG_PLACE, stopping);
	}

	m_buffers.SetRunning(false);
	if constexpr (MSAPI_LOGGER_DIAGNOSTIC) {
		// Check the format string before Buffers::Write forwards it through its argument pack.
		constexpr std::format_string<uint64_t, uint64_t, uint64_t, uint64_t> pattern{
			"Diagnostic statistics:\n{{"
			"\n\tBuffers write beginning waiting counter     : {}"
			"\n\tBuffers write beginning waiting nanoseconds : {}"
			"\n\tBuffers read beginning waiting counter      : {}"
			"\n\tBuffers read beginning waiting nanoseconds  : {}"
			"\n}}"
		};
		const auto& writeWaits{ m_buffers.GetWriteWaitStatistics() };
		m_buffers.Write(ReadAction::Stop, Level::Info, LOG_PLACE, pattern, writeWaits.GetCounter(),
			writeWaits.GetNanoseconds(), m_readWaitStatistics.GetCounter(), m_readWaitStatistics.GetNanoseconds());
	}
	else {
		m_buffers.Write(ReadAction::Stop, Level::Debug, LOG_PLACE, stopping);
	}

	// A failed std::thread::join() would leave a joinable thread whose destructor terminates the process.
	if (const auto error{ pthread_join(m_thread, nullptr) }; error != 0) [[unlikely]] {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		// The reader's final release store protects its last access to the logger even if joining fails.
		while (m_isRunning.load(std::memory_order_acquire)) {
			std::this_thread::yield();
		}

		Write<DIRECTLY>(Level::Error, LOG_PLACE, "pthread_join failed. Error №{}: {}", error, std::strerror(error));
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
template <typename NameType>
	requires std::is_same_v<std::decay_t<NameType>, std::string> || std::is_convertible_v<NameType, std::string>
FORCE_INLINE [[nodiscard]] bool Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::Start(
	NameType&& name, const std::string_view parentDirectory) noexcept
{
	const Lock::Atomic::Guard _{ m_lifecycleLock };

	if (m_isRunning.load(std::memory_order_acquire)) [[unlikely]] {
		Write<TO_BUFFER>(Level::Debug, LOG_PLACE, "Logger is already started");
		return false;
	}

	const auto level{ m_level.load(std::memory_order_acquire) };
	if (level < Level::Error || level > Level::Protocol) [[unlikely]] {
		Write<DIRECTLY>(
			Level::Warning, LOG_PLACE, "Logger cannot start due to unexpected level: {}", EnumToString(level));
		return false;
	}

	if (parentDirectory.empty()) [[unlikely]] {
		Write<DIRECTLY>(Level::Warning, LOG_PLACE, "Logger cannot start due to empty parent directory");
		return false;
	}

	if (!m_buffers.Allocate()) [[unlikely]] {
		Write<DIRECTLY>(Level::Warning, LOG_PLACE, "Logger cannot start due to buffers are not allocated");
		return false;
	}

	const auto toFile{ m_toFile.load(std::memory_order_acquire) };
	std::string path;
	try {
		m_name = std::forward<NameType>(name);
		if (m_name.empty()) [[unlikely]] {
			m_name = "Unnamed";
		}

		m_parentDirectory = std::string{ parentDirectory };
		if (m_parentDirectory.back() != '/') {
			m_parentDirectory += '/';
		}

		if (toFile) {
			path = OpenFile<NEW>();
		}

		const auto reader{ [](void* data) noexcept -> void* {
			static_cast<Logger*>(data)->ReadLoop();
			return nullptr;
		} };

		if (const auto error{ pthread_create(&m_thread, nullptr, reader, this) }; error != 0) [[unlikely]] {
			(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
			Write<DIRECTLY>(
				Level::Error, LOG_PLACE, "pthread_create failed. Error №{}: {}", error, std::strerror(error));
			const Lock::Atomic::Guard _{ m_directWriteLock };
			CloseFile();
			return false;
		}
	}
	catch (...) {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		Write<DIRECTLY>(Level::Error, LOG_PLACE, CatchAnyException());
		const Lock::Atomic::Guard _{ m_directWriteLock };
		CloseFile();
		return false;
	}

	// Protect race between running the pthread and logger destruction.
	m_isRunning.wait(false, std::memory_order_acquire);

	if (!path.empty() && m_doSeparateDays.load(std::memory_order_acquire) && !m_timerToSeparate.IsRunning()) {
		if (!m_timerToSeparate.Start(Timer::GetSecondsToTomorrow(), static_cast<time_t>(SECONDS_IN_DAY),
				/*instantCall=*/false)) [[unlikely]] {
			Write<TO_BUFFER>(Level::Warning, LOG_PLACE, "Failed to start the daily log rotation timer");
		}
	}

	Write<TO_BUFFER>(Level::Debug, LOG_PLACE,
		"Logging loop is started. Logger parameters:\n{{"
		"\n\tName             : {}"
		"\n\tParent directory : {}"
		"\n\tFile path        : {}"
		"\n\tLevel            : {}"
		"\n\tTo file          : {}"
		"\n\tDo separate days : {}"
		"\n\tTo console       : {}"
		"\n\tBuffers count    : {}"
		"\n\tBuffer size      : {}"
		"\n\tBuffer align     : {}"
		"\n\tFile buffer size : {}"
		"\n\tDiagnostic       : {}"
		"\n}}",
		m_name, m_parentDirectory, path, EnumToString(m_level.load(std::memory_order_acquire)), toFile,
		m_doSeparateDays.load(std::memory_order_acquire), m_toConsole.load(std::memory_order_acquire), BuffersCount,
		BufferSize, BufferAlign, FileBufferSize, bool{ MSAPI_LOGGER_DIAGNOSTIC });
	return true;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool
Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::IsRunning() const noexcept
{
	return m_isRunning.load(std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool
Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::GetDoSeparateDays() const noexcept
{
	return m_doSeparateDays.load(std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::SetDoSeparateDays(
	const bool value) noexcept
{
	const Lock::Atomic::TryGuard lifecycleLock{ m_lifecycleLock };
	if (!lifecycleLock.OwnsLock()) [[unlikely]] {
		return false;
	}

	const auto current{ m_doSeparateDays.load(std::memory_order_acquire) };
	if (current == value) {
		return true;
	}

	if (m_isRunning.load(std::memory_order_acquire)) {
		return false;
	}

	m_doSeparateDays.store(value, std::memory_order_release);
	return true;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] Level
Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::GetLevel() const noexcept
{
	return m_level.load(std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::SetLevel(
	const Level value) noexcept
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

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool
Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::GetToFile() const noexcept
{
	return m_toFile.load(std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::SetToFile(
	const bool value) noexcept
{
	const Lock::Atomic::TryGuard lifecycleLock{ m_lifecycleLock };
	if (!lifecycleLock.OwnsLock()) [[unlikely]] {
		return false;
	}

	const auto current{ m_toFile.load(std::memory_order_acquire) };
	if (current == value) {
		return true;
	}

	if (m_isRunning.load(std::memory_order_acquire)) {
		return false;
	}

	m_toFile.store(value, std::memory_order_release);
	return true;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool
Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::GetToConsole() const noexcept
{
	return m_toConsole.load(std::memory_order_acquire);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE [[nodiscard]] bool Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::SetToConsole(
	const bool value) noexcept
{
	const Lock::Atomic::TryGuard lifecycleLock{ m_lifecycleLock };
	if (!lifecycleLock.OwnsLock()) [[unlikely]] {
		return false;
	}

	const auto current{ m_toConsole.load(std::memory_order_acquire) };
	if (current == value) {
		return true;
	}

	if (m_isRunning.load(std::memory_order_acquire)) {
		return false;
	}

	m_toConsole.store(value, std::memory_order_release);
	return true;
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::WriteToConsole(
	const std::string_view message) noexcept
{
	const Lock::Atomic::Guard _{ m_directWriteLock };
	try {
		std::cout << message << std::endl;
		CheckConsole(m_exceptionsCounter);
	}
	catch (...) {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
template <bool Destination, typename... Ts>
	requires(sizeof...(Ts) > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::Write(
	const Level level, const std::string_view place, const std::format_string<Ts...>& pattern, Ts&&... args) noexcept
{
	if constexpr (Destination == TO_BUFFER) {
		m_buffers.Write(ReadAction::Undefined, level, place, pattern, std::forward<Ts>(args)...);
		return;
	}

	const Lock::Atomic::Guard _{ m_directWriteLock };

	const bool toFile{ m_fd.has_value() };
	try {
		constexpr std::string_view prefixPattern{ "# {} {} {:>7} {} " };
		const Timer timestamp{};
		if (toFile) {
			auto& file{ m_fd.value() };
			std::format_to(std::ostream_iterator<char>(file), prefixPattern, timestamp, EnumToLogString(level),
				/*6 is max PID digits on x64 + 1*/ T_PTHREAD_ID, place);
			std::format_to(std::ostream_iterator<char>(file), pattern, std::forward<Ts>(args)...);
			file << ".\n";
			if (file.fail()) [[unlikely]] {
				HandleFileFailure("write");
			}
		}

		if (!toFile || m_toConsole.load(std::memory_order_acquire)) {
			std::format_to(std::ostream_iterator<char>(std::cout), prefixPattern, timestamp, EnumToLogString(level),
				/*6 is max PID digits on x64 + 1*/ T_PTHREAD_ID, place);
			std::format_to(std::ostream_iterator<char>(std::cout), pattern, std::forward<Ts>(args)...);
			std::cout << ".\n";
			CheckConsole(m_exceptionsCounter);
		}
	}
	catch (...) {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		const auto description{ CatchAnyException() };

		try {
			if (toFile) {
				auto& file{ m_fd.value() };
				file << description << ".\n";
				if (file.fail()) {
					HandleFileFailure("write");
				}
			}
			if (m_toConsole.load(std::memory_order_acquire) || !toFile) {
				std::cout << description << ".\n";
				CheckConsole(m_suppressedExceptionsCounter);
			}
		}
		catch (...) {
			(void)m_suppressedExceptionsCounter.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
template <bool Destination>
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::Write(
	const Level level, const std::string_view place, const std::string_view message) noexcept
{
	if constexpr (Destination == TO_BUFFER) {
		m_buffers.Write(ReadAction::Undefined, level, place, message);
		return;
	}

	const Lock::Atomic::Guard _{ m_directWriteLock };

	const bool toFile{ m_fd.has_value() };
	try {
		constexpr std::string_view prefixPattern{ "# {} {} {:>7} {} " };
		const Timer timestamp{};
		if (toFile) {
			auto& file{ m_fd.value() };
			std::format_to(std::ostream_iterator<char>(file), prefixPattern, timestamp, EnumToLogString(level),
				/*6 is max PID digits on x64 + 1*/ T_PTHREAD_ID, place);
			file << message << ".\n";
			if (file.fail()) [[unlikely]] {
				HandleFileFailure("write");
			}
		}

		if (!toFile || m_toConsole.load(std::memory_order_acquire)) {
			std::format_to(std::ostream_iterator<char>(std::cout), prefixPattern, timestamp, EnumToLogString(level),
				/*6 is max PID digits on x64 + 1*/ T_PTHREAD_ID, place);
			std::cout << message << ".\n";
			CheckConsole(m_exceptionsCounter);
		}
	}
	catch (...) {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		const auto description{ CatchAnyException() };

		try {
			if (toFile) {
				auto& file{ m_fd.value() };
				file << description << ".\n";
				if (file.fail()) {
					HandleFileFailure("write");
				}
			}
			if (m_toConsole.load(std::memory_order_acquire) || !toFile) {
				std::cout << description << ".\n";
				CheckConsole(m_suppressedExceptionsCounter);
			}
		}
		catch (...) {
			(void)m_suppressedExceptionsCounter.fetch_add(1, std::memory_order_relaxed);
			return;
		}
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::ReadLoop() noexcept
{
	T_READER_LOGGER = this;
	m_buffers.SetRunning(true);
	m_isRunning.store(true, std::memory_order_release);
	m_isRunning.notify_one();

	while (true) {
		ReadAction action{};
		{
			auto& current{ m_accessor.template GetCurrent<UNSYNCED>() };
			const typename std::decay_t<decltype(current)>::ReadGuard reader{ current, m_readWaitStatistics };
			// ReadGuard owns the slot. Only the output streams need synchronization with DIRECTLY.
			Print(std::string_view{ current.GetBuffer(), current.GetSize() });
			action = current.GetAction();
		}

		if (action != ReadAction::Undefined) [[unlikely]] {
			if (action == ReadAction::Stop) {
				break;
			}

			(void)OpenFile<ROTATE>();
		}
	}

	Write<DIRECTLY>(Level::Debug, LOG_PLACE,
		"Logger is stopped, statistics:\n{{"
		"\n\tWrites counter                : {}"
		"\n\tReads counter                 : {}"
		"\n\tSkipped writes counter        : {}"
		"\n\tExceptions counter            : {}"
		"\n\tSuppressed exceptions counter : {}"
		"\n\tBuffers exceptions counter    : {}"
		"\n}}",
		m_buffers.GetWritesCounter(), m_accessor.GetCounter(), m_buffers.GetSkippedWritesCounter(),
		m_exceptionsCounter.load(std::memory_order_acquire),
		m_suppressedExceptionsCounter.load(std::memory_order_acquire), m_buffers.GetExceptionsCounter());

	{
		const Lock::Atomic::Guard _{ m_directWriteLock };
		// DIRECTLY also prints the final statistics to std::cout when the file is unavailable.
		const bool flushConsole{ m_toConsole.load(std::memory_order_acquire) || !m_fd.has_value() };
		CloseFile();
		if (flushConsole && std::cout.good()) {
			try {
				std::cout.flush();
				CheckConsole(m_exceptionsCounter);
			}
			catch (...) {
				(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
			}
		}
	}

	T_READER_LOGGER = nullptr;
	// This must be the reader's last access to the logger. Stop() also checks it if pthread_join fails.
	m_isRunning.store(false, std::memory_order_release);
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::CheckConsole(
	std::atomic<uint64_t>& counter) noexcept
{
	if (std::cout.fail()) [[unlikely]] {
		(void)counter.fetch_add(1, std::memory_order_relaxed);
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::HandleFileFailure(
	const char* operation) noexcept
{
	// Destroying the stream closes the file without reporting the same failed output again on close.
	m_fd.reset();

	(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
	if (!m_toConsole.load(std::memory_order_acquire)) {
		return;
	}

	try {
		std::cout << EXCEPTION_BEGINNING << "File " << operation << " failed for \"" << m_name << "\".\n";
		CheckConsole(m_suppressedExceptionsCounter);
	}
	catch (...) {
		(void)m_suppressedExceptionsCounter.fetch_add(1, std::memory_order_relaxed);
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::CloseFile() noexcept
{
	if (!m_fd.has_value()) {
		return;
	}

	auto& file{ m_fd.value() };

	try {
		file.close();
		if (file.fail()) [[unlikely]] {
			HandleFileFailure("close");
			return;
		}
		m_fd.reset();
	}
	catch (...) {
		HandleFileFailure("close");
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
template <bool Mode>
FORCE_INLINE [[nodiscard]] std::string
Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::OpenFile() noexcept
{
	try {
		std::string path{ m_parentDirectory };
		if constexpr (Mode == NEW) {
			if (!IO::HasPath(std::string_view{ path })
				&& !IO::CreateDir</*Mode=*/0755, /*Buffer=*/512>(std::string_view{ path })) {

				(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
				Write<DIRECTLY>(Level::Warning, LOG_PLACE, "Logger cannot write logs to the directory: {}", path);
				return {};
			}
		}

		auto directoryPathSize{ path.size() };
		std::format_to(std::back_inserter(path), "{}_{}.log", m_name, Timer{});
		while ((directoryPathSize = path.find(' ', directoryPathSize)) != std::string::npos) {
			path[directoryPathSize] = '_';
		}

		int32_t error{};
		{
			const Lock::Atomic::Guard _{ m_directWriteLock };
			// Flush the old stream before lending its buffer to the next file.
			if constexpr (Mode == ROTATE) {
				if (m_fd.has_value()) {
					try {
						if (m_fd->flush().fail()) [[unlikely]] {
							HandleFileFailure("flush");
						}
					}
					catch (...) {
						HandleFileFailure("flush");
					}
				}
			}

			std::ofstream file;
			file.rdbuf()->pubsetbuf(m_fileBuffer.data(), static_cast<std::streamsize>(FileBufferSize));
			file.open(path, std::ios::app);
			if (file.is_open()) {
				if constexpr (Mode == ROTATE) {
					CloseFile();
				}

				m_fd.emplace(std::move(file));
				return path;
			}

			error = errno;
		}

		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		Write<DIRECTLY>(Level::Error, LOG_PLACE, "Cannot open log file: \"{}\", errno: {}, error: \"{}\"", path, error,
			std::strerror(error));
	}
	catch (...) {
		(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
		Write<DIRECTLY>(
			Level::Error, LOG_PLACE, "Logger cannot write logs to the directory. Exception: {}", CatchAnyException());
	}

	return {};
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::Print(
	const std::string_view message) noexcept
{
	const Lock::Atomic::Guard _{ m_directWriteLock };
	const bool toFile{ m_fd.has_value() };
	if (toFile) {
		try {
			auto& file{ m_fd.value() };
			file << message << ".\n";
			if (file.fail()) [[unlikely]] {
				HandleFileFailure("write");
			}
		}
		catch (...) {
			HandleFileFailure("write");
		}
	}

	const auto toConsole{ m_toConsole.load(std::memory_order_acquire) };
	if (toConsole) {
		try {
			std::cout << message << ".\n";
			CheckConsole(m_exceptionsCounter);
		}
		catch (...) {
			(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
			const auto exceptionDescription{ CatchAnyException() };

			try {
				if (toFile) {
					auto& file{ m_fd.value() };
					file << EXCEPTION_BEGINNING << exceptionDescription << ".\n";
					if (file.fail()) {
						HandleFileFailure("write");
					}
				}
				std::cout << EXCEPTION_BEGINNING << exceptionDescription << ".\n";
				CheckConsole(m_suppressedExceptionsCounter);
			}
			catch (...) {
				(void)m_suppressedExceptionsCounter.fetch_add(1, std::memory_order_relaxed);
			}
		}
	}
}

template <uint64_t BuffersCount, uint64_t BufferSize, uint64_t BufferAlign, uint64_t FileBufferSize>
	requires(FileBufferSize > 0)
FORCE_INLINE void Logger<BuffersCount, BufferSize, BufferAlign, FileBufferSize>::HandleEvent(
	const Timer::Event& event) noexcept
try {
	if (event.GetId() == m_timerToSeparate.GetId()) [[likely]] {
		if (!IsRunning()) [[unlikely]] {
			const Lock::Atomic::Guard _{ m_lifecycleLock };
			Write<DIRECTLY>(
				Level::Warning, LOG_PLACE, "Separate days timer event is triggered but the logger is not running");
			return;
		}

		m_buffers.Write(ReadAction::Rotate, Level::Debug, LOG_PLACE, std::string_view{ "Rotating log file" });
		return;
	}

	if (!IsRunning()) {
		Write<DIRECTLY>(Level::Warning, LOG_PLACE, "Unknown timer event with id {}", event.GetId());
		return;
	}

	Write<TO_BUFFER>(Level::Warning, LOG_PLACE, "Unknown timer event with id {}", event.GetId());
}
catch (...) {
	(void)m_exceptionsCounter.fetch_add(1, std::memory_order_relaxed);
	Write<DIRECTLY>(Level::Error, LOG_PLACE, CatchAnyException());
}

/*---------------------------------------------------------------------------------
Free
---------------------------------------------------------------------------------*/

FORCE_INLINE [[nodiscard]] std::string_view CatchAnyException() noexcept
{
	const std::exception_ptr exPtr{ std::current_exception() };
	if (!exPtr) [[unlikely]] {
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
		LOG_ERROR("Unknown log level enum: {}", U(value));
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
		LOG_ERROR("Unknown logging level: {}", U(value));
		return "UNKNOWN ";
	}
}

FORCE_INLINE [[nodiscard]] constexpr std::string_view EnumToString(const ReadAction value) noexcept
{
	static_assert(U(ReadAction::Max) == 3, "Absence of read action enum transcription");

	switch (value) {
	case ReadAction::Undefined:
		return "Undefined";
	case ReadAction::Rotate:
		return "Rotate";
	case ReadAction::Stop:
		return "Stop";
	case ReadAction::Max:
		return "Max";
	default:
		if !consteval {
			LOG_ERROR("Unknown log read action: {}", U(value));
		}
		return "Unknown";
	}
}

FORCE_INLINE [[nodiscard]] bool IsLevelEnabled(const Level level) noexcept
{
	return level >= Level::Error && level <= logger.GetLevel();
}

template <typename... Ts>
	requires(sizeof...(Ts) > 0)
FORCE_INLINE void WriteLog(
	const Level level, const std::string_view place, const std::format_string<Ts...>& pattern, Ts&&... args) noexcept
{
	logger.Write<TO_BUFFER>(level, place, pattern, std::forward<Ts>(args)...);
}

FORCE_INLINE void WriteLog(const Level level, const std::string_view place, const std::string_view message) noexcept
{
	logger.Write<TO_BUFFER>(level, place, message);
}

} // namespace Log

} // namespace MSAPI

template <typename T> FORCE_INLINE [[nodiscard]] std::string _S(const T x)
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