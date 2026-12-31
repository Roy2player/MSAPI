/**************************
 * @file        typeSignature.cpp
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
 * @brief Checks MSAPI type signatures during compilation of the helper suite.
 */

#include "../../../../library/source/help/typeSignature.inl"
#include <charconv>
#include <cstddef>

namespace MSAPI {

namespace Test {

namespace Unit {

namespace TypeSignatureTest {

/**************************
 * @brief Checks that a signature contains a fragment exactly once.
 *
 * @param signature Complete signature.
 * @param fragment Nonempty text to locate.
 *
 * @locking Is not required.
 *
 * @return True if the fragment occurs once.
 *
 * @test Yes.
 */
FORCE_INLINE [[nodiscard]] consteval bool ContainsOnce(
	const std::string_view signature, const std::string_view fragment) noexcept
{
	const auto last{ signature.rfind(fragment) };
	return last != std::string_view::npos
		&& (last == 0 || signature.rfind(fragment, last - 1) == std::string_view::npos);
}

/**************************
 * @brief Keeps the payload identical across specializations to isolate template argument identity.
 *
 * @tparam T Type tag.
 * @tparam Id Constant tag.
 *
 * @concurrency No.
 */
template <typename T, auto Id> class Message {
private:
	int32_t m_payload{};

public:
	FORCE_INLINE Message() noexcept = default;
	Message(const Message&) = delete;
	Message(Message&&) = delete;
	Message& operator=(const Message&) = delete;
	Message& operator=(Message&&) = delete;
};

using FirstT = Message<char, 1>;
// The alias and its target must describe the same type.
inline constexpr auto FIRST{ MSAPI::TypeSignature<FirstT>::GetHashStr() };
static_assert(MSAPI::TypeSignature<FirstT>::GetHash() == MSAPI::Helper::StringHash64Uint(FIRST));
static_assert(MSAPI::TypeSignature<FirstT>::GetHash() != MSAPI::TypeSignature<Message<char, 2>>::GetHash());
static_assert(FIRST == MSAPI::TypeSignature<Message<char, 1>>::GetHashStr());
static_assert(FIRST != MSAPI::TypeSignature<Message<double, 1>>::GetHashStr());
static_assert(FIRST != MSAPI::TypeSignature<Message<char, 2>>::GetHashStr());
static_assert(FIRST != MSAPI::TypeSignature<Message<char, 1U>>::GetHashStr());
static_assert(ContainsOnce(MSAPI::TypeSignature<Message<FirstT, -1>>::GetHashStr(), "Message<MSAPI::Test::Unit::"));
static_assert(ContainsOnce(MSAPI::TypeSignature<Message<FirstT, -1>>::GetHashStr(), "(-1)>"));
static_assert(ContainsOnce(MSAPI::TypeSignature<Message<char, std::byte{ 3 }>>::GetHashStr(), "std::byte(3)"));
static_assert(ContainsOnce(MSAPI::TypeSignature<std::chars_format>::GetHashStr(), ",scientific="));

/**************************
 * @brief Exercises a template base and a member with explicit alignment and multiple array extents.
 *
 * @concurrency No.
 */
class Packet : private FirstT {
private:
	alignas(16) const char m_values[2][3]{};
	union {
		uint32_t m_code{};
		char m_bytes[4];
	};

public:
	FORCE_INLINE Packet() noexcept = default;
	Packet(const Packet&) = delete;
	Packet(Packet&&) = delete;
	Packet& operator=(const Packet&) = delete;
	Packet& operator=(Packet&&) = delete;
};

/**************************
 * @brief Combines an ordinary base with a distinct specialization as a named data member.
 *
 * @concurrency No.
 */
class Envelope : private Packet {
private:
	TypeSignatureTest::Message<double, 2> m_message;
	Envelope* m_next{};
	uint32_t m_flags : 3;

public:
	FORCE_INLINE Envelope() noexcept = default;
	Envelope(const Envelope&) = delete;
	Envelope(Envelope&&) = delete;
	Envelope& operator=(const Envelope&) = delete;
	Envelope& operator=(Envelope&&) = delete;
};

// The template base contributes its complete signature once.
inline constexpr auto PACKET{ MSAPI::TypeSignature<Packet>::GetHashStr() };
static_assert(ContainsOnce(PACKET, FIRST));
static_assert(ContainsOnce(PACKET, "member m_payload@"));
static_assert(ContainsOnce(PACKET, "member m_values@128,align=16:const char[2][3]"));
static_assert(ContainsOnce(PACKET, "(anonymous union)"));
static_assert(ContainsOnce(PACKET, "member m_code@0:"));
static_assert(ContainsOnce(PACKET, "member m_bytes@0:"));

// The ordinary base must not duplicate the inherited payload or the array.
inline constexpr auto ENVELOPE{ MSAPI::TypeSignature<Envelope>::GetHashStr() };
static_assert(ContainsOnce(ENVELOPE, PACKET));
static_assert(ContainsOnce(ENVELOPE, FIRST));
static_assert(ContainsOnce(ENVELOPE, "member m_values@"));
static_assert(ContainsOnce(ENVELOPE, "member m_message@"));
static_assert(ContainsOnce(ENVELOPE, MSAPI::TypeSignature<Message<double, 2>>::GetHashStr()));
static_assert(ContainsOnce(ENVELOPE, "ptr(MSAPI::Test::Unit::TypeSignatureTest::Envelope)"));
static_assert(ContainsOnce(ENVELOPE, ",bits=3:"));

} // namespace TypeSignatureTest

} // namespace Unit

} // namespace Test

} // namespace MSAPI
