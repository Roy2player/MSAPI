/**************************
 * @file        connection.inl
 * @date        2025-05-31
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

#ifndef MSAPI_CONNECTION_INL
#define MSAPI_CONNECTION_INL

#include "../help/basicSString.inl"
#include "../help/lock.inl"
#include <fcntl.h>

namespace MSAPI {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Asynchronous connection wrapper, contains related data and allows to change functional behavior.
 *
 * Default recv/send implementations do not close the underlying socket on failure; the owner/caller is expected to
 * handle error recovery and connection lifecycle.
 *
 * Connection stores statistics related to I/O operations. Recv bytes counter does not contains lookup operations.
 *
 * @note The dual abstraction design is chosen as a trade off to multiply steps establishing process:
 * - Connection accept or connect, creating Connection with unique id.
 * - Constraints checking and rejecting on any violation.
 * - Storing all information about established connection in one place.
 *
 * That allows to have whole process as clean as possible.
 *
 * @concurrency Yes.
 */
class Connection {
public:
	using RecvFuncT = std::function<int64_t(int32_t, void*, uint64_t, int32_t)>;
	using SendFuncT = std::function<int64_t(int32_t, const void*, uint64_t, int32_t)>;

	/**************************
	 * @brief Identifies a closure reason.
	 */
	enum class CloseReason : uint8_t {
		Undefined,
		Normal,
		ReceiveEnded,
		ReceiveError,
		SendError,
		ServerStopped,
		Rejected,
		Max
	};

public:
	enum class Type : int8_t { Undefined, Outcome, Manager, Income, Max };

public:
	/**************************
	 * @brief Statistics data wrapper.
	 *
	 * @concurrency No.
	 */
	class Statistics {
	private:
		const Timer m_startTimestamp;
		const Timer m_endTimestamp;
		const uint64_t m_id;
		const uint64_t m_recvCount;
		const uint64_t m_recvBytes;
		const uint64_t m_failedRecvCount;
		const uint64_t m_sendCount;
		const uint64_t m_sentBytes;
		const uint64_t m_failedSendCount;
		const SString<16> m_ipStr;
		const uint16_t m_port;
		const CloseReason m_closeReason;

	public:
		/**************************
		 * @brief Constructs a Statistics object with the provided parameters.
		 *
		 * @param startTimestamp Establishing timestamp.
		 * @param endTimestamp Disabling timestamp.
		 * @param id Connection id.
		 * @param recvCount Number of recv operations.
		 * @param recvBytes Number of recv bytes.
		 * @param failedRecvCount Number of failed recv operations.
		 * @param sendCount Number of send operations.
		 * @param sentBytes Number of sent bytes.
		 * @param failedSendCount Number of failed send operations.
		 * @param ipStr IP address as string.
		 * @param port Port number.
		 * @param closeReason Reason for connection closure.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE explicit Statistics(Timer startTimestamp, Timer endTimestamp, uint64_t id, uint64_t recvCount,
			uint64_t recvBytes, uint64_t failedRecvCount, uint64_t sendCount, uint64_t sentBytes,
			uint64_t failedSendCount, SString<16> ipStr, uint16_t port, CloseReason closeReason) noexcept;

		Statistics(const Statistics&) = delete;
		FORCE_INLINE Statistics(Statistics&&) noexcept = default;
		Statistics& operator=(const Statistics&) = delete;
		Statistics& operator=(Statistics&&) = delete;

		/**************************
		 * @return Establishing timestamp.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] Timer GetStartTimestamp() const noexcept;

		/**************************
		 * @return Disabling timestamp.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] Timer GetEndTimestamp() const noexcept;

		/**************************
		 * @return Connection id.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetId() const noexcept;

		/**************************
		 * @return Number of receive attempts, including retries and peeks.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetRecvCount() const noexcept;

		/**************************
		 * @return Number of bytes received, excluding peeks.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetRecvBytes() const noexcept;

		/**************************
		 * @return Number of failed receive attempts, including retryable errors.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetFailedRecvCount() const noexcept;

		/**************************
		 * @return Number of send attempts, including retries and short writes.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetSendCount() const noexcept;

		/**************************
		 * @return Number of bytes sent, including partial progress before an error.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetSentBytes() const noexcept;

		/**************************
		 * @return Number of send attempts that returned an error or reported more bytes than requested.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetFailedSendCount() const noexcept;

		/**************************
		 * @note The returned view remains valid for the lifetime of this Statistics object.
		 *
		 * @return Connection IP address in text form.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] std::string_view GetIpStr() const noexcept;

		/**************************
		 * @return Connection port number.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint16_t GetPort() const noexcept;

		/**************************
		 * @return Recorded reason for closing the connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] CloseReason GetCloseReason() const noexcept;
	};

	/**************************
	 * @brief Connection data structure contains all the related information about established connection.
	 *
	 * @concurrency Yes.
	 */
	class Data {
	private:
		const std::unique_ptr<Connection> m_connection;
		std::function<void(const std::shared_ptr<Data>&)> m_pthreadRecvLoop;
		const SString<16> m_ipStr;
		uint64_t m_pthreadId{};
		const uint32_t m_ip;
		const uint16_t m_port;
		const Type m_type;
		const bool m_doReconnection;

