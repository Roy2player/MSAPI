/**************************
 * @file        signalHandler.inl
 * @date        2026-12-25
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
 * @brief Synchronous dispatch of process-directed shutdown and child status signals.
 */

#ifndef MSAPI_SIGNAL_HANDLER_INL
#define MSAPI_SIGNAL_HANDLER_INL

#include "../help/log.inl"
#include <cerrno>
#include <csignal>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <utility>

namespace MSAPI {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Waits for process-directed signals on a dedicated thread so callbacks can log and acquire locks.
 *
 * Block() adds the selected signals to the calling thread's mask. Each new thread inherits its creator's mask.
 * A signal sent to the process can remain pending until the dedicated thread accepts it with sigwait(). This lets the
 * callback run without interrupting a worker that may already hold a lock the callback needs.
 *
 * Manager treats the signals below as shutdown requests. The waiter exits when the callback returns normally.
 *
 * **Terminal and termination signals**
 * - SIGHUP originally indicated that a serial line had disconnected. Today a process can receive it when its
 *   controlling terminal closes, for example when a remote terminal session ends. Many daemons use SIGHUP to
 *   reload configuration or reopen log files. Manager shuts down instead. The nohup command starts a program
 *   with SIGHUP set to be ignored.
 * - SIGINT asks the foreground process group to interrupt its work. The terminal usually sends it when the user
 *   presses Ctrl+C. The interrupt character is configurable and can be Delete on some systems. A serial terminal
 *   can also generate SIGINT on a break condition.
 * - SIGQUIT asks the foreground process group to quit, usually when the user presses Ctrl+Backslash. Its default
 *   action terminates the process and can produce a core dump for debugging. Manager handles the request through
 *   its normal shutdown path, so this signal does not produce a core dump.
 * - SIGTERM is the default signal sent by the kill command. A process can catch, block or ignore it. Like SIGINT,
 *   it gives Manager an opportunity to save state, close connections and release resources before exiting.
 * - SIGUSR1 and SIGUSR2 let applications define their own notifications. MSAPI reserves both for shutdown.
 *
 * **Timer signals**
 * - SIGALRM reports expiration of alarm() or the ITIMER_REAL timer set by setitimer(). It measures elapsed
 *   wall-clock time, including time the process spends asleep or waiting for I/O.
 * - SIGVTALRM reports expiration of ITIMER_VIRTUAL. This timer counts CPU time spent executing user code across
 *   all threads in the process. It stops counting while all threads sleep.
 * - SIGPROF reports expiration of ITIMER_PROF. It counts both user CPU time and time the kernel spends working
 *   on behalf of the process. Profilers can use it with SIGVTALRM to distinguish these two costs.
 *
 * **Signals whose source affects delivery**
 * - SIGABRT usually comes from abort(), for example after a failed assertion. The waiter can accept SIGABRT sent
 *   to the process with kill(). Calling abort() unblocks SIGABRT and raises it in the calling thread, so abort()
 *   still terminates the process without waiting for the shutdown callback.
 * - SIGPIPE usually means a thread wrote to a pipe after the last reader closed it. A write to a disconnected
 *   stream socket can also generate SIGPIPE. The waiter can accept SIGPIPE sent to the process with kill(),
 *   but it cannot consume a signal directed to another thread. With SIGPIPE blocked, the writer must handle
 *   the EPIPE error. Socket sends can suppress signal generation with MSG_NOSIGNAL.
 *
 * **Child status notifications**
 * - SIGCHLD tells a parent that a child exited, stopped or resumed. Block() includes it only when watchChildren
 *   is true. The waiter continues after the callback. Several child exits can produce a single pending SIGCHLD,
 *   so Manager calls waitpid() with WNOHANG until it has reaped every available child without blocking.
 *
 * @attention Block() excludes the following hardware faults. The kernel delivers each fault to the thread that
 * executed the offending instruction. Blocking such a fault can cause undefined behavior.
 * - SIGFPE reports an arithmetic fault. Despite the name "floating-point exception", it also covers integer
 *   arithmetic errors such as division by zero.
 * - SIGILL reports an attempt to execute an illegal instruction. Examples include an unsupported machine
 *   instruction and, on some architectures, a privileged instruction executed in user mode.
 * - SIGSEGV reports a segmentation fault. The thread may have accessed an unmapped address or violated a
 *   memory protection rule, for example by writing to a read-only page.
 *
 * SIGKILL terminates the process without giving it a chance to clean up. SIGSTOP suspends execution until
 * SIGCONT allows the process to resume. A process cannot catch, block or ignore SIGKILL or SIGSTOP.
 *
 * @note The selected signals stay blocked through teardown. Applications that use timers, profilers or custom
 * signal protocols must account for the shutdown behavior above.
 *
 * @concurrency No.
 */
class SignalHandler {
private:
	sigset_t m_signals{};
	bool m_isBlocked{};
	std::jthread m_thread;

public:
	FORCE_INLINE SignalHandler() noexcept = default;

