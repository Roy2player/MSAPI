/**************************
 * @file        connection.inl
 * @date        2026-10-06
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
 * @brief Unit test for Connection.
 *
 * 1. Destructor closes the descriptor and the peer reads end of file.
 * 2. The first Close records the end timestamp and reason and closes the descriptor exactly once.
 * 3. Send rejects empty requests and counts short writes and EINTR retries while preserving byte progress.
 * 4. Send accounts for partial progress and preserves terminal failure details through Close.
 * 5. Invalid send results count as attempts, contribute zero bytes, and preserve the first close reason.
 * 6. Statistics are available between receives and after disconnect. A busy receive lock yields an empty snapshot.
 * 7. Receive counts peeks and EOF as attempts and counts only consumed bytes.
 * 8. Receive counts retries and fatal errors and keeps the first termination details.
 * 9. Close reasons convert to their names at compile time, with an unknown-value fallback at runtime.
 */

#ifndef MSAPI_UNIT_TEST_CONNECTION_INL
#define MSAPI_UNIT_TEST_CONNECTION_INL

#include "../../../../library/source/server/connection.inl"
#include "../../../../library/source/test/test.inl"
#include <array>
#include <fcntl.h>
#include <sys/socket.h>

namespace MSAPI {

namespace Test {

namespace Unit {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Unit test for Connection.
 *
 * @return True if all tests passed and false if something went wrong.
 */
FORCE_INLINE [[nodiscard]] bool Connection();

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

FORCE_INLINE [[nodiscard]] bool Connection()
{
	LOG_INFO("MSAPI UNIT TEST Connection");

	MSAPI::Test::Test t;
	using CloseReason = MSAPI::Connection::CloseReason;
	const Timer unsetTimestamp{ 0, 0 };

	// 1. Destructor closes descriptor and peer reads end of file
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		{
			const MSAPI::Connection connection{ sockets[0] };
			RETURN_IF_FALSE(t.Assert(connection.IsActive(), true, "New connection is active"));
		}
		RETURN_IF_FALSE(
			t.Assert(fcntl(sockets[0], F_GETFD) == -1 && errno == EBADF, true, "Destructor closes descriptor"));
		char byte{};
		RETURN_IF_FALSE(t.Assert(static_cast<int64_t>(read(sockets[1], &byte, 1)), 0, "Peer reads end of file"));
		(void)close(sockets[1]);
	}

	// 2. Only the first Close closes descriptor, destructor after Close does not close reused descriptor
	// number
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		auto connection{ std::make_unique<MSAPI::Connection>(sockets[0]) };
		RETURN_IF_FALSE(t.Assert(connection->IsActive(), true, "Connection is active before Close"));
		connection->Close(CloseReason::ServerStopped);
		RETURN_IF_FALSE(t.Assert(connection->IsActive(), false, "Close marks connection as inactive"));
		RETURN_IF_FALSE(t.Assert(fcntl(sockets[0], F_GETFD) == -1 && errno == EBADF, true, "Close closes descriptor"));
		const auto closed{ connection->GetStatistics() };
		RETURN_IF_FALSE(t.Assert(closed.GetCloseReason(), CloseReason::ServerStopped, "Close records supplied reason"));
		RETURN_IF_FALSE(t.Assert(closed.GetEndTimestamp() != unsetTimestamp, true, "Close records end timestamp"));

		connection->Close(CloseReason::Normal);
		RETURN_IF_FALSE(t.Assert(connection->IsActive(), false, "Repeated Close preserves inactive state"));
		const auto repeatedClose{ connection->GetStatistics() };
		RETURN_IF_FALSE(
			t.Assert(repeatedClose.GetCloseReason(), closed.GetCloseReason(), "First close reason is kept"));
		RETURN_IF_FALSE(t.Assert(
			repeatedClose.GetEndTimestamp() == closed.GetEndTimestamp(), true, "First close timestamp is kept"));

		// The lowest free number is taken, which is the number of the closed descriptor
		const auto reused{ dup(sockets[1]) };
		RETURN_IF_FALSE(t.Assert(reused, sockets[0], "Number of closed descriptor is reused"));
		connection.reset();
		RETURN_IF_FALSE(
			t.Assert(fcntl(reused, F_GETFD) != -1, true, "Destructor after Close does not close reused descriptor"));
		(void)close(reused);
		(void)close(sockets[1]);
	}

