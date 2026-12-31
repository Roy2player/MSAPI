/**************************
 * @file        helper.inl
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
 *
 * @brief Common helper functions.
 *
 * @todo Add function to build path from multiple components with proper validation and separators.
 */

#ifndef MSAPI_HELPER_INL
#define MSAPI_HELPER_INL

#include "log.inl"
#include "macros.inl"
#include "meta.inl"
#include <arpa/inet.h>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <netdb.h>
#include <optional>
#include <regex>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <unistd.h>
#include <vector>

namespace MSAPI {

namespace Helper {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Supplies the default absolute tolerance for floating-point comparisons.
 *
 * @tparam T Floating-point type.
 *
 * @concurrency No.
 */
template <std::floating_point T> struct Epsilon { };

template <> struct Epsilon<float> {
	// Default tolerance for comparisons of float values.
	static inline constexpr float value{ 1.0E-6f };
};

template <> struct Epsilon<double> {
	// Default tolerance for comparisons of double values.
	static inline constexpr double value{ 1.0E-10 };
};

template <> struct Epsilon<long double> {
	// Default tolerance for comparisons of long double values.
	static inline constexpr long double value{ 1.0E-20L };
};

// Matching policies for ContainsStr.
inline constexpr bool caseSensitive{ true };
inline constexpr bool caseInsensitive{};

/**************************
 * @brief Checks whether the input matches the supported email address pattern.
 *
 * @param email Address to check.
 *
 * @locking Is not required.
 *
 * @return True if the address matches the pattern, false otherwise.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] bool ValidateEmail(std::string_view email);

/**************************
 * @brief Checks the syntax of an IPv4 address.
 *
 * @param ip Null-terminated address to check.
 *
 * @locking Is not required.
 *
 * @return True if the address is valid, false otherwise.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] bool ValidateIpv4(const char* ip) noexcept;

/**************************
 * @brief Checks the syntax of an IPv6 address.
 *
 * @param ip Null-terminated address to check.
 *
 * @locking Is not required.
 *
 * @return True if the address is valid, false otherwise.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] bool ValidateIpv6(const char* ip) noexcept;

/**************************
 * @brief Reads the executable directory, including its trailing slash, and clears the output on failure.
 *
 * @param path Output buffer whose initial size limits the number of bytes read.
 *
 * @locking Is not required.
 *
 * @todo Add an overload for static strings.
 */
FORCE_INLINE void GetExecutableDir(std::string& path);

/**************************
 * @brief Resolves a domain name to its first IP address.
 *
 * @param domain Null-terminated domain name.
 *
 * @locking Is not required.
 *
 * @return Address text in a fixed-size string, or an empty string if lookup fails.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] std::string DomainToIp(const char* domain);

/**************************
 * @brief Splits a string at the specified delimiter and inserts the pieces into the destination.
 *
 * @param container Destination for the pieces.
 * @param str Input string.
 * @param symbol Delimiter.
 *
 * @locking Is not required.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE void Separating(std::vector<std::string>& container, const std::string& str, char symbol);

/**************************
 * @brief Splits a string at the specified delimiter and inserts the pieces into the destination.
 *
 * @param container Destination for the pieces.
 * @param str Input string.
 * @param symbol Delimiter.
 *
 * @locking Is not required.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE void Separating(std::set<std::string>& container, const std::string& str, char symbol);

/**************************
 * @brief Compares strings for equality ignoring ASCII letter case, without allocating or modifying the strings.
 * Non-ASCII bytes compare exactly.
 *
 * @param lhs First string.
 * @param rhs Second string.
 *
 * @locking Is not required.
 *
 * @return True if the strings are equal ignoring ASCII letter case, false otherwise.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] bool EqualIgnoreCase(std::string_view lhs, std::string_view rhs) noexcept;

/**************************
 * @brief Removes leading and trailing spaces and horizontal tabs from a string view without allocating or modifying
 * the underlying string. Preserves other whitespace characters.
 *
 * @param text String view to trim.
 *
 * @locking Is not required.
 *
 * @return Trimmed view into the original string, whose storage must remain valid while the view is used.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] std::string_view Trim(std::string_view text) noexcept;

/**************************
 * @brief Matches a complete comma-separated string ignoring ASCII letter case, without allocating or modifying input.
 * Trims spaces and horizontal tabs around each candidate string. Does not interpret quotes or escapes.
 *
 * @param text Comma-separated strings.
 * @param string String to find, without surrounding spaces or horizontal tabs.
 *
 * @locking Is not required.
 *
 * @return True if a matching string is found, false otherwise.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] bool ContainsCommaSeparatedStringIgnoreCase(
	std::string_view text, std::string_view string) noexcept;

/**************************
 * @brief Searches a string for a substring.
 *
 * @tparam CaseSensitive Whether the comparison distinguishes letter case.
 *
 * @param base String to search.
 * @param sub Substring to find.
 *
 * @locking Is not required.
 *
 * @return True if base contains sub, false otherwise.
 *
 * @todo Add tests coverage.
 */
template <bool CaseSensitive>
FORCE_INLINE [[nodiscard]] bool ContainsStr(const std::string& base, const std::string& sub) noexcept;

/**************************
 * @brief Parses a hexadecimal integer without regard to letter case.
 *
 * @param str Hexadecimal digits.
 *
 * @locking Is not required.
 *
 * @return The integer value, or std::nullopt for empty input or an invalid digit.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] std::optional<int> HexStrToDecimal(const std::string& str) noexcept;

/**************************
 * @brief Combines whole units and billionths into one value.
 *
 * @param units Whole units.
 * @param nano Fractional part in billionths.
 *
 * @locking Is not required.
 *
 * @return The combined value.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] double ToDouble(int64_t units, int32_t nano) noexcept;

/**************************
 * @brief Rounds a value in billionths to the decimal precision of the tick.
 *
 * @note Round(129999999, 0.01) returns 130000000.
 *
 * @param nano Value in billionths.
 * @param tick Tick size in whole units.
 *
 * @locking Is not required.
 *
 * @return Rounded value in billionths.
 *
 * @test Yes.
 *
 * @todo Define behavior for zero nano or tick.
 */
FORCE_INLINE [[nodiscard]] int32_t Round(int32_t nano, double tick) noexcept;

/**************************
 * @brief Rounds a price down to the decimal precision of the tick.
 *
 * @note Round(100.001911, 0.001) returns 100.001.
 *
 * @param price Price to round.
 * @param tick Tick size.
 *
 * @locking Is not required.
 *
 * @return Rounded price.
 *
 * @test Yes.
 *
 * @todo Define behavior for zero price or tick.
 */
FORCE_INLINE [[nodiscard]] double Round(double price, double tick) noexcept;

/**************************
 * @brief Replaces all occurrences of a character in place.
 *
 * @param str String to modify.
 * @param from Character to find.
 * @param to Replacement character.
 *
 * @locking Is not required.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE void Replace(std::string& str, char from, char to) noexcept;

/**************************
 * @brief Compares two floating-point values using an absolute tolerance.
 *
 * @tparam T Floating point type.
 * @tparam Eps Comparison tolerance selected from T by default.
 *
 * @param first Left argument.
 * @param second Right argument.
 *
 * @locking Is not required.
 *
 * @return Zero for differences smaller than Eps, otherwise 1 if first is greater and -1 if it is smaller.
 *
 * @test Yes.
 */
template <std::floating_point T, T Eps = Epsilon<T>::value>
FORCE_INLINE [[nodiscard]] int CompareFloats(T first, T second) noexcept;

/**************************
 * @brief Compares two floating-point values using an absolute tolerance.
 *
 * @tparam T Floating point type.
 * @tparam Eps Comparison tolerance selected from T by default.
 *
 * @param first Left argument.
 * @param second Right argument.
 *
 * @locking Is not required.
 *
 * @return True if second exceeds first by more than Eps, false otherwise.
 *
 * @test Yes.
 *
 * @todo Use a predicate name.
 */
template <std::floating_point T, T Eps = Epsilon<T>::value>
FORCE_INLINE [[nodiscard]] bool FloatLess(T first, T second) noexcept;

/**************************
 * @brief Compares two floating-point values using an absolute tolerance.
 *
 * @tparam T Floating point type.
 * @tparam Eps Comparison tolerance selected from T by default.
 *
 * @param first Left argument.
 * @param second Right argument.
 *
 * @locking Is not required.
 *
 * @return True if first exceeds second by more than Eps, false otherwise.
 *
 * @test Yes.
 *
 * @todo Use a predicate name.
 */
template <std::floating_point T, T Eps = Epsilon<T>::value>
FORCE_INLINE [[nodiscard]] bool FloatGreater(T first, T second) noexcept;

/**************************
 * @brief Compares two floating-point values using an absolute tolerance.
 *
 * @tparam T Floating point type.
 * @tparam Eps Comparison tolerance selected from T by default.
 *
 * @param first Left argument.
 * @param second Right argument.
 *
 * @locking Is not required.
 *
 * @return True if the absolute difference is smaller than Eps, false otherwise.
 *
 * @test Yes.
 */
template <std::floating_point T, T Eps = Epsilon<T>::value>
FORCE_INLINE [[nodiscard]] bool FloatEqual(T first, T second) noexcept;

/**************************
 * @brief Rounds a value up to a specified number of decimal places.
 *
 * @note RoundUp(0.002029, 2) returns 0.01.
 *
 * @param value Value to round.
 * @param accuracy Number of decimal places.
 *
 * @locking Is not required.
 *
 * @return Rounded value.
 *
 * @test Yes.
 *
 * @todo Review behavior for zero accuracy.
 */
FORCE_INLINE [[nodiscard]] double RoundUp(double value, size_t accuracy) noexcept;

/**************************
 * @brief Rounds a value down to a specified number of decimal places.
 *
 * @note RoundDown(0.449999, 2) returns 0.44.
 *
 * @param value Value to round.
 * @param accuracy Number of decimal places.
 *
 * @locking Is not required.
 *
 * @return Rounded value.
 *
 * @test Yes.
 *
 * @todo Review behavior for zero accuracy.
 */
FORCE_INLINE [[nodiscard]] double RoundDown(double value, size_t accuracy) noexcept;

/**************************
 * @brief Compares a point with the line through two reference points.
 *
 * @param x1 First reference point's x coordinate.
 * @param y1 First reference point's y coordinate.
 * @param x2 Second reference point's x coordinate.
 * @param y2 Second reference point's y coordinate.
 * @param x3 Query point's x coordinate.
 * @param y3 Query point's y coordinate.
 *
 * @locking Is not required.
 *
 * @return Zero on the line, 1 above, -1 below, or -2 for a horizontal or vertical line.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] int WhereIsPoint(double x1, double y1, double x2, double y2, double x3, double y3) noexcept;

/**************************
 * @brief Converts a UTF-8 string to a wide string.
 *
 * @attention Does not validate several invalid UTF-8 forms (overlong encodings, surrogate code points U+D800–U+DFFF,
 * and 4-byte lead bytes 0xF5–0xF7 producing code points > U+10FFFF).
 *
 * @param cstr Null-terminated UTF-8 input or nullptr.
 *
 * @locking Is not required.
 *
 * @return Wide string, or an empty string for null input or a detected encoding error.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] std::wstring StringToWstring(const char* cstr);

/**************************
 * @brief Encodes a wide string as UTF-8.
 *
 * @param wcstr Null-terminated wide input or nullptr.
 *
 * @locking Is not required.
 *
 * @return UTF-8 string, or an empty string for null input or an out-of-range code point.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] std::string WstringToString(const wchar_t* wcstr);

/**************************
 * @brief Converts UTF-8 bytes to wide characters and back to UTF-8.
 *
 * @param cstr Octal-escaped UTF-8 sequence.
 *
 * @locking Is not required.
 *
 * @return Normalized string.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] std::string NormalizeOctalEscapedUtf8(const char* cstr);

/**************************
 * @brief Computes the decimal exponent of an integer's magnitude.
 *
 * @tparam T Integral type.
 *
 * @param value Input integer.
 *
 * @locking Is not required.
 *
 * @return The number of decimal digits minus one, or zero for zero.
 *
 * @test Yes.
 */
template <typename T>
	requires std::is_integral_v<T>
FORCE_INLINE [[nodiscard]] T Exponent10Of(T value) noexcept;

/**************************
 * @brief Encodes bytes as Base64.
 *
 * @tparam T Type of the data elements.
 *
 * @param data Span of data to encode.
 * @param buffer Span for storing the encoded string. Must have a size of at least (data.size() + 2) / 3 * 4.
 *
 * @locking Is not required.
 *
 * @return View of the encoded bytes in buffer, or an empty view if space is insufficient.
 *
 * @test Yes.
 */
template <typename T>
	requires(sizeof(T) == 1 && std::is_integral_v<T>)
FORCE_INLINE [[nodiscard]] std::string_view Base64Encode(std::span<T> data, std::span<char> buffer) noexcept;

/**************************
 * @brief Decodes a Base64 string.
 *
 * @attention String to decode must be a multiple of 4 in size and buffer must have a size of at least data.size() / 4 *
 * 3 - padding, where padding is the number of '=' characters at the end of the string. Padding positions must be
 * correct.
 *
 * @tparam T Type of the data elements.
 *
 * @param data Base64 encoded string.
 * @param buffer Span for storing the decoded data.
 *
 * @locking Is not required.
 *
 * @return Span of decoded bytes in buffer, or an empty span on failure.
 *
 * @test Yes.
 */
template <typename T>
	requires(sizeof(T) == 1 && std::is_integral_v<T>)
FORCE_INLINE [[nodiscard]] std::span<const T> Base64Decode(std::string_view data, std::span<char> buffer) noexcept;

/**************************
 * @brief Computes the 32-bit string hash used for event identifiers.
 *
 * @param str Bytes to hash.
 *
 * @locking Is not required.
 *
 * @return The unsigned 32-bit hash.
 *
 * @todo Add tests coverage.
 */
FORCE_INLINE [[nodiscard]] constexpr uint32_t StringHash32Uint(std::string_view str) noexcept;

/**************************
 * @brief Computes the 64-bit FNV-1a hash (RFC 9923) of a string view.
 *
 * @note This non-cryptographic hash is stable across builds for identical bytes. Different inputs can collide.
 *
 * @param str Bytes to hash, including any embedded nulls.
 *
 * @locking Is not required.
 *
 * @return The unsigned 64-bit hash of the supplied bytes.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] constexpr uint64_t StringHash64Uint(std::string_view str) noexcept;

} // namespace Helper

} // namespace MSAPI

// BasicSString::Hash needs the StringHash64Uint declaration above. GetStringIp needs the SString alias below.
#include "basicSString.inl"

namespace MSAPI {

namespace Helper {

/**************************
 * @brief Converts an IPv4 address to dotted decimal notation.
 *
 * @tparam Capacity Output capacity, including space for a null terminator.
 *
 * @param addr IPv4 address in network byte order.
 * @param ipv4 Destination for the address text.
 *
 * @locking Is not required.
 *
 * @return True on success, false otherwise.
 *
 * @test Yes.
 */
template <size_t Capacity>
	requires(Capacity >= 16)
FORCE_INLINE [[nodiscard]] bool GetStringIp(in_addr addr, SString<Capacity>& ipv4) noexcept;

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
Free
---------------------------------------------------------------------------------*/

FORCE_INLINE [[nodiscard]] bool ValidateEmail(const std::string_view email)
{
	return std::regex_match(email.begin(), email.end(),
		std::regex{ R"(^[a-zA-Z0-9]+([.-]?[a-zA-Z0-9]+)*@[a-zA-Z0-9]+([.-]?[a-zA-Z0-9]+)*\.[a-zA-Z]{2,}$)" });
}

FORCE_INLINE [[nodiscard]] bool ValidateIpv4(const char* const ip) noexcept
{
	sockaddr_in sa;
	return inet_pton(AF_INET, ip, &sa.sin_addr) == 1;
}

FORCE_INLINE [[nodiscard]] bool ValidateIpv6(const char* const ip) noexcept
{
	sockaddr_in6 sa;
	return inet_pton(AF_INET6, ip, &sa.sin6_addr.s6_addr) == 1;
}

FORCE_INLINE void GetExecutableDir(std::string& path)
{
	const auto result{ readlink("/proc/self/exe", path.data(), path.size()) };
	if (result != -1) [[likely]] {
		path.resize(UINT64(result));

		const auto lastSlash{ path.find_last_of('/') };
		if (lastSlash != std::string::npos) {
			path = path.substr(0, lastSlash + 1);
		}
		else {
			path.clear();
		}

		return;
	}

	const auto error{ errno };
	LOG_ERROR("Cannot read link of self process. Error №{}: {}", error, std::strerror(error));
}

FORCE_INLINE [[nodiscard]] std::string DomainToIp(const char* const domain)
{
	hostent* ptr{ gethostbyname(domain) };
	if (ptr == nullptr) {
		LOG_ERROR("gethostbyname returned nullptr");
		return "";
	}

	std::string destIp;
	destIp.resize(INET6_ADDRSTRLEN);

	inet_ntop(ptr->h_addrtype, ptr->h_addr, destIp.data(), INET6_ADDRSTRLEN);
	return destIp;
}

FORCE_INLINE void Separating(std::vector<std::string>& container, const std::string& str, const char symbol)
{
	std::string property;
	for (size_t index{}; index < str.size(); ++index) {
		if (str[index] == symbol && !property.empty()) {
			container.push_back(property);
			property.erase();
			continue;
		}
		property += str[index];
	}
	if (!property.empty()) {
		container.push_back(property);
	}
}

FORCE_INLINE void Separating(std::set<std::string>& container, const std::string& str, const char symbol)
{
	std::string property;
	for (size_t index{}; index < str.size(); ++index) {
		if (str[index] == symbol && !property.empty()) {
			container.insert(property);
			property.erase();
			continue;
		}
		property += str[index];
	}
	if (!property.empty()) {
		container.insert(property);
	}
}

FORCE_INLINE [[nodiscard]] bool EqualIgnoreCase(const std::string_view lhs, const std::string_view rhs) noexcept
{
	if (lhs.size() != rhs.size()) {
		return false;
	}

	for (size_t index{}; index < lhs.size(); ++index) {
		const auto lower{ [](const char ch) noexcept { return ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch; } };
		if (lower(lhs[index]) != lower(rhs[index])) {
			return false;
		}
	}

	return true;
}

FORCE_INLINE [[nodiscard]] std::string_view Trim(std::string_view text) noexcept
{
	while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) {
		text.remove_prefix(1);
	}