	/**************************
	 * @brief Stops the signal thread and waits for its callback to return.
	 *
	 * @see Stop().
	 *
	 * @test Yes.
	 */
	FORCE_INLINE ~SignalHandler() noexcept;

	SignalHandler(const SignalHandler&) = delete;
	SignalHandler(SignalHandler&&) = delete;
	SignalHandler& operator=(const SignalHandler&) = delete;
	SignalHandler& operator=(SignalHandler&&) = delete;

public:
	/**************************
	 * @brief Blocks the selected signals for the calling thread and threads it subsequently creates.
	 *
	 * @param watchChildren Includes child status changes when true.
	 * @param previousMask Receives the original mask for launching child processes.
	 *
	 * @pre Call once at process startup before starting the logger or any other thread.
	 *
	 * @return Zero on success or the POSIX error number on failure.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] int32_t Block(bool watchChildren, sigset_t& previousMask) noexcept;

	/**************************
	 * @brief Waits for signals without polling. The first shutdown request ends the wait loop after dispatch.
	 *
	 * @tparam Callback Callable that accepts a signal number.
	 *
	 * @param callback Handles each signal in normal thread context.
	 *
	 * @pre Block() succeeded. Objects used by the callback outlive Stop(). Only one thread consumes these signals.
	 *
	 * @return True if the thread started, false if the mask is missing, a waiter exists or thread creation fails.
	 *
	 * @test Yes.
	 */
	template <typename Callback> FORCE_INLINE [[nodiscard]] bool Start(Callback&& callback) noexcept;

	/**************************
	 * @brief Wakes the waiter without dispatching a shutdown request and joins any callback in progress.
	 *
	 * @pre The caller is outside the signal thread and holds no lock needed by the callback.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Stop() noexcept;
};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
SignalHandler
---------------------------------------------------------------------------------*/

FORCE_INLINE SignalHandler::~SignalHandler() noexcept { Stop(); }

FORCE_INLINE [[nodiscard]] int32_t SignalHandler::Block(const bool watchChildren, sigset_t& previousMask) noexcept
{
	if (m_isBlocked) [[unlikely]] {
		return EALREADY;
	}

	if (sigemptyset(&m_signals) != 0) [[unlikely]] {
		return errno;
	}

	constexpr int32_t shutdownSignals[]{ SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGUSR1, SIGUSR2, SIGALRM, SIGVTALRM,
		SIGPROF, SIGABRT, SIGPIPE };
	for (const int32_t signal : shutdownSignals) {
		if (sigaddset(&m_signals, signal) != 0) [[unlikely]] {
			return errno;
		}
	}

	if (watchChildren && sigaddset(&m_signals, SIGCHLD) != 0) [[unlikely]] {
		return errno;
	}

	const auto error{ pthread_sigmask(SIG_BLOCK, &m_signals, &previousMask) };
	m_isBlocked = error == 0;
	return error;
}

template <typename Callback> FORCE_INLINE [[nodiscard]] bool SignalHandler::Start(Callback&& callback) noexcept
{
	if (!m_isBlocked || m_thread.joinable()) [[unlikely]] {
		return false;
	}

	try {
		m_thread = std::jthread{ [signals = m_signals, handle = std::forward<Callback>(callback)](
									 const std::stop_token stop) noexcept {
			while (!stop.stop_requested()) {
				int32_t signal [[indeterminate]];
				const auto error{ sigwait(&signals, &signal) };
				if (error == EINTR) [[unlikely]] {
					continue;
				}

				if (error != 0) [[unlikely]] {
					LOG_ERROR("Signal wait failed. Error №{}: {}", error, std::strerror(error));
					return;
				}

				if (stop.stop_requested()) {
					return;
				}

				try {
					handle(signal);
				}
				catch (...) {
					LOG_ERROR("Signal {} callback failed. Exception: {}", signal, Log::CatchAnyException());
					continue;
				}

				if (signal != SIGCHLD) {
					return;
				}
			}
		} };
		return true;
	}
	catch (...) {
		LOG_ERROR("Failed to start signal thread. Exception: {}", Log::CatchAnyException());
		return false;
	}
}

FORCE_INLINE void SignalHandler::Stop() noexcept
{
	if (!m_thread.joinable()) {
		return;
	}

	// A thread-directed SIGTERM stays pending even if the waiter has not entered sigwait yet.
	m_thread.request_stop();
	const auto error{ pthread_kill(m_thread.native_handle(), SIGTERM) };
	if (error != 0 && error != ESRCH) [[unlikely]] {
		LOG_ERROR("Failed to wake signal thread. Error №{}: {}", error, std::strerror(error));
	}
	m_thread.join();
}

} // namespace MSAPI

#endif // MSAPI_SIGNAL_HANDLER_INL