	public:
		/**************************
		 * @brief Construct a new Data object, empty constructor.
		 *
		 * @param connection Connection object.
		 * @param ipStr String IP address of connection.
		 * @param ip IP address of connection.
		 * @param port Port of connection.
		 * @param type Type of connection.
		 * @param doReconnection If reconnection is required for this connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE explicit Data(std::unique_ptr<Connection>&& connection, SString<16>&& ipStr, uint32_t ip,
			uint16_t port, Type type, bool doReconnection) noexcept;

		Data(const Data&) = delete;
		Data(Data&&) = delete;
		Data& operator=(const Data&) = delete;
		Data& operator=(Data&&) = delete;

		/**************************
		 * @locking Synchronization is not required.
		 *
		 * @return Connection.
		 *
		 * @todo Add tests coverage.
		 */
		FORCE_INLINE [[nodiscard]] Connection& GetConnection() const noexcept;

		/**************************
		 * @locking Synchronization is not required.
		 *
		 * @return Connection id.
		 *
		 * @todo Add tests coverage.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetConnectionId() const noexcept;

		/**************************
		 * @locking Synchronization is not required.
		 *
		 * @return String IP address of connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] std::string_view GetIpStr() const noexcept;

		/**************************
		 * @locking Synchronization is not required. It is assumed that the pthread ID is set only once right after
		 * pthread is created and does not change during the lifetime of the connection data.
		 *
		 * @return Pthread id.
		 *
		 * @todo Add tests coverage.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetPthreadId() const noexcept;

		/**************************
		 * @locking Synchronization is not required; the field is immutable after construction.
		 *
		 * @return IP address of connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint32_t GetIp() const noexcept;

		/**************************
		 * @locking Synchronization is not required; the field is immutable after construction.
		 *
		 * @return Port of connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint16_t GetPort() const noexcept;

		/**************************
		 * @locking Synchronization is not required; the field is immutable after construction.
		 *
		 * @return Type of connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] Type GetType() const noexcept;

		/**************************
		 * @locking Synchronization is not required; the field is immutable after construction.
		 *
		 * @return If reconnection is required for this connection.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool GetDoReconnection() const noexcept;

		/**************************
		 * @see Connection::GetStatisticsWithAddress for recommended usage and blocking behavior.
		 *
		 * @locking Locks in connection GetStatisticsWithAddress call.
		 *
		 * @return Statistics object with IP and port.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] Statistics GetStatisticsWithAddress() const noexcept;

	private:
		/**************************
		 * @brief Set the pthread receive loop function, which is called by Trampoline with the connection data owned by
		 * the pthread.
		 *
		 * @param func Pthread receive loop function.
		 *
		 * @locking Synchronization is not required. It is assumed that the function is set only once right after
		 * structure is created and does not change during the lifetime of the connection data.
		 *
		 * @return True on success and false if already set.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool SetPthreadRecvLoop(
			std::function<void(const std::shared_ptr<Data>&)>&& func) noexcept;

		/**************************
		 * @brief Set the pthread ID for this connection data. Does not allow changing the ID once it has been set.
		 *
		 * @param id New pthread ID.
		 *
		 * @locking Synchronization is not required. It is assumed that the pthread ID is set only once right after
		 * pthread is created and does not change during the lifetime of the connection data.
		 *
		 * @todo Add tests coverage.
		 */
		FORCE_INLINE void SetPthreadId(uint64_t id) noexcept;

