/**************************
 * @file        time.h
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

#ifndef MSAPI_TIME_H
#define MSAPI_TIME_H

#include "macros.inl"
#include <atomic>
#include <chrono>
#include <ctime>
#include <format>
#include <functional>
#include <signal.h>
#include <string>
#include <sys/time.h>

namespace MSAPI {

// Functions that use it must take into leap year
constexpr uint8_t dayPerMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
constexpr uint32_t SECONDS_IN_YEAR = 31536000;
constexpr uint32_t SECONDS_IN_DAY = 86400;
constexpr uint32_t MILLISECONDS_IN_DAY = 86400000;
constexpr uint64_t MICROSECONDS_IN_DAY = 86400000000;
constexpr uint64_t NANOSECONDS_IN_DAY = 86400000000000;
constexpr uint16_t SECONDS_IN_HOUR = 3600;
constexpr uint8_t SECONDS_IN_MINUTE = 60;

/**************************
 * @brief Class to contain and manipulate with time. Can be used as a timer, and as a timestamp container. Negative
 * timestamps are not supported.
 *
 * @attention One timer always has same unique id.
 *
 * @attention The limit of the time is 2262-04-09 23:47:16.854775807. In web sources the result of 9223372035000000000
 * timestamp is 11 April, but not 9 April. This 2 days difference stable within decades.
 *
 * @todo Use std::chrono::year_month_day and std::chrono::sys_days in ToDate() and Create(). The current rule
 * incorrectly treats 2100 and 2200 as leap years, causing the two-day discrepancy at the upper limit.
 * @todo It is a question what is faster: atomic increment or two-64-bit variables generation for unique id.
 * @todo Provide a monotonic clock for measuring elapsed time. If the system clock moves backward, a negative
 * duration can become a large positive value when converted to uint64_t, as in the logger's wait statistics.
 */
class Timer {
public:
	/**************************
	 * @brief Class for planning a function call in future by timer. Callback and data or only handler can be provided
	 * in constructor.
	 *
	 * @test Yes.
	 *
	 * @todo Make Stop() wait for active callbacks without deadlocking when a callback stops its own timer.
	 * @todo Prevent delayed SIGEV_THREAD notifications from accessing a destroyed Event or a later run of the timer.
	 */
	class Event {
	public:
		class IHandler {
		public:
			FORCE_INLINE IHandler() noexcept = default;

			virtual ~IHandler() = default;

			IHandler(const IHandler&) = delete;
			IHandler(IHandler&&) = delete;
			IHandler& operator=(const IHandler&) = delete;
			IHandler& operator=(IHandler&&) = delete;

			virtual void HandleEvent(const Event& event) = 0;
		};

	private:
		// Counter to generate unique event ids
		static inline std::atomic<int64_t> EVENTS_COUNTER{};

	private:
		std::function<void(int*)> m_callback;
		IHandler* m_handler;
		timer_t m_id{};
		// Callback, this, parameter
		std::tuple<void*, int*, int*> m_data;
		bool m_isRunning{};
		time_t m_timeToCall{};
		time_t m_timeToRepeatCall{};
		bool m_repeat{};
		bool m_instantCall{};
		sigevent m_sev{ 0, 0, 0, 0 };
		itimerspec m_its;
		int64_t m_uid{ EVENTS_COUNTER.fetch_add(1, std::memory_order_relaxed) };

	public:
		/**************************
		 * @brief Construct a new Event object with unique identifier, interrupt if data is nullptr.
		 *
		 * @param callback Function to call.
		 * @param data Parameter for callback function.
		 */
		Event(std::function<void(int*)> callback, int* data);

		/**************************
		 * @brief Construct a new Event object with unique identifier, interrupt if handler is nullptr.
		 *
		 * @param handler Handler object which implements IHandler interface.
		 *
		 * @test Yes.
		 */
		Event(IHandler* handler) noexcept;

		/**************************
		 * @brief Call Stop() function inside if event is running.
		 */
		~Event();

		Event(const Event&) = delete;
		Event(Event&&) = delete;
		Event& operator=(const Event&) = delete;
		Event& operator=(Event&&) = delete;