	while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) {
		text.remove_suffix(1);
	}

	return text;
}

FORCE_INLINE [[nodiscard]] bool ContainsCommaSeparatedStringIgnoreCase(
	std::string_view text, const std::string_view string) noexcept
{
	while (!text.empty()) {
		const auto comma{ text.find(',') };
		if (EqualIgnoreCase(Trim(text.substr(0, comma)), string)) {
			return true;
		}

		if (comma == std::string_view::npos) {
			break;
		}

		text.remove_prefix(comma + 1);
	}

	return false;
}

template <bool CaseSensitive>
FORCE_INLINE [[nodiscard]] bool ContainsStr(const std::string& base, const std::string& sub) noexcept
{
	size_t index{};
	const auto size{ sub.size() };
	for (const auto& symbol : base) {
		if constexpr (CaseSensitive) {
			if (symbol == sub[index]) {
				if (++index == size) {
					return true;
				}
				continue;
			}
			index = 0;
		}
		else {
			if (std::tolower(symbol) == std::tolower(sub[index])) {
				if (++index == size) {
					return true;
				}
				continue;
			}
			index = 0;
		}
	}
	return false;
}

FORCE_INLINE [[nodiscard]] std::optional<int> HexStrToDecimal(const std::string& str) noexcept
{
	if (str.empty()) {
		return {};
	}

	int out{};
	int index{ static_cast<int>(str.size()) - 1 };
	for (const auto& symbol : str) {
		const int32_t multiplier{ static_cast<int32_t>(std::pow(16, index)) };
		switch (std::tolower(symbol)) {
		case '0':
			break;
		case '1':
			out += multiplier;
			break;
		case '2':
			out += 2 * multiplier;
			break;
		case '3':
			out += 3 * multiplier;
			break;
		case '4':
			out += 4 * multiplier;
			break;
		case '5':
			out += 5 * multiplier;
			break;
		case '6':
			out += 6 * multiplier;
			break;
		case '7':
			out += 7 * multiplier;
			break;
		case '8':
			out += 8 * multiplier;
			break;
		case '9':
			out += 9 * multiplier;
			break;
		case 'a':
		case 'A':
			out += 10 * multiplier;
			break;
		case 'b':
		case 'B':
			out += 11 * multiplier;
			break;
		case 'c':
		case 'C':
			out += 12 * multiplier;
			break;
		case 'd':
		case 'D':
			out += 13 * multiplier;
			break;
		case 'e':
		case 'E':
			out += 14 * multiplier;
			break;
		case 'f':
		case 'F':
			out += 15 * multiplier;
			break;
		default:
			return {};
			break;
		}
		--index;
	}
	return out;
}