		/**************************
		 * @brief Callable trampoline function for pthread creation. It is required because pthread_create expects a
		 * function pointer with a specific signature, and we want to use a member function of Data as the
		 * thread entry point. Takes ownership of the passed connection data reference, calls the pthread receive loop
		 * function with it and releases the reference when the loop is finished, so the connection data lives at
		 * least as long as the pthread uses it.
		 *
		 * @param data Pointer to heap allocated std::shared_ptr<Data>, ownership of the pointer is transferred.
		 *
		 * @pre data != nullptr, the pointed connection data has pthread receive loop function set.
		 *
		 * @locking Synchronization is not required.
		 *
		 * @return Always nullptr.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] static void* Trampoline(void* data) noexcept;

		// Access to pthread related data: id, loop
		friend class Server;
	};

private:
	// Counter to generate unique connection ids
	static inline std::atomic<uint64_t> COUNTER{};

private:
	const Timer m_startTimestamp{};
	Timer m_endTimestamp{ 0, 0 };
	const uint64_t m_id;
	// sizeof 32
	RecvFuncT m_recvFunc{ [](const int32_t fd, void* const buffer, const uint64_t size, const int32_t flags) noexcept {
		return static_cast<int64_t>(recv(fd, buffer, size, flags));
	} };
	// sizeof 32
	SendFuncT m_sendFunc{ [](const int32_t fd, const void* const buffer, const uint64_t size,
							  const int32_t flags) noexcept {
		return static_cast<int64_t>(send(fd, buffer, size, flags));
	} };
	uint64_t m_recvCount{};
	uint64_t m_recvBytes{};
	uint64_t m_failedRecvCount{};
	uint64_t m_sendCount{};
	uint64_t m_sentBytes{};
	uint64_t m_failedSendCount{};
	const int32_t m_connection;
	CloseReason m_closeReason{};
	mutable Lock::Atomic m_recvLock;
	mutable Lock::Atomic m_sendLock;
	std::atomic<bool> m_isUsable{ true };
	std::atomic<bool> m_isClosed{};

public:
	/**************************
	 * @brief Construct new connection object with new unique id.
	 *
	 * @param connection Socket connection.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE explicit Connection(int32_t connection) noexcept;

	/**************************
	 * @brief Construct new connection object with specific id.
	 *
	 * @param id Connection id.
	 * @param connection Socket connection.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE Connection(uint64_t id, int32_t connection) noexcept;

	/**************************
	 * @brief Destroy the connection object, close connection if it is not closed yet.
	 *
	 * @locking Perform locking in Close call.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE ~Connection() noexcept;

	Connection(const Connection& other) = delete;
	Connection(Connection&& other) = delete;
	Connection& operator=(const Connection& other) = delete;
	Connection& operator=(Connection&& other) = delete;

	/**************************
	 * @brief Performs one effective recv from the connection. Works only on an active connection.
	 *
	 * @param buffer Pointer to buffer. It must have enough space.
	 * @param size Number of bytes to be read. It must be greater than 0.
	 * @param flags Flags for recv.
	 *
	 * @locking Locks m_recvLock inside.
	 *
	 * @return Number of read bytes; returns 0 on peer shutdown or on any unrecoverable recv error and connection is no
	 * longer usable.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t Recv(void* buffer, uint64_t size, int32_t flags);

	/**************************
	 * @brief Sends all requested bytes with no concurrent sends, retrying short writes and EINTR. Works only on an
	 * active connection. Rejects an empty request before attempting to send. A transport failure can leave the
	 * connection unusable after partial progress.
	 *
	 * @attention In case of connection closing initiated by other side the send can be called on just closed, but not
	 * marked as is closed connection. That is an incredibly rare, but still possible case. There is no connection
	 * access pattern to prevent that behaviour on application side.
	 *
	 * @param buffer Pointer to buffer. It must have enough data.
	 * @param size Number of bytes to send.
	 * @param flags Flags for send.
	 *
	 * @locking Holds m_sendLock across all send attempts.
	 *
	 * @return True if a nonempty request is sent in full. False for an empty request, an inactive connection, peer
	 * shutdown, an unrecoverable send error, or an invalid send count.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Send(const void* buffer, uint64_t size, int32_t flags);

	/**************************
	 * @brief Overrides the default recv function. Works only on an active connection.
	 *
	 * @tparam T Recv function.
	 *
	 * @param f New recv function.
	 *
	 * @locking Lock m_recvLock inside.
	 *
	 * @test Yes.
	 */
	template <typename T>
		requires std::is_convertible_v<T, RecvFuncT>
	FORCE_INLINE void SetRecv(T&& f) noexcept;

