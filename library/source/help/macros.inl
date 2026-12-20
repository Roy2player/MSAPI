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

#endif // MSAPI_MACROS_INL