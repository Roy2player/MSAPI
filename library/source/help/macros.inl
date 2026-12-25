/**************************
 * @file        macros.inl
 * @date        2026-12-16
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
 * @brief Defines shared MSAPI preprocessor macros.
 */

#ifndef MSAPI_MACROS_INL
#define MSAPI_MACROS_INL

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#ifndef MSAPI_ALWAYS_INLINE
#define MSAPI_ALWAYS_INLINE 1
#endif

#if !defined(__GNUC__) && !defined(__clang__)
#define FORCE_INLINE inline
#elif MSAPI_ALWAYS_INLINE
#define FORCE_INLINE inline __attribute__((always_inline))
#else
// Header definitions still need inline across translation units. GCC accepts a following [[nodiscard]] after
// a GNU attribute. unused suppresses unused-function warnings and leaves the inlining decision to the compiler.
#define FORCE_INLINE inline __attribute__((__unused__))
#endif

#define U(x) static_cast<std::underlying_type_t<decltype(x)>>(x)

#define STRINGIZE(x) std::string(STRINGIZE2(x))
#define STRINGIZE2(x) #x
#define LINE_STRING STRINGIZE(__LINE__)
#define FILE_STRING STRINGIZE(__FILE__)

#define _F std::string(__func__)

#define RED_BEGIN "\033[0;31m"
#define YELLOW_BEGIN "\033[0;33m"
#define GREEN_BEGIN "\033[0;32m"
#define COLOR_END "\033[0m"

/**************************
 * @brief Concatenates multiple compile-time strings into a single array.
 *
 * @tparam Size The size of each compile-time string.
 *
 * @param strings The compile-time strings to concatenate.
 *
 * @return The concatenated compile-time string as a std::array of characters.
 *
 * @todo Add tests coverage.
 */
template <uint64_t... Size> consteval auto Concatenate(const char (&... strings)[Size])
{
	const auto size = (... + (Size - 1));
	std::array<char, size> result;

	auto it = result.begin();
	((it = std::copy_n(strings, Size - 1, it)), ...);

	return result;
}

namespace MSAPI::Log {

// The template parameter object has static storage, so the view remains valid after the call.
template <auto Place> inline constexpr std::string_view PLACE_VIEW{ Place.data(), Place.size() };

} // namespace MSAPI::Log

#define MSAPI_LOG_PLACE(line) ::MSAPI::Log::PLACE_VIEW<::Concatenate(__func__, "(" STRINGIZE2(line) ")")>
#define LOG_PLACE MSAPI_LOG_PLACE(__LINE__)

#define CONCATENATE(name, ...)                                                                                         \
	static constexpr auto name##_tmp = Concatenate(__VA_ARGS__);                                                       \
	static constexpr auto name = std::string_view(name##_tmp.data(), name##_tmp.size())

#define BI(str, pattern, ...) std::format_to(std::back_inserter(str), pattern, __VA_ARGS__);

#define INT64(v) static_cast<int64_t>(v)
#define UINT64(v) static_cast<uint64_t>(v)

#endif // MSAPI_MACROS_INL