	/**************************
	 * @brief Overrides the default send function. Works only on an active connection.
	 *
	 * @tparam T Send function.
	 *
	 * @param f New send function.
	 *
	 * @locking Lock m_sendLock inside.
	 *
	 * @todo Add tests coverage.
	 */
	template <typename T>
		requires std::is_convertible_v<T, SendFuncT>
	FORCE_INLINE void SetSend(T&& f) noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return Id of connection.
	 *
	 * @todo Add tests coverage.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetId() const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return True if the connection is usable and closure has not started, false otherwise.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool IsActive() const noexcept;

	/**************************
	 * @brief Shutdown and close connection. Only the first call closes the connection, next calls do nothing.
	 *
	 * @param reason Closure reason.
	 *
	 * @locking Lock m_recvLock and m_sendLock inside.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Close(CloseReason reason) noexcept;

	/**************************
	 * @note Callers should request statistics after the connection closes.
	 * The call may block during @c Send or @c Recv.
	 *
	 * @locking Acquires m_recvLock and then m_sendLock in exclusive mode.
	 *
	 * @return Statistics object without IP and port.
	 *
	 * @test Yes.
	 *
	 * @todo Measure the performance impact of atomic statistics counters on Send and Recv throughput before enabling
	 * non-blocking statistics retrieval for active connections.
	 */
	FORCE_INLINE [[nodiscard]] Statistics GetOnlyStatistics() const noexcept;

	/**************************
	 * @note Callers should request statistics after the connection closes.
	 * The call may block during @c Send or @c Recv.
	 *
	 * @param data Connection data that supplies the IP address and port.
	 *
	 * @locking Acquires m_recvLock and then m_sendLock in exclusive mode.
	 *
	 * @return Statistics object with IP and port.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] Statistics GetStatisticsWithAddress(const Data& data) const noexcept;

	/**************************
	 * @locking Is not required.
	 *
	 * @return String interpretation of connection type enum.
	 *
	 * @todo Add tests coverage.
	 */
	FORCE_INLINE [[nodiscard]] static constexpr std::string_view EnumToString(Type type) noexcept;

