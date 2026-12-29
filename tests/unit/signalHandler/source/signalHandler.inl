/**************************
 * @file        signalHandler.inl
 * @date        2026-12-28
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
 * @brief Unit tests for SignalHandler.
 *
 * 1. The signal mask preserves hardware fault handling and blocks the selected process signals.
 * 2. A dedicated thread handles shutdown before, during and after server startup.
 * 3. Successive child status notifications leave the waiter running.
 * 4. An ordinary stop permits restart. Deletion is idempotent and stopping the waiter skips the callback.
 */

#ifndef MSAPI_UNIT_TEST_SIGNAL_HANDLER_INL
#define MSAPI_UNIT_TEST_SIGNAL_HANDLER_INL

#include "../../../../library/source/server/server.inl"
#include "../../../../library/source/server/signalHandler.inl"
#include "../../../../library/source/test/test.inl"
#include <semaphore>

namespace MSAPI {

namespace Test {

namespace Unit {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Tests process-directed signals and server shutdown.
 *
 * @param signals Handler that blocked shutdown signals and SIGCHLD before the logger started.
 * @param originalMask Signal mask in effect before Block().
 *
 * @locking Is not required.
 *
 * @return True if all assertions pass.
 */
FORCE_INLINE [[nodiscard]] bool SignalHandler(MSAPI::SignalHandler& signals, const sigset_t& originalMask);

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
Free
---------------------------------------------------------------------------------*/

FORCE_INLINE [[nodiscard]] bool SignalHandler(MSAPI::SignalHandler& signals, const sigset_t& originalMask)
{
	LOG_INFO("MSAPI UNIT TEST SignalHandler");

	MSAPI::Test::Test t;
	constexpr auto timeout{ std::chrono::seconds{ 2 } };
	constexpr uint64_t waitTimeUs{ 2000000 };
	constexpr int32_t shutdownSignals[]{ SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGUSR1, SIGUSR2, SIGALRM, SIGVTALRM,
		SIGPROF, SIGABRT, SIGPIPE };

	// 1. Verify the mask before sending any signals that could terminate the test process.
	{
		sigset_t blocked{};
		RETURN_IF_FALSE(t.Assert(pthread_sigmask(SIG_BLOCK, nullptr, &blocked), 0, "Read the signal mask"));
		for (const int32_t signal : { SIGFPE, SIGILL, SIGSEGV }) {
			RETURN_IF_FALSE(
				t.Assert(sigismember(&blocked, signal), sigismember(&originalMask, signal), "Fault mask is unchanged"));
		}

		for (const int32_t signal : shutdownSignals) {
			RETURN_IF_FALSE(t.Assert(sigismember(&blocked, signal), 1, "Shutdown signal is blocked"));
		}
		RETURN_IF_FALSE(t.Assert(sigismember(&blocked, SIGCHLD), 1, "Child notifications are blocked"));
	}

	// 2. Queue most signals before the waiter starts. Race SIGINT with startup and send SIGTERM after listen.
	const auto mainThread{ std::this_thread::get_id() };
	for (const int32_t signal : shutdownSignals) {
		MSAPI::Server server;
		std::binary_semaphore handled{ 0 };
		std::binary_semaphore finished{ 0 };
		int32_t received{};
		bool onWorker{};

		const bool beforeStart{ signal != SIGINT && signal != SIGTERM };
		if (beforeStart) {
			RETURN_IF_FALSE(t.Assert(kill(getpid(), signal), 0, "Queue shutdown before starting the waiter"));
		}

		const bool started{ signals.Start([&server, &handled, &received, &onWorker, mainThread](const int32_t value) {
			received = value;
			onWorker = std::this_thread::get_id() != mainThread;
			server.HandleDeleteRequest();
			handled.release();
		}) };
		RETURN_IF_FALSE(t.Assert(started, true, "Start signal thread before server"));

		if (beforeStart) {
			const bool deleted{ handled.try_acquire_for(timeout) };
			signals.Stop();
			RETURN_IF_FALSE(t.Assert(deleted, true, "Delete before Start"));
		}

		std::jthread listener{ [&server, &finished]() {
			server.Start(INADDR_LOOPBACK, /*port=*/0);
			finished.release();
		} };
		const bool ready{ signal != SIGTERM
			|| t.Wait<MSAPI::Server::State>(
				waitTimeUs, [&server]() { return server.GetState(); }, MSAPI::Server::State::Running,
				"Server is listening") };
		const bool delivered{ beforeStart || (kill(getpid(), signal) == 0 && handled.try_acquire_for(timeout)) };
		const bool stopped{ finished.try_acquire_for(timeout) };

		// Join both threads before any assertion can return and destroy the objects captured by the callbacks.
		if (!stopped) {
			server.Stop();
		}
		listener.join();
		signals.Stop();

		RETURN_IF_FALSE(ready);
		RETURN_IF_FALSE(t.Assert(delivered, true, "Shutdown signal delivered"));
		RETURN_IF_FALSE(t.Assert(stopped, true, "Start returns without another shutdown request"));
		RETURN_IF_FALSE(t.Assert(received, signal, "Expected shutdown signal"));
		RETURN_IF_FALSE(t.Assert(onWorker, true, "Dedicated thread"));
		RETURN_IF_FALSE(t.Assert(server.IsDeleted(), true, "Server remembers deletion"));
		RETURN_IF_FALSE(t.Assert(server.GetState(), MSAPI::Server::State::Stopped, "Signal stopped the server"));
	}

	// 3. Wait for each delivery because the kernel can coalesce identical pending signals.
	{
		std::binary_semaphore childHandled{ 0 };
		uint32_t callbacks{};
		const bool started{ signals.Start([&childHandled, &callbacks](const int32_t signal) {
			++callbacks;
			if (signal == SIGCHLD) {
				childHandled.release();
			}
		}) };
		RETURN_IF_FALSE(t.Assert(started, true, "Start child status waiter"));

		const bool delivered{ kill(getpid(), SIGCHLD) == 0 && childHandled.try_acquire_for(timeout)
			&& kill(getpid(), SIGCHLD) == 0 && childHandled.try_acquire_for(timeout) };
		signals.Stop();
		RETURN_IF_FALSE(t.Assert(delivered, true, "Child notifications keep the waiter alive"));
		RETURN_IF_FALSE(t.Assert(callbacks, 2U, "Stopping the waiter does not dispatch a synthetic shutdown"));
	}

	// 4. Stop and restart the same server, then delete it twice without sending a process signal.
	{
		MSAPI::Server server;
		uint32_t callbacks{};
		const bool started{ signals.Start([&callbacks](int32_t) { ++callbacks; }) };
		RETURN_IF_FALSE(t.Assert(started, true, "Start waiter for programmatic shutdown"));

		for (const bool deleteRequest : { false, true }) {
			std::jthread listener{ [&server]() { server.Start(INADDR_LOOPBACK, /*port=*/0); } };
			const bool running{ t.Wait<MSAPI::Server::State>(
				waitTimeUs, [&server]() { return server.GetState(); }, MSAPI::Server::State::Running,
				deleteRequest ? "Server restarts after an ordinary stop" : "Server starts") };
			if (deleteRequest || !running) {
				server.HandleDeleteRequest();
			}
			else {
				server.Stop();
			}
			listener.join();
			if (!running || !t.Assert(server.IsDeleted(), deleteRequest, "Only a delete request prevents restart")) {
				signals.Stop();
				return false;
			}
		}

		signals.Stop();
		const auto stoppedCount{ server.GetStoppedStateCount() };
		server.HandleDeleteRequest();
		RETURN_IF_FALSE(t.Assert(server.GetStoppedStateCount(), stoppedCount, "Duplicate deletion skips Stop"));
		RETURN_IF_FALSE(t.Assert(callbacks, 0U, "Programmatic shutdown joins the waiter without a delete request"));
	}

	return t.Passed<bool>();
}

} // namespace Unit

} // namespace Test

} // namespace MSAPI

#endif // MSAPI_UNIT_TEST_SIGNAL_HANDLER_INL