		/**************************
		 * @return Id of timer event.
		 */
		int64_t GetId() const;

		/**************************
		 * @brief Starts the timer, stopping a previous run first.
		 *
		 * @note Exceptions from the immediate callback are logged before any new timer is created.
		 * Later callbacks run on separate threads and must handle their own exceptions.
		 *
		 * @param timeToCall Delay in seconds before the first scheduled call.
		 * @param timeToRepeatCall Interval in seconds between calls, or zero for a single call.
		 * @param instantCall Invoke the callback synchronously before creating the timer.
		 *
		 * @return True on success, false if setup fails or the immediate callback throws.
		 *
		 * @test Yes.
		 *
		 * @todo Delete the timer if timer_settime() fails after timer_create() succeeds. The destructor only
		 * stops running timers.
		 */
		bool Start(time_t timeToCall, time_t timeToRepeatCall, bool instantCall) noexcept;

		/**************************
		 * @brief Stop event if it's running.
		 *
		 * @note Save event state as active if delete event function was failed.
		 */
		void Stop();

		/**************************
		 * @return Event running state.
		 *
		 * @test Yes.
		 */
		bool IsRunning() const noexcept;

		/**************************
		 * @return Event repeat state.
		 */
		bool IsRepeat() const;

		/**************************
		 * @return Event instant call state.
		 */
		bool IsInstantCall() const;
	};

	/**************************
	 * @brief Structure for containing date in format year-month-day.
	 */
	struct Date {
		uint16_t year;
		uint8_t month;
		uint8_t day;

	public:
		/**************************
		 * @brief Construct a new Date object, empty constructor.
		 *
		 * @param year Date year.
		 * @param month Date month.
		 * @param day Date day.
		 */
		Date(uint16_t year, uint8_t month, uint8_t day);

		FORCE_INLINE Date(const Date&) noexcept = default;
		FORCE_INLINE Date(Date&&) noexcept = default;
		FORCE_INLINE Date& operator=(const Date&) noexcept = default;
		FORCE_INLINE Date& operator=(Date&&) noexcept = default;

		/**************************
		 * @example 2023-12-30
		 *
		 * @test Yes.
		 */
		std::string ToString() const;

		/**************************
		 * @brief Call ToString() inside.
		 */
		operator std::string();

		/**************************
		 * @brief Call ToString() inside.
		 */
		friend std::ostream& operator<<(std::ostream& out, const Date& date);

		/**************************
		 * @brief Call ToString() inside.
		 */
		friend std::string operator+(const std::string& str, const Date& date);

		/**************************
		 * @brief Compare by all fields.
		 *
		 * @test Yes.
		 */
		friend bool operator<(const Timer::Date& first, const Timer::Date& second);

		/**************************
		 * @brief Compare by all fields.
		 *
		 * @test Yes.
		 */
		friend bool operator>(const Timer::Date& first, const Timer::Date& second);

		/**************************
		 * @brief Compare by all fields.
		 *
		 * @test Yes.
		 */
		friend bool operator==(const Timer::Date& first, const Timer::Date& second);

		/**************************
		 * @brief Compare by all fields.
		 *
		 * @test Yes.
		 */
		friend bool operator!=(const Timer::Date& first, const Timer::Date& second);

		/**************************
		 * @brief Compare by all fields.
		 *
		 * @test Yes.
		 */
		friend bool operator>=(const Timer::Date& first, const Timer::Date& second);

		/**************************
		 * @brief Compare by all fields.
		 *
		 * @test Yes.
		 */
		friend bool operator<=(const Timer::Date& first, const Timer::Date& second);
	};

	/**************************
	 * @brief Class for containing particular time duration or difference between two times. Contains nanoseconds and
	 * can be negative.
	 */
	class Duration {
	public:
		enum class Type : int16_t {
			Undefined,
			Nanoseconds,
			Microseconds,
			Milliseconds,
			Seconds,
			Minutes,
			Hours,
			Days,
			Max
		};

	private:
		int64_t m_nanoseconds{};

