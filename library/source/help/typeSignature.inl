/**************************
 * @file        typeSignature.inl
 * @date        2026-12-31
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
 * @brief Builds compile-time type signatures for hashing.
 */

#ifndef MSAPI_TYPE_SIGNATURE_INL
#define MSAPI_TYPE_SIGNATURE_INL

#include "helper.inl"
#include "macros.inl"
#include <charconv>
#include <cstdint>
#include <limits>
#include <meta>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

namespace MSAPI {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Describes a type by its qualified name, template arguments and object layout.
 *
 * @note The signature uses fixed spellings for fundamental types. It follows by-value subobjects, including private
 * members, and stops at pointers and references. Sizes and alignments use bytes. Each offset counts bits from
 * the start of the enclosing type. A change to a library's private representation can change the signature.
 *
 * @tparam T Complete object type with named classes, enums and scopes. Function-local types are unsupported anywhere
 * in the signature. Members may include anonymous unions. Constant template arguments must be integers or enums.
 *
 * @concurrency No.
 */
template <typename T> class TypeSignature {
public:
	/**************************
	 * @brief Builds the signature in declaration order and gives the result static storage.
	 *
	 * @locking Is not required.
	 *
	 * @return View of the complete signature for hashing.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] static consteval std::string_view GetHashStr() noexcept;

	/**************************
	 * @brief Computes the 64-bit FNV-1a hash of the type signature at compile time.
	 *
	 * @locking Is not required.
	 *
	 * @return The type identifier for the reflected name and layout.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] static consteval uint64_t GetHash() noexcept;

private:
	/**************************
	 * @brief Appends the decimal representation of an integer.
	 *
	 * @tparam I Integer type after integral promotion.
	 *
	 * @param result Signature under construction.
	 * @param value Integer to append.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	template <typename I> FORCE_INLINE static consteval void AppendNumber(std::string& result, I value) noexcept;

	/**************************
	 * @brief Maps fundamental types to fixed names independently of compiler diagnostics.
	 *
	 * @param type Unqualified fundamental type.
	 *
	 * @locking Is not required.
	 *
	 * @return Canonical name or an empty view for an unsupported type.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] static consteval std::string_view GetFundamentalName(std::meta::info type) noexcept;

	/**************************
	 * @brief Appends a qualified name, including any enclosing specializations and template arguments.
	 *
	 * @tparam Info Reflected type, scope, template or constant argument.
	 *
	 * @param result Signature under construction.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	template <std::meta::info Info> FORCE_INLINE static consteval void AppendIdentity(std::string& result) noexcept;

	/**************************
	 * @brief Appends the type identity, size, alignment and layout of each direct subobject.
	 *
	 * @tparam Info Reflected object type.
	 *
	 * @param result Signature under construction.
	 *
	 * @locking Is not required.
	 *
	 * @test Yes.
	 */
	template <std::meta::info Info> FORCE_INLINE static consteval void AppendLayout(std::string& result) noexcept;
};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
TypeSignature
---------------------------------------------------------------------------------*/

template <typename T> FORCE_INLINE [[nodiscard]] consteval std::string_view TypeSignature<T>::GetHashStr() noexcept
{
	std::string result;
	AppendLayout<^^T>(result);
	return std::define_static_string(result);
}

template <typename T> FORCE_INLINE [[nodiscard]] consteval uint64_t TypeSignature<T>::GetHash() noexcept
{
	return Helper::StringHash64Uint(GetHashStr());
}

template <typename T>
template <typename I>
FORCE_INLINE consteval void TypeSignature<T>::AppendNumber(std::string& result, const I value) noexcept
{
	// Allow one additional digit beyond digits10 and a possible minus sign.
	char buffer[std::numeric_limits<I>::digits10 + 2]{};
	const auto converted{ std::to_chars(buffer, buffer + sizeof(buffer), value) };
	// The iterator overload of append can copy the entire prefix for each number during constant evaluation.
	result += std::string_view{ buffer, converted.ptr };
}

template <typename T>
FORCE_INLINE [[nodiscard]] consteval std::string_view TypeSignature<T>::GetFundamentalName(
	const std::meta::info type) noexcept
{
	// Preserve distinct language types even when they have the same size on this target.
	constexpr std::pair<std::meta::info, std::string_view> names[]{
		{ ^^void, "void" },
		{ ^^decltype(nullptr), "decltype(nullptr)" },
		{ ^^bool, "bool" },
		{ ^^char, "char" },
		{ ^^signed char, "signed char" },
		{ ^^unsigned char, "unsigned char" },
		{ ^^wchar_t, "wchar_t" },
		{ ^^char8_t, "char8_t" },
		{ ^^char16_t, "char16_t" },
		{ ^^char32_t, "char32_t" },
		{ ^^short, "short" },
		{ ^^unsigned short, "unsigned short" },
		{ ^^int, "int" },
		{ ^^unsigned int, "unsigned int" },
		{ ^^long, "long" },
		{ ^^unsigned long, "unsigned long" },
		{ ^^long long, "long long" },
		{ ^^unsigned long long, "unsigned long long" },
		{ ^^float, "float" },
		{ ^^double, "double" },
		{ ^^long double, "long double" },
	};
	for (const auto& [candidate, name] : names) {
		if (candidate == type) {
			return name;
		}
	}

	return {};
}

template <typename T>
template <std::meta::info Info>
FORCE_INLINE consteval void TypeSignature<T>::AppendIdentity(std::string& result) noexcept
{
	constexpr auto info{ std::meta::dealias(Info) };
	constexpr bool isType{ std::meta::is_type(info) };
	if constexpr (std::meta::is_value(info)) {
		constexpr auto type{ std::meta::type_of(info) };
		static_assert(std::meta::is_integral_type(type) || std::meta::is_enum_type(type),
			"TypeSignature supports integral and enum constant template arguments");
		using ValueT = [:type:];
		constexpr auto value{ std::meta::extract<ValueT>(info) };

		// An auto parameter can distinguish equal values of different types.
		AppendIdentity<type>(result);
		result += '(';
		if constexpr (std::meta::is_enum_type(type)) {
			AppendNumber(result, +std::to_underlying(value));
		}
		else {
			AppendNumber(result, +value);
		}
		result += ')';
	}
	else if constexpr (isType && std::meta::is_const_type(info)) {
		result += "const ";
		AppendIdentity<std::meta::remove_const(info)>(result);
	}
	else if constexpr (isType && std::meta::is_volatile_type(info)) {
		result += "volatile ";
		AppendIdentity<std::meta::remove_volatile(info)>(result);
	}
	else if constexpr (isType && std::meta::is_array_type(info)) {
		AppendIdentity<std::meta::remove_all_extents(info)>(result);
		for (uint32_t dimension{}; dimension < std::meta::rank(info); ++dimension) {
			result += '[';
			AppendNumber(result, std::meta::extent(info, dimension));
			result += ']';
		}
	}
	else if constexpr (isType && std::meta::is_pointer_type(info)) {
		result += "ptr(";
		AppendIdentity<std::meta::remove_pointer(info)>(result);
		result += ')';
	}
	else if constexpr (isType && std::meta::is_reference_type(info)) {
		result += std::meta::is_lvalue_reference_type(info) ? "ref(" : "rref(";
		AppendIdentity<std::meta::remove_reference(info)>(result);
		result += ')';
	}
	else if constexpr (isType && std::meta::is_fundamental_type(info)) {
		constexpr auto name{ GetFundamentalName(info) };
		static_assert(!name.empty(), "Unsupported fundamental type in TypeSignature");
		result += name;
	}
	else if constexpr (std::meta::is_function(info) || std::meta::is_function_template(info)) {
		// Even a full overload signature cannot distinguish same-named types in separate blocks of one function.
		static_assert(false,
			"TypeSignature does not support function-local types. Declare the type at namespace or class scope.");
	}
	else if constexpr (std::meta::has_template_arguments(info)) {
		AppendIdentity<std::meta::template_of(info)>(result);
		result += '<';

		// Each argument must be a constant expression for the recursive template call.
		static constexpr auto ARGUMENTS{ std::define_static_array(std::meta::template_arguments_of(info)) };
		template for (constexpr auto index : std::views::iota(0uz, ARGUMENTS.size()))
		{
			if constexpr (index != 0) {
				result += ',';
			}
			AppendIdentity<ARGUMENTS[index]>(result);
		}
		result += '>';
	}
	else {
		if constexpr (std::meta::has_parent(info) && std::meta::parent_of(info) != ^^::) {
			AppendIdentity<std::meta::parent_of(info)>(result);
			result += "::";
		}

		if constexpr (std::meta::has_identifier(info)) {
			result += std::meta::identifier_of(info);
		}
		else if constexpr (isType && std::meta::is_union_type(info) && std::meta::is_class_member(info)) {
			result += "(anonymous union)";
		}
		else {
			static_assert(false, "TypeSignature requires a named type or scope");
		}
	}
}

template <typename T>
template <std::meta::info Info>
FORCE_INLINE consteval void TypeSignature<T>::AppendLayout(std::string& result) noexcept
{
	AppendIdentity<Info>(result);
	result += "{size=";
	AppendNumber(result, std::meta::size_of(Info));
	result += ",align=";
	AppendNumber(result, std::meta::alignment_of(Info));

	constexpr auto type{ std::meta::remove_cv(std::meta::remove_all_extents(std::meta::dealias(Info))) };
	if constexpr (std::meta::is_class_type(type) || std::meta::is_union_type(type)) {
		// Access control affects source code visibility, but every subobject contributes to the layout.
		constexpr auto context{ std::meta::access_context::unchecked() };
		static constexpr auto SUBOBJECTS{ std::define_static_array(std::meta::subobjects_of(type, context)) };
		template for (constexpr auto part : SUBOBJECTS)
		{
			if constexpr (std::meta::is_base(part)) {
				result += std::meta::is_virtual(part) ? ",virtual base" : ",base";
			}
			else {
				result += ",member";
				if constexpr (std::meta::has_identifier(part)) {
					result += ' ';
					result += std::meta::identifier_of(part);
				}
			}

			result += '@';
			AppendNumber(result, std::meta::offset_of(part).total_bits());
			if constexpr (std::meta::is_bit_field(part)) {
				result += ",bits=";
				AppendNumber(result, std::meta::bit_size_of(part));
			}
			else if constexpr (std::meta::alignment_of(part) != std::meta::alignment_of(std::meta::type_of(part))) {
				result += ",align=";
				AppendNumber(result, std::meta::alignment_of(part));
			}
			result += ':';
			AppendLayout<std::meta::type_of(part)>(result);
		}
	}
	else if constexpr (std::meta::is_enum_type(type)) {
		using EnumT = [:type:];
		result += ",underlying=";
		AppendIdentity<std::meta::underlying_type(type)>(result);
		for (const auto enumerator : std::meta::enumerators_of(type)) {
			result += ',';
			result += std::meta::identifier_of(enumerator);
			result += '=';
			const auto value{ std::meta::extract<EnumT>(enumerator) };
			AppendNumber(result, +std::to_underlying(value));
		}
	}
	result += '}';
}

} // namespace MSAPI

#endif // MSAPI_TYPE_SIGNATURE_INL