FORCE_INLINE [[nodiscard]] double ToDouble(const int64_t units, const int32_t nano) noexcept
{
	return static_cast<double>(units) + static_cast<double>(nano) / 1000000000;
}

FORCE_INLINE [[nodiscard]] int32_t Round(const int32_t nano, double tick) noexcept
{
	double tickPow{};
	while (FloatGreater(tick, floor(tick))) {
		tick *= 10;
		++tickPow;
	}
	const int32_t baseDegree{ 1000000000 / static_cast<int32_t>(std::pow(10, tickPow + 1)) };
	return static_cast<int32_t>(round(static_cast<double>(nano / baseDegree) / 10)) * baseDegree * 10;
}

FORCE_INLINE [[nodiscard]] double Round(double price, double tick) noexcept
{
	const double save{ price };
	int tickPow{};

	while (FloatGreater(tick, floor(tick))) {
		tick *= 10;
		++tickPow;
	}

	const auto multiplier{ std::pow(10, tickPow) };
	price *= multiplier;
	price = round(price);
	price /= multiplier;

	size_t index{};
	while (FloatGreater(price, save)) {
		price *= multiplier;
		++index;
		price = price - static_cast<double>(index);
		price = round(price);
		price /= multiplier;
	}

	return price;
}

FORCE_INLINE void Replace(std::string& str, const char from, const char to) noexcept
{
	for (size_t index{}; index < str.size(); ++index) {
		if (str[index] == from) {
			str[index] = to;
		}
	}
}