	/**************************
	 * @param reason Close reason to convert.
	 *
	 * @locking Is not required.
	 *
	 * @return The enumerator name, or "Unknown" for an unrecognized value.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] static constexpr std::string_view EnumToString(CloseReason reason) noexcept;
};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
Connection::Statistics
---------------------------------------------------------------------------------*/

FORCE_INLINE Connection::Statistics::Statistics(const Timer startTimestamp, const Timer endTimestamp, const uint64_t id,
	const uint64_t recvCount, const uint64_t recvBytes, const uint64_t failedRecvCount, const uint64_t sendCount,
	const uint64_t sentBytes, const uint64_t failedSendCount, const SString<16> ipStr, const uint16_t port,
	const CloseReason closeReason) noexcept
	: m_startTimestamp{ startTimestamp }
	, m_endTimestamp{ endTimestamp }
	, m_id{ id }
	, m_recvCount{ recvCount }
	, m_recvBytes{ recvBytes }
	, m_failedRecvCount{ failedRecvCount }
	, m_sendCount{ sendCount }
	, m_sentBytes{ sentBytes }
	, m_failedSendCount{ failedSendCount }
	, m_ipStr{ ipStr }
	, m_port{ port }
	, m_closeReason{ closeReason }
{
}

FORCE_INLINE [[nodiscard]] Timer Connection::Statistics::GetStartTimestamp() const noexcept { return m_startTimestamp; }

FORCE_INLINE [[nodiscard]] Timer Connection::Statistics::GetEndTimestamp() const noexcept { return m_endTimestamp; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetId() const noexcept { return m_id; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetRecvCount() const noexcept { return m_recvCount; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetRecvBytes() const noexcept { return m_recvBytes; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetFailedRecvCount() const noexcept
{
	return m_failedRecvCount;
}

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetSendCount() const noexcept { return m_sendCount; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetSentBytes() const noexcept { return m_sentBytes; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Statistics::GetFailedSendCount() const noexcept
{
	return m_failedSendCount;
}

FORCE_INLINE [[nodiscard]] std::string_view Connection::Statistics::GetIpStr() const noexcept { return m_ipStr.Get(); }

FORCE_INLINE [[nodiscard]] uint16_t Connection::Statistics::GetPort() const noexcept { return m_port; }

FORCE_INLINE [[nodiscard]] Connection::CloseReason Connection::Statistics::GetCloseReason() const noexcept
{
	return m_closeReason;
}

/*---------------------------------------------------------------------------------
Connection::Data
---------------------------------------------------------------------------------*/

FORCE_INLINE Connection::Data::Data(std::unique_ptr<Connection>&& connection, SString<16>&& ipStr, const uint32_t ip,
	const uint16_t port, const Connection::Type type, const bool doReconnection) noexcept
	: m_connection{ std::move(connection) }
	, m_ipStr{ std::move(ipStr) }
	, m_ip{ ip }
	, m_port{ port }
	, m_type{ type }
	, m_doReconnection{ doReconnection }
{
}

FORCE_INLINE void Connection::Data::SetPthreadId(const uint64_t id) noexcept
{
	if (m_pthreadId != 0) [[unlikely]] {
		LOG_WARNING_NEW("Pthread id: {} cannot be changed for connection id: {}", m_pthreadId, m_connection->GetId());
		return;
	}

	m_pthreadId = id;
}

FORCE_INLINE [[nodiscard]] bool Connection::Data::SetPthreadRecvLoop(
	std::function<void(const std::shared_ptr<Data>&)>&& func) noexcept
{
	if (m_pthreadRecvLoop != nullptr) [[unlikely]] {
		LOG_WARNING_NEW("Pthread recv loop cannot be changed for connection id: {}", m_connection->GetId());
		return false;
	}

	m_pthreadRecvLoop = std::move(func);
	return true;
}

FORCE_INLINE [[nodiscard]] Connection& Connection::Data::GetConnection() const noexcept { return *m_connection; }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Data::GetConnectionId() const noexcept { return m_connection->GetId(); }

FORCE_INLINE [[nodiscard]] std::string_view Connection::Data::GetIpStr() const noexcept { return m_ipStr.Get(); }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Data::GetPthreadId() const noexcept { return m_pthreadId; }

FORCE_INLINE [[nodiscard]] uint32_t Connection::Data::GetIp() const noexcept { return m_ip; }

FORCE_INLINE [[nodiscard]] uint16_t Connection::Data::GetPort() const noexcept { return m_port; }

FORCE_INLINE [[nodiscard]] Connection::Type Connection::Data::GetType() const noexcept { return m_type; }

FORCE_INLINE [[nodiscard]] bool Connection::Data::GetDoReconnection() const noexcept { return m_doReconnection; }

FORCE_INLINE [[nodiscard]] Connection::Statistics Connection::Data::GetStatisticsWithAddress() const noexcept
{
	return m_connection->GetStatisticsWithAddress(*this);
}

FORCE_INLINE [[nodiscard]] void* Connection::Data::Trampoline(void* data) noexcept
{
	// Take over the reference passed by pthread creator, it should be released after the receive loop is finished
	const std::shared_ptr<Data> connectionData{ [data]() {
		const std::unique_ptr<std::shared_ptr<Data>> owner{ static_cast<std::shared_ptr<Data>*>(data) };
		return std::move(*owner);
	}() };

	connectionData->m_pthreadRecvLoop(connectionData);
	return nullptr;
}

/*---------------------------------------------------------------------------------
Connection
---------------------------------------------------------------------------------*/

FORCE_INLINE Connection::Connection(const int32_t connection) noexcept
	: m_id{ COUNTER.fetch_add(1, std::memory_order_relaxed) }
	, m_connection{ connection }
{
}

FORCE_INLINE Connection::Connection(const uint64_t id, const int32_t connection) noexcept
	: m_id{ id }
	, m_connection{ connection }
{
}

FORCE_INLINE Connection::~Connection() noexcept { Close(CloseReason::Normal); }

FORCE_INLINE [[nodiscard]] uint64_t Connection::Recv(void* const buffer, const uint64_t size, const int32_t flags)
{
	Lock::Atomic::Guard _{ m_recvLock };
	if (!m_isUsable.load(std::memory_order_relaxed)) [[unlikely]] {
		return 0;
	}

	while (true) {
		const auto result{ m_recvFunc(m_connection, buffer, size, flags) };
		++m_recvCount;

		if (result > 0) [[likely]] {
			if ((flags & MSG_PEEK) == 0) {
				m_recvBytes += static_cast<uint64_t>(result);
			}
			return static_cast<uint64_t>(result);
		}

		if (result == 0) [[likely]] {
			const auto isStillUsable{ m_isUsable.exchange(false, std::memory_order_release) };
			if (isStillUsable) {
				m_closeReason = CloseReason::ReceiveEnded;
				m_endTimestamp = Timer{};
				LOG_INFO_NEW("Socket is closed by other side, connection id: {}", m_id);
				return 0;
			}

			LOG_DEBUG_NEW("Socket is closed on our side, connection id: {}", m_id);
			return 0;
		}

		++m_failedRecvCount;
		const auto error{ errno };
		if (error == EINTR) {
			if (!m_isUsable.load(std::memory_order_relaxed)) {
				LOG_DEBUG_NEW("Recv returned EINTR on unusable socket, connection id: {}", m_id);
				return 0;
			}

			LOG_DEBUG_NEW("Recv returned EINTR on working socket, connection id: {}", m_id);
			continue;
		}

		if (flags & MSG_PEEK) {
			// EWOULDBLOCK is the same error as EAGAIN on Linux
			if (error == EAGAIN || error == EWOULDBLOCK) {
				if (!m_isUsable.load(std::memory_order_relaxed)) {
					LOG_DEBUG_NEW(
						"Non-blocking recv returned EAGAIN/EWOULDBLOCK on unusable socket, connection id: {}", m_id);
					return 0;
				}

				LOG_DEBUG_NEW(
					"Non-blocking recv returned EAGAIN/EWOULDBLOCK on working socket, connection id: {}", m_id);
				continue;
			}
		}

		const auto isStillUsable{ m_isUsable.exchange(false, std::memory_order_release) };
		if (isStillUsable) {
			m_closeReason = CloseReason::ReceiveError;
			m_endTimestamp = Timer{};
		}

		LOG_ERROR_NEW(
			"Recv returned unrecoverable error №{}: {}, connection id: {}", error, std::strerror(error), m_id);
		return 0;
	}
}

FORCE_INLINE [[nodiscard]] bool Connection::Send(const void* const buffer, const uint64_t size, const int32_t flags)
{
	if (size == 0) [[unlikely]] {
		LOG_WARNING_NEW("Send requires a positive size, connection id: {}", m_id);
		return false;
	}

	// Keep one logical send contiguous even when the underlying sender requires several attempts.
	Lock::Atomic::Guard _{ m_sendLock };
	uint64_t sent{};
	while (sent < size) {
		{
			const auto isStillUsable{ m_isUsable.load(std::memory_order_relaxed) };
			if (!isStillUsable) [[unlikely]] {
				LOG_PROTOCOL_NEW("Attempt to send on inactive connection id: {} is interrupted", m_id);
				return false;
			}
		}

		const auto remaining{ size - sent };
		const auto result{ m_sendFunc(m_connection, static_cast<const char*>(buffer) + sent, remaining, flags) };
		++m_sendCount;
		if (result > 0) [[likely]] {
			const auto count{ static_cast<uint64_t>(result) };
			if (count > remaining) [[unlikely]] {
				const auto isStillUsable{ m_isUsable.exchange(false, std::memory_order_relaxed) };
				if (isStillUsable) {
					m_closeReason = CloseReason::SendError;
					m_endTimestamp = Timer{};
				}
				++m_failedSendCount;
				LOG_ERROR_NEW(
					"Send returned invalid count: {}, requested: {}, connection id: {}", count, remaining, m_id);
				return false;
			}

			m_sentBytes += count;
			sent += count;
			continue;
		}

		if (result == 0) {
			const auto isStillUsable{ m_isUsable.exchange(false, std::memory_order_relaxed) };
			if (isStillUsable) {
				m_closeReason = CloseReason::SendError;
				m_endTimestamp = Timer{};
			}
			LOG_DEBUG_NEW("Send returns zero, connection id: {}", m_id);
			return false;
		}

		const auto error{ errno };
		++m_failedSendCount;
		if (error == EINTR) {
			const auto isStillUsable{ m_isUsable.load(std::memory_order_relaxed) };
			if (!isStillUsable) {
				LOG_DEBUG_NEW("Send returned EINTR on shutdown socket, connection id: {}", m_id);
				return false;
			}

			LOG_DEBUG_NEW("Send returned EINTR, connection id: {}", m_id);
			continue;
		}

		const auto isStillUsable{ m_isUsable.exchange(false, std::memory_order_relaxed) };
		if (isStillUsable) {
			m_closeReason = CloseReason::SendError;
			m_endTimestamp = Timer{};
		}
		LOG_ERROR_NEW("Send failed with error №{}: {}, connection id: {}", error, std::strerror(error), m_id);
		return false;
	}

	return true;
}

template <typename T>
	requires std::is_convertible_v<T, Connection::RecvFuncT>
FORCE_INLINE void Connection::SetRecv(T&& f) noexcept
{
	Lock::Atomic::Guard _{ m_recvLock };
	if (!m_isUsable.load(std::memory_order_relaxed)) [[unlikely]] {
		return;
	}

	m_recvFunc = std::forward<T>(f);
}

template <typename T>
	requires std::is_convertible_v<T, Connection::SendFuncT>
FORCE_INLINE void Connection::SetSend(T&& f) noexcept
{
	Lock::Atomic::Guard _{ m_sendLock };
	if (!m_isUsable.load(std::memory_order_relaxed)) [[unlikely]] {
		return;
	}

	m_sendFunc = std::forward<T>(f);
}

FORCE_INLINE [[nodiscard]] uint64_t Connection::GetId() const noexcept { return m_id; }

FORCE_INLINE [[nodiscard]] bool Connection::IsActive() const noexcept
{
	return !m_isClosed.load(std::memory_order_relaxed) && m_isUsable.load(std::memory_order_relaxed);
}

FORCE_INLINE [[nodiscard]] Connection::Statistics Connection::GetOnlyStatistics() const noexcept
{
	const Lock::Atomic::Guard _{ m_recvLock };
	const Lock::Atomic::Guard _{ m_sendLock };

	return Statistics{ m_startTimestamp, m_endTimestamp, m_id, m_recvCount, m_recvBytes, m_failedRecvCount, m_sendCount,
		m_sentBytes, m_failedSendCount, SString<16>{}, /*port=*/0, m_closeReason };
}

FORCE_INLINE [[nodiscard]] Connection::Statistics Connection::GetStatisticsWithAddress(
	const Connection::Data& data) const noexcept
{
	const Lock::Atomic::Guard _{ m_recvLock };
	const Lock::Atomic::Guard _{ m_sendLock };

	SString<16> ipStr{};
	(void)ipStr.Copy(data.GetIpStr());

	return Statistics{ m_startTimestamp, m_endTimestamp, m_id, m_recvCount, m_recvBytes, m_failedRecvCount, m_sendCount,
		m_sentBytes, m_failedSendCount, ipStr, data.GetPort(), m_closeReason };
}

FORCE_INLINE void Connection::Close(const CloseReason reason) noexcept
{
	{
		const auto isAlreadyClosed{ m_isClosed.exchange(true, std::memory_order_acq_rel) };
		if (isAlreadyClosed) {
			return;
		}
	}

	const auto wasUsable{ m_isUsable.exchange(false, std::memory_order_release) };
	if (shutdown(m_connection, SHUT_RDWR) == -1) [[unlikely]] {
		const auto error{ errno };
		if (error == ENOTCONN) {
			LOG_DEBUG_NEW("Is already closed, connection id: {}", m_id);
		}
		else {
			LOG_WARNING_NEW("Shutdown is failed, connection id: {}. Error №{}: {}", m_id, error, std::strerror(error));
		}
	}

	const Lock::Atomic::Guard _{ m_recvLock };
	const Lock::Atomic::Guard _{ m_sendLock };

	if (wasUsable) {
		m_closeReason = reason;
		m_endTimestamp = Timer{};
	}

	if (close(m_connection) != -1) [[likely]] {
		LOG_DEBUG_NEW("Is closed, connection id: {}", m_id);
		return;
	}

	const auto error{ errno };
	LOG_WARNING_NEW("Closing is failed, connection id: {}. Error №{}: {}", m_id, error, std::strerror(error));
}

FORCE_INLINE [[nodiscard]] constexpr std::string_view Connection::EnumToString(const Type type) noexcept
{
	// Must generate a jump table when the case labels are not dense, but short, and fill empty with default case.
	switch (type) {
	case Type::Undefined:
		return "Undefined";
	case Type::Outcome:
		return "Outcome";
	case Type::Manager:
		return "Manager";
	case Type::Income:
		return "Income";
	case Type::Max:
		return "Max";
	default:
		LOG_ERROR_NEW("Unknown connection type: {}", U(type));
		return "Unknown";
	}
}

FORCE_INLINE [[nodiscard]] constexpr std::string_view Connection::EnumToString(const CloseReason reason) noexcept
{
	static_assert(U(CloseReason::Max) == 7, "CloseReason::Max has changed, update EnumToString");

	switch (reason) {
	case CloseReason::Undefined:
		return "Undefined";
	case CloseReason::Normal:
		return "Normal";
	case CloseReason::ReceiveEnded:
		return "ReceiveEnded";
	case CloseReason::ReceiveError:
		return "ReceiveError";
	case CloseReason::SendError:
		return "SendError";
	case CloseReason::ServerStopped:
		return "ServerStopped";
	case CloseReason::Rejected:
		return "Rejected";
	case CloseReason::Max:
		return "Max";
	default:
		LOG_ERROR_NEW("Unknown connection close reason: {}", U(reason));
		return "Unknown";
	}
}

} // namespace MSAPI

#endif // MSAPI_CONNECTION_INL