	public:
		/**************************
		 * @brief Construct a new Duration object, empty constructor.
		 *
		 * @param duration Chrono duration in nanoseconds.
		 */
		Duration(std::chrono::duration<int64_t, std::nano> duration);

		/**************************
		 * @brief Construct a new Duration object, empty constructor.
		 *
		 * @param nanoseconds Duration in nanoseconds.
		 */
		explicit Duration(int64_t nanoseconds);

		/**************************
		 * @brief Construct a new empty Duration object, empty constructor.
		 *
		 * @test Yes.
		 */
		Duration();

		FORCE_INLINE Duration(const Duration&) noexcept = default;
		FORCE_INLINE Duration(Duration&&) noexcept = default;
		FORCE_INLINE Duration& operator=(const Duration&) noexcept = default;
		FORCE_INLINE Duration& operator=(Duration&&) noexcept = default;

		/**************************
		 * @return True if duration nanoseconds is 0.
		 *
		 * @test Yes.
		 */
		bool Empty() const;

		/**************************
		 * @return The total number of whole days in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetDays() const;

		/**************************
		 * @return The total number of whole hours in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetHours() const;

		/**************************
		 * @return The total number of whole minutes in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetMinutes() const;

		/**************************
		 * @return The total number of whole seconds in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetSeconds() const;

		/**************************
		 * @return The total number of whole milliseconds in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetMilliseconds() const;

		/**************************
		 * @return The total number of whole microseconds in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetMicroseconds() const;

		/**************************
		 * @return The total number of whole nanoseconds in duration.
		 *
		 * @test Yes.
		 */
		int64_t GetNanoseconds() const;

		/**************************
		 * @return String interpretation of duration in the specified type.
		 *
		 * @example 108 hours
		 *
		 * @test Yes.
		 */
		std::string ToString(Type type) const;

		/**************************
		 * @brief Call ToString() inside.
		 */
		operator std::string();

		/**************************
		 * @brief Call ToString() inside.
		 */
		friend std::ostream& operator<<(std::ostream& out, Duration duration);