template <std::floating_point T, T Eps>
FORCE_INLINE [[nodiscard]] int CompareFloats(const T first, const T second) noexcept
{
	return (std::abs(first - second) >= Eps) * ((first > second) - (first < second));
}

template <std::floating_point T, T Eps>
FORCE_INLINE [[nodiscard]] bool FloatLess(const T first, const T second) noexcept
{
	return second - first > Eps;
}

template <std::floating_point T, T Eps>
FORCE_INLINE [[nodiscard]] bool FloatGreater(const T first, const T second) noexcept
{
	return first - second > Eps;
}

template <std::floating_point T, T Eps>
FORCE_INLINE [[nodiscard]] bool FloatEqual(const T first, const T second) noexcept
{
	return std::abs(first - second) < Eps;
}

FORCE_INLINE [[nodiscard]] double RoundUp(double value, const size_t accuracy) noexcept
{
	const auto multiplier{ pow(10, static_cast<double>(accuracy)) };
	value *= multiplier;
	return ceil(value) / multiplier;
}

FORCE_INLINE [[nodiscard]] double RoundDown(double value, const size_t accuracy) noexcept
{
	const auto multiplier{ pow(10, static_cast<double>(accuracy)) };
	value *= multiplier;
	return floor(value) / multiplier;
}