	// 3. An empty request is rejected before sending. Short writes and EINTR preserve the byte offset, size and flags.
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		MSAPI::Connection connection{ sockets[0] };
		const MSAPI::Connection peer{ sockets[1] };
		const std::string_view payload{ "abcdefgh" };
		std::string output;
		uint64_t attempts{};
		bool argumentsCorrect{ true };
		connection.SetSend([&output, &attempts, &argumentsCorrect, payload](
							   int32_t, const void* buffer, const uint64_t size, const int32_t flags) -> int64_t {
			++attempts;
			argumentsCorrect = argumentsCorrect && buffer == payload.data() + output.size()
				&& size == payload.size() - output.size() && flags == MSG_NOSIGNAL;
			if (attempts == 2) {
				errno = EINTR;
				return -1;
			}

			const uint64_t count{ size > 3 ? 3 : size };
			output.append(static_cast<const char*>(buffer), count);
			return static_cast<int64_t>(count);
		});
		RETURN_IF_FALSE(t.Assert(
			connection.Send(payload.data(), /*size=*/0, MSG_NOSIGNAL), false, "Send rejects an empty request"));
		RETURN_IF_FALSE(t.Assert(attempts, 0, "An empty request never calls the sender"));
		const auto afterEmptySend{ connection.GetStatistics() };
		RETURN_IF_FALSE(
			t.Assert(afterEmptySend.GetSendCount(), 0, "An empty request leaves the attempt count unchanged"));
		RETURN_IF_FALSE(t.Assert(afterEmptySend.GetSentBytes(), 0, "An empty request leaves the byte count unchanged"));
		RETURN_IF_FALSE(
			t.Assert(afterEmptySend.GetFailedSendCount(), 0, "An empty request leaves the failure count unchanged"));
		RETURN_IF_FALSE(t.Assert(connection.IsActive(), true, "Rejecting an empty request preserves active state"));

		RETURN_IF_FALSE(t.Assert(connection.Send(payload.data(), payload.size(), MSG_NOSIGNAL), true,
			"Send succeeds after sending all bytes"));
		RETURN_IF_FALSE(t.Assert(output, std::string{ payload }, "Short writes preserve complete payload"));
		RETURN_IF_FALSE(t.Assert(attempts, uint64_t{ 4 }, "EINTR retries remaining bytes"));
		RETURN_IF_FALSE(t.Assert(argumentsCorrect, true, "Every attempt receives correct buffer, size and flags"));
		RETURN_IF_FALSE(t.Assert(connection.IsActive(), true, "Successful sends preserve active state"));
		const auto statistics{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(statistics.GetSendCount(), attempts, "Statistics include all send attempts"));
		RETURN_IF_FALSE(t.Assert(statistics.GetSentBytes(), payload.size(), "Statistics include only bytes sent"));
		RETURN_IF_FALSE(
			t.Assert(statistics.GetFailedSendCount(), 1, "Statistics count EINTR as a failed send attempt"));
		RETURN_IF_FALSE(
			t.Assert(statistics.GetCloseReason(), CloseReason::Undefined, "Retry leaves close reason unset"));
	}

	// 4. A failure after partial progress must not look like a successful send.
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		MSAPI::Connection connection{ sockets[0] };
		const MSAPI::Connection peer{ sockets[1] };
		uint64_t attempts{};
		connection.SetSend([&attempts](int32_t, const void*, uint64_t, int32_t) -> int64_t {
			if (++attempts == 1) {
				return 2;
			}

			errno = EPIPE;
			return -1;
		});
		RETURN_IF_FALSE(t.Assert(connection.Send("abcd", 4, MSG_NOSIGNAL), false, "Partial failure returns false"));
		RETURN_IF_FALSE(t.Assert(connection.IsActive(), false, "Transport failure marks connection as inactive"));
		RETURN_IF_FALSE(t.Assert(connection.Send("abcd", 4, MSG_NOSIGNAL), false, "Failed sender is inactive"));
		RETURN_IF_FALSE(t.Assert(attempts, uint64_t{ 2 }, "Inactive sender is not called again"));
		RETURN_IF_FALSE(t.Assert(fcntl(sockets[0], F_GETFD) != -1, true, "Failed connection retains its descriptor"));
		const auto failed{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(failed.GetSendCount(), 2, "Statistics count attempts before send failure"));
		RETURN_IF_FALSE(t.Assert(failed.GetSentBytes(), 2, "Statistics preserve partial send progress"));
		RETURN_IF_FALSE(t.Assert(failed.GetFailedSendCount(), 1, "Statistics count the failed send attempt"));
		RETURN_IF_FALSE(t.Assert(failed.GetCloseReason(), CloseReason::SendError, "Failed send records its reason"));
		RETURN_IF_FALSE(
			t.Assert(failed.GetEndTimestamp() != unsetTimestamp, true, "Failed send records end timestamp"));