		/**************************
		 * @brief Call ToString() inside.
		 */
		friend std::string operator+(const std::string& str, Duration duration);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend bool operator<(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend bool operator<=(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend bool operator>(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend bool operator>=(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend bool operator==(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 *
		 * @test Yes.
		 */
		friend bool operator!=(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend Duration operator-(Duration first, Duration second);

		/**************************
		 * @brief Compare by nanoseconds counter.
		 *
		 * @test Yes.
		 */
		friend Duration operator+(Duration first, Duration second);

		/**************************
		 * @brief Create particular duration.
		 *
		 * @attention To create empty duration use Duration{} constructor.
		 *
		 * @param days Duration days.
		 * @param hours Duration hours.
		 * @param minutes Duration minutes.
		 * @param seconds Duration seconds.
		 * @param nanoseconds Duration nanoseconds.
		 *
		 * @test Yes.
		 */
		static Duration Create(int64_t days, int64_t hours, int64_t minutes, int64_t seconds, int32_t nanoseconds);

		/**************************
		 * @brief Create a days duration.
		 *
		 * @param days Duration days.
		 *
		 * @test Yes.
		 */
		static Duration CreateDays(int64_t days);

		/**************************
		 * @brief Create a hours duration.
		 *
		 * @param hours Duration hours.
		 *
		 * @test Yes.
		 */
		static Duration CreateHours(int64_t hours);

		/**************************
		 * @brief Create a minutes duration.
		 *
		 * @param minutes Duration minutes.
		 *
		 * @test Yes.
		 */
		static Duration CreateMinutes(int64_t minutes);

		/**************************
		 * @brief Create a seconds duration.
		 *
		 * @param seconds Duration seconds.
		 *
		 * @test Yes.
		 */
		static Duration CreateSeconds(int64_t seconds);

		/**************************
		 * @brief Create a milliseconds duration.
		 *
		 * @param milliseconds Duration milliseconds.
		 *
		 * @test Yes.
		 */
		static Duration CreateMilliseconds(int64_t milliseconds);

		/**************************
		 * @brief Create a microseconds duration.
		 *
		 * @param microseconds Duration microseconds.
		 *
		 * @test Yes.
		 */
		static Duration CreateMicroseconds(int64_t microseconds);

		/**************************
		 * @brief Create a nanoseconds duration.
		 *
		 * @param nanoseconds Duration nanoseconds.
		 *
		 * @test Yes.
		 */
		static Duration CreateNanoseconds(int64_t nanoseconds);

		/**************************
		 * @return String interpretation of Type enum.
		 */
		static std::string_view EnumToString(Type type);
	};

private:
	// Time point of the epoch, which represents an empty timer
	static const std::chrono::system_clock::time_point ZERO_POINT;

private:
	std::chrono::system_clock::time_point m_point;

public:
	/**************************
	 * @brief Construct a new Timer object with current time point, empty constructor.
	 */
	Timer();

	/**************************
	 * @brief Construct a new Timer object with particular time point, empty constructor.
	 *
	 * @param point Set 0 for create empty timer, cannot be negative.
	 */
	Timer(std::chrono::system_clock::time_point point);

	/**************************
	 * @brief Construct a new Timer object with time point from seconds and nanos.
	 *
	 * @param seconds Set both params as 0 for creating empty timer, cannot be negative.
	 * @param nanos Nanosecond component.
	 */
	Timer(int64_t seconds, int64_t nanos);

	FORCE_INLINE Timer(const Timer&) noexcept = default;
	FORCE_INLINE Timer(Timer&&) noexcept = default;
	FORCE_INLINE Timer& operator=(const Timer&) noexcept = default;
	FORCE_INLINE Timer& operator=(Timer&&) noexcept = default;

	/**************************
	 * @brief Refresh time point to current timestamp.
	 */
	void Reset();

	/**************************
	 * @brief Get difference between current time point and timer's time point.
	 *
	 * @return Seconds and 6 sign after dot (microseconds), like 1.234567.
	 */
	double GetTimer() const;

	/**************************
	 * @return Chrono time point.
	 */
	std::chrono::system_clock::time_point GetPoint() const;

	/**************************
	 * @return True if point is zero.
	 */
	bool Empty() const;

	/**************************
	 * @return The total number of whole seconds in timer.
	 */
	int64_t GetSeconds() const;

	/**************************
	 * @return The total number of whole milliseconds in timer.
	 */
	int64_t GetMilliseconds() const;

	/**************************
	 * @return The total number of whole microseconds in timer.
	 */
	int64_t GetMicroseconds() const;

	/**************************
	 * @return The total number of whole nanoseconds in timer.
	 */
	int64_t GetNanoseconds() const;

	/**************************
	 * @return Timer converted to Date format.
	 *
	 * @test Yes.
	 */
	Date ToDate() const;

	/**************************
	 * @example 2023-11-20 21:36:03.492368859
	 *
	 * @test Yes.
	 */
	std::string ToString() const;

	/**************************
	 * @brief Call ToString() inside.
	 */
	operator std::string();

	/**************************
	 * @brief Call ToString() inside.
	 */
	friend std::ostream& operator<<(std::ostream& out, Timer timer);

	/**************************
	 * @brief Call ToString() inside.
	 */
	friend std::string operator+(const std::string& str, Timer timer);

	/**************************
	 * @brief Compare by time point.
	 *
	 * @test Yes.
	 */
	friend bool operator<(Timer first, Timer second);

	/**************************
	 * @brief Compare by time point.
	 *
	 * @test Yes.
	 */
	friend bool operator<=(Timer first, Timer second);

	/**************************
	 * @brief Compare by time point.
	 *
	 * @test Yes.
	 */
	friend bool operator>(Timer first, Timer second);

	/**************************
	 * @brief Compare by time point.
	 *
	 * @test Yes.
	 */
	friend bool operator>=(Timer first, Timer second);

	/**************************
	 * @brief Compare by time point.
	 *
	 * @test Yes.
	 */
	friend bool operator==(Timer first, Timer second);

	/**************************
	 * @brief Compare by time point.
	 *
	 * @test Yes.
	 */
	friend bool operator!=(Timer first, Timer second);

	/**************************
	 * @return Difference between time points.
	 *
	 * @test Yes.
	 */
	friend Duration operator-(Timer first, Timer second);

	/**************************
	 * @return Sum of time point and duration.
	 *
	 * @test Yes.
	 */
	friend Timer operator+(Timer timer, Duration duration);

	/**************************
	 * @return Timer with subtracted duration.
	 *
	 * @test Yes.
	 */
	friend Timer operator-(Timer timer, Duration duration);

	/**************************
	 * @attention If month is wrong, return 0.
	 *
	 * @param month Moth from 1 to 12
	 * @param isLeap True if year is leap.
	 *
	 * @return Number of days in month in particular year, take into leap year.
	 */
	static uint8_t HowMuchDaysInMonth(uint8_t month, bool isLeap);

	/**************************
	 * @attention If month is wrong, return 0.
	 *
	 * @param month Moth from 1 to 12
	 * @param isLeap True if year is leap.
	 *
	 * @return Number of days from start of the year to month include, take into leap year.
	 */
	static uint16_t HowMuchDaysFromStartOfYearTillMonth(uint8_t month, bool isLeap);

	/**************************
	 * @brief Create particular timer.
	 *
	 * @attention To create empty timer use Timer{ 0, 0 } constructor.
	 *
	 * @param year Year, if less than 1970, return empty timer.
	 * @param month Month, if less than 1 or more than 12, return empty timer.
	 * @param day Day, if less than 1 or more than output of HowMuchDaysInMonth(), return empty timer.
	 * @param hour Hour, if more than 24, return empty timer.
	 * @param minute Minute, if more than 60, return empty timer.
	 * @param second Second, if more than 60, return empty timer.
	 * @param nanosecond Nanosecond, if more than 999999999, return empty timer.
	 *
	 * @return Timer object or empty timer if parameters are invalid.
	 *
	 * @test Yes.
	 */
	static Timer Create(
		uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second, uint32_t nanosecond);

	/**************************
	 * @brief Create a Timer from a string in "XXXX.XX.XX.XX.XX.XX.XXXXXXXXX" format, where dot can be any non-digit
	 * separator. XXXX.XX.XX is required part.
	 *
	 * @param dateStr String to parse.
	 *
	 * @return Timer object or empty timer if parsing fails.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE Timer Create(std::string_view dateStr)
	{
		size_t index{};
		size_t size{ dateStr.size() };
		uint32_t nanosecond{};
		uint16_t year{};
		uint8_t month{};
		uint8_t day{};
		uint8_t hour{};
		uint8_t minute{};
		uint8_t second{};

#define TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(value)                                                       \
	while (index < size && std::isdigit(dateStr[index])) {                                                             \
		value = static_cast<decltype(value)>(value * 10) + static_cast<decltype(value)>(dateStr[index++] - '0');       \
	}

#define TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT                                                              \
	if (index < size && !std::isdigit(dateStr[index])) {                                                               \
		++index;                                                                                                       \
	}

		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(year);
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT;
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(month);
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT;
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(day);
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT;
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(hour);
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT;
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(minute);
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT;
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(second);
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT;
		TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO(nanosecond);

#undef TMP_MSAPI_TIMER_CREATE_FROM_STRING_SKIP_NON_DIGIT
#undef TMP_MSAPI_TIMER_CREATE_FROM_STRING_PARSE_DIGIT_TO

		return Create(year, month, day, hour, minute, second, nanosecond);
	}

	/**************************
	 * @return Today timer, with time 00:00:00 UTC+0.
	 */
	static Timer GetToday();

	/**************************
	 * @locking Is not required.
	 *
	 * @return Seconds until the next midnight in UTC+0, rounded up to a whole second.
	 *
	 * @test Yes.
	 */
	static uint32_t GetSecondsToTomorrow() noexcept;

	/**************************
	 * @return Number of milliseconds to tomorrow UTC+0.
	 */
	static uint32_t GetMillisecondsToTomorrow();

	/**************************
	 * @return Number of microseconds to tomorrow UTC+0.
	 */
	static uint64_t GetMicrosecondsToTomorrow();

	/**************************
	 * @return Number of nanoseconds to tomorrow UTC+0.
	 */
	static uint64_t GetNanosecondsToTomorrow();

	/**************************
	 * @return Chrono nanoseconds converted from timespec.
	 */
	static std::chrono::nanoseconds TimespecToDuration(timespec ts);

	/**************************
	 * @return Timespec converted from chrono nanoseconds.
	 */
	static timespec DurationToTimespec(std::chrono::nanoseconds duration);

	/**************************
	 * @return Chrono time point converted from timespec.
	 */
	static std::chrono::time_point<std::chrono::system_clock, std::chrono::nanoseconds> TimespecToTimePoint(
		timespec ts);

	/**************************
	 * @return Timespec converted from chrono time point.
	 */
	static timespec TimePointToTimespec(
		std::chrono::time_point<std::chrono::system_clock, std::chrono::nanoseconds> tp);

	/**************************
	 * @return Chrono microseconds converted from timeval.
	 */
	static std::chrono::microseconds TimevalToDuration(timeval tv);
};

} // namespace MSAPI

namespace std {

/**************************
 * @brief Formats a Timer as YYYY-MM-DD HH:MM:SS.NNNNNNNNN.
 *
 * @concurrency No.
 */
template <> struct formatter<MSAPI::Timer> {
	/**************************
	 * @brief Accepts only the default timestamp format.
	 *
	 * @param ctx Format specification.
	 *
	 * @return The first unconsumed character.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] constexpr auto parse(std::format_parse_context& ctx) noexcept { return ctx.begin(); }

	/**************************
	 * @brief Writes the timestamp directly to the output iterator.
	 *
	 * @tparam FormatContext Output context type.
	 *
	 * @param timer Timestamp to format.
	 * @param ctx Output context.
	 *
	 * @return The iterator past the timestamp.
	 *
	 * @test Yes.
	 */
	template <typename FormatContext>
	FORCE_INLINE [[nodiscard]] auto format(const MSAPI::Timer& timer, FormatContext& ctx) const
	{
		const auto date{ timer.ToDate() };
		const std::chrono::hh_mm_ss timeOfDay{ std::chrono::nanoseconds{ timer.GetNanoseconds() }
			% std::chrono::days{ 1 } };
		return std::format_to(ctx.out(), "{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:09}", date.year, date.month, date.day,
			timeOfDay.hours().count(), timeOfDay.minutes().count(), timeOfDay.seconds().count(),
			timeOfDay.subseconds().count());
	}
};

template <> struct hash<MSAPI::Timer::Date> {
	constexpr size_t operator()(const MSAPI::Timer::Date d) const noexcept
	{
		uint64_t packed{ (static_cast<uint64_t>(d.year) << 8) | (static_cast<uint64_t>(d.month) << 8)
			| static_cast<uint64_t>(d.day) };

		packed ^= packed >> 30;
		packed *= 0xbf58476d1ce4e5b9ULL;
		packed ^= packed >> 27;
		packed *= 0x94d049bb133111ebULL;
		packed ^= packed >> 31;

		return packed;
	}
};

template <typename T, typename S>
	requires(std::is_same_v<T, MSAPI::Timer::Date> && (std::is_integral_v<S> || std::is_floating_point_v<S>))
	|| (std::is_same_v<S, MSAPI::Timer::Date> && (std::is_integral_v<T> || std::is_floating_point_v<T>))
struct hash<std::pair<T, S>> {
	constexpr size_t operator()(const std::pair<T, S> p) const noexcept
	{
		size_t seed{ std::hash<T>()(p.first) };
		const size_t valueHash{ std::hash<S>()(p.second) };
		seed ^= valueHash + 0x9e3779b9U + (seed << 6) + (seed >> 2);
		return seed;
	}
};

} // namespace std

#endif // MSAPI_TIME_H