FORCE_INLINE [[nodiscard]] int WhereIsPoint(
	const double x1, const double y1, const double x2, const double y2, const double x3, const double y3) noexcept
{
	if (FloatEqual(x1, x2) || FloatEqual(y1, y2)) {
		return -2;
	}

	const int temp{ CompareFloats((x3 - x1) / (x2 - x1), (y3 - y1) / (y2 - y1)) };
	if (CompareFloats(y1, y2) == temp) {
		return 1;
	}
	return temp == 0 ? 0 : -1;
}

FORCE_INLINE [[nodiscard]] std::wstring StringToWstring(const char* const cstr)
{
	if (!cstr || *cstr == '\0') {
		return {};
	}

	std::wstring result;
	result.reserve(std::strlen(cstr));

	const auto* ptr{ reinterpret_cast<const unsigned char*>(cstr) };
	while (*ptr != 0) {
		uint32_t codePoint{};
		unsigned char ch{ *ptr };
		uint32_t extraBytes{};

		if (ch < 0x80) {
			codePoint = ch;
			extraBytes = 0;
		}
		else if ((ch & 0xE0) == 0xC0) {
			codePoint = static_cast<uint32_t>(ch & 0x1F);
			extraBytes = 1;
		}
		else if ((ch & 0xF0) == 0xE0) {
			codePoint = static_cast<uint32_t>(ch & 0x0F);
			extraBytes = 2;
		}
		else if ((ch & 0xF8) == 0xF0) {
			codePoint = static_cast<uint32_t>(ch & 0x07);
			extraBytes = 3;
		}
		else {
			LOG_WARNING("Invalid UTF-8 lead byte in input: {}", cstr);
			return {};
		}

		++ptr;
		for (uint32_t index{}; index < extraBytes; ++index) {
			unsigned char next{ *ptr };
			if ((next & 0xC0) != 0x80) {
				LOG_WARNING("Invalid UTF-8 continuation byte in input: {}", cstr);
				return {};
			}
			codePoint = codePoint << 6 | static_cast<uint32_t>(next & 0x3F);
			++ptr;
		}

		result.push_back(static_cast<wchar_t>(codePoint));
	}

	return result;
}