		connection.Close(CloseReason::Normal);
		RETURN_IF_FALSE(t.Assert(connection.IsActive(), false, "Close preserves failed connection's inactive state"));
		const auto closed{ connection.GetStatistics() };
		RETURN_IF_FALSE(
			t.Assert(closed.GetCloseReason(), failed.GetCloseReason(), "Close preserves send failure reason"));
		RETURN_IF_FALSE(t.Assert(
			closed.GetEndTimestamp() == failed.GetEndTimestamp(), true, "Close preserves send failure timestamp"));
	}

	// 5. Zero and counts exceeding the remaining buffer invalidate the sender.
	for (const int64_t result : { int64_t{}, int64_t{ 5 } }) {
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		MSAPI::Connection connection{ sockets[0] };
		const MSAPI::Connection peer{ sockets[1] };
		uint64_t attempts{};
		connection.SetSend([&attempts, result](int32_t, const void*, uint64_t, int32_t) -> int64_t {
			++attempts;
			return result;
		});
		RETURN_IF_FALSE(t.Assert(connection.Send("abcd", 4, MSG_NOSIGNAL), false, "Invalid count returns false"));
		RETURN_IF_FALSE(t.Assert(connection.IsActive(), false, "Invalid count marks connection as inactive"));
		RETURN_IF_FALSE(t.Assert(connection.Send("abcd", 4, MSG_NOSIGNAL), false, "Invalid sender is inactive"));
		RETURN_IF_FALSE(t.Assert(attempts, uint64_t{ 1 }, "Invalid sender is not called again"));
		const auto statistics{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(statistics.GetSendCount(), 1, "Statistics count the invalid send attempt"));
		RETURN_IF_FALSE(t.Assert(statistics.GetSentBytes(), 0, "Invalid send contributes no bytes"));
		RETURN_IF_FALSE(
			t.Assert(statistics.GetCloseReason(), CloseReason::SendError, "Invalid send records a send error"));
		RETURN_IF_FALSE(
			t.Assert(statistics.GetEndTimestamp() != unsetTimestamp, true, "Invalid send records an end timestamp"));
	}

	// An in-flight sender can return zero after receive has already recorded a close reason.
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		MSAPI::Connection connection{ sockets[0] };
		const MSAPI::Connection peer{ sockets[1] };
		connection.SetRecv([](int32_t, void*, uint64_t, int32_t) noexcept -> int64_t { return 0; });
		connection.SetSend([&connection](int32_t, const void*, uint64_t, int32_t) -> int64_t {
			// Complete the receive before returning from the sender to control the order of the two outcomes.
			char byte{};
			(void)connection.Recv(&byte, /*size=*/1, /*flags=*/0);
			return 0;
		});
		RETURN_IF_FALSE(t.Assert(connection.Send("abcd", 4, MSG_NOSIGNAL), false, "Zero return still fails the send"));
		const auto statistics{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(statistics.GetSendCount(), 1, "Statistics count the in-flight send attempt"));
		RETURN_IF_FALSE(t.Assert(
			statistics.GetCloseReason(), CloseReason::ReceiveEnded, "Zero return preserves the receive close reason"));
	}

	// 6. A snapshot is empty only while the receive lock is held and retains its values after closure.
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		const MSAPI::Connection peer{ sockets[1] };
		constexpr uint64_t id{ 42 };
		const Timer beforeConstruction{};
		MSAPI::Connection connection{ id, sockets[0] };
		const Timer afterConstruction{};
		RETURN_IF_FALSE(t.Assert(connection.GetId(), id, "Connection exposes the supplied ID"));
		const auto initial{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(initial.Empty(), false, "A snapshot with zero counters is available"));
		const auto startTimestamp{ initial.GetStartTimestamp() };
		RETURN_IF_FALSE(t.Assert(beforeConstruction <= startTimestamp && startTimestamp <= afterConstruction, true,
			"Start timestamp is recorded at construction"));
		RETURN_IF_FALSE(t.Assert(initial.GetEndTimestamp() == unsetTimestamp, true, "Initial end timestamp is unset"));
		RETURN_IF_FALSE(t.Assert(initial.GetCloseReason(), CloseReason::Undefined, "Initial close reason is unset"));
		RETURN_IF_FALSE(t.Assert(initial.GetRecvCount(), 0, "Initial receive attempts are zero"));
		RETURN_IF_FALSE(t.Assert(initial.GetRecvBytes(), 0, "Initial received bytes are zero"));
		RETURN_IF_FALSE(t.Assert(initial.GetFailedRecvCount(), 0, "Initial receive failures are zero"));
		RETURN_IF_FALSE(t.Assert(initial.GetSendCount(), 0, "Initial send attempts are zero"));
		RETURN_IF_FALSE(t.Assert(initial.GetSentBytes(), 0, "Initial sent bytes are zero"));
		RETURN_IF_FALSE(t.Assert(initial.GetFailedSendCount(), 0, "Initial send failures are zero"));

		bool emptyDuringReceive{};
		connection.SetRecv([&connection, &emptyDuringReceive](int32_t, void* buffer, uint64_t, int32_t) -> int64_t {
			// Recv holds its receive lock while calling the injected receiver.
			emptyDuringReceive = connection.GetStatistics().Empty();
			*static_cast<char*>(buffer) = 'a';
			return 1;
		});
		char byte{};
		RETURN_IF_FALSE(t.Assert(connection.Recv(&byte, /*size=*/1, /*flags=*/0), 1, "Receive completes"));
		RETURN_IF_FALSE(t.Assert(emptyDuringReceive, true, "A held receive lock yields an empty snapshot"));
		const auto received{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(received.Empty(), false, "A snapshot is available after receive returns"));
		RETURN_IF_FALSE(t.Assert(received.GetRecvCount(), 1, "Snapshot counts the completed receive"));
		RETURN_IF_FALSE(t.Assert(received.GetRecvBytes(), 1, "Snapshot includes the received byte"));

		connection.Close(CloseReason::Normal);
		RETURN_IF_FALSE(t.Assert(
			initial.GetEndTimestamp() == unsetTimestamp, true, "Later closure cannot change an earlier snapshot"));
	}

	// 7. Peeking counts an attempt without consuming bytes, and EOF sets the close reason without counting a failure.
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		MSAPI::Connection connection{ sockets[0] };
		MSAPI::Connection peer{ sockets[1] };
		const auto startTimestamp{ connection.GetStatistics().GetStartTimestamp() };
		constexpr std::string_view payload{ "abc" };
		RETURN_IF_FALSE(t.Assert(peer.Send(payload.data(), payload.size(), MSG_NOSIGNAL), true, "Peer sends payload"));
		char buffer[3]{};
		RETURN_IF_FALSE(t.Assert(connection.Recv(buffer, sizeof(buffer), MSG_PEEK), payload.size(), "Receive peeks"));
		const auto peeked{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(peeked.GetRecvCount(), 1, "Statistics count the peek attempt"));
		RETURN_IF_FALSE(t.Assert(peeked.GetRecvBytes(), 0, "Peeked bytes are excluded"));
		RETURN_IF_FALSE(
			t.Assert(connection.Recv(buffer, sizeof(buffer), /*flags=*/0), payload.size(), "Receive consumes"));
		RETURN_IF_FALSE(t.Assert(std::string_view(buffer, sizeof(buffer)), payload, "Peek leaves payload available"));

		peer.Close(CloseReason::Normal);
		RETURN_IF_FALSE(t.Assert(connection.Recv(buffer, sizeof(buffer), /*flags=*/0), 0, "Peer closure returns EOF"));
		RETURN_IF_FALSE(
			t.Assert(connection.Recv(buffer, sizeof(buffer), /*flags=*/0), 0, "Inactive receiver returns zero"));
		const auto ended{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(ended.Empty(), false, "A snapshot is available after peer EOF"));
		RETURN_IF_FALSE(t.Assert(ended.GetRecvCount(), 3, "Statistics count the peek, read and EOF attempts"));
		RETURN_IF_FALSE(t.Assert(ended.GetRecvBytes(), payload.size(), "Statistics count each consumed byte once"));
		RETURN_IF_FALSE(t.Assert(ended.GetFailedRecvCount(), 0, "Orderly EOF is not a failed receive"));
		RETURN_IF_FALSE(t.Assert(ended.GetCloseReason(), CloseReason::ReceiveEnded, "Peer EOF records its reason"));
		RETURN_IF_FALSE(
			t.Assert(ended.GetStartTimestamp() == startTimestamp, true, "Receive leaves start timestamp intact"));
		RETURN_IF_FALSE(t.Assert(ended.GetEndTimestamp() >= startTimestamp, true, "EOF records end timestamp"));
	}

	// 8. Retryable receive errors are counted without closing the connection, and a fatal error records termination.
	{
		int32_t sockets[2]{};
		RETURN_IF_FALSE(t.Assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets), 0, "Socket pair is created"));
		MSAPI::Connection connection{ sockets[0] };
		const MSAPI::Connection peer{ sockets[1] };
		constexpr std::array errors{ EINTR, EAGAIN, 0 };
		size_t attempts{};
		connection.SetRecv([&attempts, &errors](int32_t, void* buffer, uint64_t, int32_t) noexcept -> int64_t {
			const auto error{ attempts < errors.size() ? errors[attempts++] : ECONNRESET };
			if (error == 0) {
				*static_cast<char*>(buffer) = 'a';
				return 1;
			}

			errno = error;
			return -1;
		});
		char byte{};
		RETURN_IF_FALSE(t.Assert(connection.Recv(&byte, 1, MSG_PEEK), 1, "Peek retries EINTR and EAGAIN"));
		const auto retried{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(retried.GetRecvCount(), 3, "Statistics include receive retries"));
		RETURN_IF_FALSE(t.Assert(retried.GetFailedRecvCount(), 2, "Statistics include both retryable receive errors"));
		RETURN_IF_FALSE(t.Assert(retried.GetRecvBytes(), 0, "Retrying a peek does not count bytes"));
		RETURN_IF_FALSE(t.Assert(retried.GetCloseReason(), CloseReason::Undefined, "Retries leave close reason unset"));

		RETURN_IF_FALSE(t.Assert(connection.Recv(&byte, 1, /*flags=*/0), 0, "Fatal receive error returns zero"));
		const auto failed{ connection.GetStatistics() };
		RETURN_IF_FALSE(t.Assert(failed.GetRecvCount(), 4, "Statistics count the terminal receive attempt"));
		RETURN_IF_FALSE(t.Assert(failed.GetFailedRecvCount(), 3, "Statistics include the terminal receive error"));
		RETURN_IF_FALSE(
			t.Assert(failed.GetCloseReason(), CloseReason::ReceiveError, "Failed receive records its reason"));
		RETURN_IF_FALSE(
			t.Assert(failed.GetEndTimestamp() != unsetTimestamp, true, "Failed receive records end timestamp"));

		connection.Close(CloseReason::Normal);
		const auto closed{ connection.GetStatistics() };
		RETURN_IF_FALSE(
			t.Assert(closed.GetCloseReason(), failed.GetCloseReason(), "Close preserves receive failure reason"));
		RETURN_IF_FALSE(t.Assert(
			closed.GetEndTimestamp() == failed.GetEndTimestamp(), true, "Close preserves receive failure timestamp"));
	}

	// 9. Close reason names are constexpr, and unrecognized values use the runtime fallback.
	static_assert(MSAPI::Connection::EnumToString(CloseReason::Undefined) == "Undefined");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::Normal) == "Normal");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::ReceiveEnded) == "ReceiveEnded");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::ReceiveError) == "ReceiveError");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::SendError) == "SendError");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::ServerStopped) == "ServerStopped");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::Rejected) == "Rejected");
	static_assert(MSAPI::Connection::EnumToString(CloseReason::Max) == "Max");

	constexpr auto unknownReason{ static_cast<CloseReason>(U(CloseReason::Max) + 1) };
	RETURN_IF_FALSE(t.Assert(MSAPI::Connection::EnumToString(unknownReason), std::string_view{ "Unknown" },
		"Unknown close reason is handled"));

	return t.Passed<bool>();
}

} // namespace Unit

} // namespace Test

} // namespace MSAPI

#endif // MSAPI_UNIT_TEST_CONNECTION_INL