FORCE_INLINE [[nodiscard]] std::string WstringToString(const wchar_t* const wcstr)
{
	if (!wcstr || *wcstr == L'\0') {
		return {};
	}

	std::string result;
	const wchar_t* ptr{ wcstr };

	while (*ptr != L'\0') {
		uint32_t codePoint{ static_cast<uint32_t>(*ptr++) };

		if (codePoint <= 0x7F) {
			result.push_back(static_cast<char>(codePoint));
		}
		else if (codePoint <= 0x7FF) {
			result.push_back(static_cast<char>((codePoint >> 6) | 0xC0));
			result.push_back(static_cast<char>((codePoint & 0x3F) | 0x80));
		}
		else if (codePoint <= 0xFFFF) {
			result.push_back(static_cast<char>((codePoint >> 12) | 0xE0));
			result.push_back(static_cast<char>(((codePoint >> 6) & 0x3F) | 0x80));
			result.push_back(static_cast<char>((codePoint & 0x3F) | 0x80));
		}
		else if (codePoint <= 0x10FFFF) {
			result.push_back(static_cast<char>((codePoint >> 18) | 0xF0));
			result.push_back(static_cast<char>(((codePoint >> 12) & 0x3F) | 0x80));
			result.push_back(static_cast<char>(((codePoint >> 6) & 0x3F) | 0x80));
			result.push_back(static_cast<char>((codePoint & 0x3F) | 0x80));
		}
		else {
			LOG_WARNING("Invalid Unicode code point in WstringToString");
			return {};
		}
	}

	return result;
}

FORCE_INLINE [[nodiscard]] std::string NormalizeOctalEscapedUtf8(const char* const cstr)
{
	return WstringToString(StringToWstring(cstr).c_str());
}

template <typename T>
	requires std::is_integral_v<T>
FORCE_INLINE [[nodiscard]] T Exponent10Of(T value) noexcept
{
	if (value == 0) {
		return 0;
	}

	T tmp{};
	if constexpr (std::is_signed_v<T>) {
		if (value < 0) {
			value = -value;
		}
	}

	while (value >= 10) {
		value /= 10;
		++tmp;
	}

	return tmp;
}

template <typename T>
	requires(sizeof(T) == 1 && std::is_integral_v<T>)
FORCE_INLINE [[nodiscard]] std::string_view Base64Encode(const std::span<T> data, const std::span<char> buffer) noexcept
{
	static const char B64_ALPHABET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

	if (const auto required{ (data.size() + 2) / 3 * 4 }; buffer.size() < required) [[unlikely]] {
		LOG_WARNING(
			"Buffer size is insufficient for Base64 encoding. Required: {}, Provided: {}", required, buffer.size());
		return {};
	}

	size_t bufferIndex{};
	for (size_t index{}; index < data.size(); index += 3) {
		uint32_t triple{};
		const auto rem{ data.size() - index };

		// Prevent potential sign extension by casting to uint8_t before shifting
		triple |= static_cast<uint32_t>(static_cast<uint8_t>(data[index])) << 16;
		if (rem > 1) {
			triple |= static_cast<uint32_t>(static_cast<uint8_t>(data[index + 1])) << 8;
		}
		if (rem > 2) {
			triple |= static_cast<uint32_t>(static_cast<uint8_t>(data[index + 2]));
		}

		buffer[bufferIndex++] = B64_ALPHABET[(triple >> 18) & 0x3F];
		buffer[bufferIndex++] = B64_ALPHABET[(triple >> 12) & 0x3F];

		if (rem > 1) {
			buffer[bufferIndex++] = B64_ALPHABET[(triple >> 6) & 0x3F];
		}
		else {
			buffer[bufferIndex++] = '=';
		}

		if (rem > 2) {
			buffer[bufferIndex++] = B64_ALPHABET[triple & 0x3F];
		}
		else {
			buffer[bufferIndex++] = '=';
		}
	}

	return std::string_view{ buffer.data(), bufferIndex };
}

template <typename T>
	requires(sizeof(T) == 1 && std::is_integral_v<T>)
FORCE_INLINE [[nodiscard]] std::span<const T> Base64Decode(
	const std::string_view data, const std::span<char> buffer) noexcept
{
	static const int8_t B64_LUT[256] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, -1, -1, 63,
		52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
		13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1, -1, 26, 27, 28, 29, 30, 31, 32, 33, 34,
		35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

	if (data.empty()) [[unlikely]] {
		return {};
	}

	const auto size{ data.size() };
	if (size % 4 != 0) [[unlikely]] {
		LOG_WARNING("Invalid Base64 size {}", size);
		return {};
	}

	const auto firstPadding{ (data[size - 2] == '=' ? 1 : 0) };
	const auto secondPadding{ (data[size - 1] == '=' ? 1 : 0) };
	if (firstPadding && !secondPadding) [[unlikely]] {
		LOG_WARNING("Invalid Base64 padding pattern in input: {}", data);
		return {};
	}

	if (const auto required{ size / 4 * 3 - static_cast<size_t>(firstPadding) - static_cast<size_t>(secondPadding) };
		buffer.size() < required) [[unlikely]] {
		LOG_WARNING(
			"Buffer size is insufficient for Base64 decoding. Required: {}, Provided: {}", required, buffer.size());
		return {};
	}

	size_t bufferIndex{};
	const size_t lastIndex{ size - 4 };

	for (size_t index{}; index < lastIndex; index += 4) {
		const auto v1{ B64_LUT[static_cast<uint8_t>(data[index])] };
		const auto v2{ B64_LUT[static_cast<uint8_t>(data[index + 1])] };
		const auto v3{ B64_LUT[static_cast<uint8_t>(data[index + 2])] };
		const auto v4{ B64_LUT[static_cast<uint8_t>(data[index + 3])] };
		if (v1 < 0 || v2 < 0 || v3 < 0 || v4 < 0) [[unlikely]] {
			LOG_WARNING("Invalid Base64 character in input: {}", data);
			return {};
		}

		const uint32_t triple{ (static_cast<uint32_t>(v1) << 18) | (static_cast<uint32_t>(v2) << 12)
			| (static_cast<uint32_t>(v3) << 6) | static_cast<uint32_t>(v4) };

		buffer[bufferIndex++] = static_cast<char>((triple >> 16) & 0xFF);
		buffer[bufferIndex++] = static_cast<char>((triple >> 8) & 0xFF);
		buffer[bufferIndex++] = static_cast<char>(triple & 0xFF);
	}

	const auto v1{ B64_LUT[static_cast<uint8_t>(data[lastIndex])] };
	const auto v2{ B64_LUT[static_cast<uint8_t>(data[lastIndex + 1])] };
	const auto v3{ B64_LUT[static_cast<uint8_t>(data[lastIndex + 2])] };
	const auto v4{ B64_LUT[static_cast<uint8_t>(data[lastIndex + 3])] };
	if (v1 < 0 || v2 < 0) [[unlikely]] {
		LOG_WARNING("Invalid Base64 character in input: {}", data);
		return {};
	}

	const uint32_t triple{ (static_cast<uint32_t>(v1) << 18) | (static_cast<uint32_t>(v2) << 12)
		| ((firstPadding ? 0 : static_cast<uint32_t>(v3)) << 6) | (secondPadding ? 0 : static_cast<uint32_t>(v4)) };

	buffer[bufferIndex++] = static_cast<char>((triple >> 16) & 0xFF);
	if (!firstPadding) {
		buffer[bufferIndex++] = static_cast<char>((triple >> 8) & 0xFF);
		if (!secondPadding) {
			buffer[bufferIndex++] = static_cast<char>(triple & 0xFF);
		}
	}

	return { reinterpret_cast<const T*>(buffer.data()), bufferIndex };
}

FORCE_INLINE [[nodiscard]] constexpr uint32_t StringHash32Uint(const std::string_view str) noexcept
{
	uint32_t hash{};
	for (const char c : str) {
		hash = (hash << 5) - hash + static_cast<uint8_t>(c);
	}

	return hash;
}

FORCE_INLINE [[nodiscard]] constexpr uint64_t StringHash64Uint(const std::string_view str) noexcept
{
	constexpr uint64_t offsetBasis{ 0xcbf29ce484222325ULL };
	constexpr uint64_t prime{ 0x100000001b3ULL };

	// Unsigned multiplication wraps modulo 2^64 as required by FNV-1a.
	uint64_t hash{ offsetBasis };
	for (const char c : str) {
		hash ^= static_cast<uint8_t>(c);
		hash *= prime;
	}

	return hash;
}

template <size_t Capacity>
	requires(Capacity >= 16)
FORCE_INLINE [[nodiscard]] bool GetStringIp(const in_addr addr, SString<Capacity>& ipv4) noexcept
{
	if (inet_ntop(AF_INET, &addr, ipv4.GetBuffer(), 16) != nullptr) [[likely]] {
		(void)ipv4.UpdateSize();
		return true;
	}

	const auto error{ errno };
	LOG_ERROR("Failed attempt to convert binary IPv4 address to string. Error №{}: {}", error, std::strerror(error));
	return false;
}

} // namespace Helper

} // namespace MSAPI

#endif // MSAPI_HELPER_INL