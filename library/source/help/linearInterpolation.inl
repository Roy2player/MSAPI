/**************************
 * @file        linearInterpolation.inl
 * @date        2026-12-15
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
 * @brief Computes linearly interpolated percentiles from an ordered stream of signed nanosecond samples.
 */

#ifndef MSAPI_LINEAR_INTERPOLATION_INL
#define MSAPI_LINEAR_INTERPOLATION_INL

#include "log.h"
#include <array>
#include <cstdint>

namespace MSAPI {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Tracks the six percentile ranks of a single group without retaining its samples.
 *
 * @note Callers count all samples before replaying them in ascending order. Independent groups can
 * consume subsequences of one sorted stream.
 *
 * @concurrency No.
 */
class LinearInterpolation {
public:
	// Percentage ranks in the same order as the reported nanosecond values.
	static inline constexpr std::array<uint64_t, 6> RANKS{ 50, 75, 90, 95, 98, 99 };

private:
	std::array<int64_t, RANKS.size()> m_percentiles{};
	uint64_t m_sampleCount{};
	uint64_t m_position{};

public:
	FORCE_INLINE LinearInterpolation() noexcept = default;
	FORCE_INLINE LinearInterpolation(const LinearInterpolation&) noexcept = default;
	FORCE_INLINE LinearInterpolation(LinearInterpolation&&) noexcept = default;
	FORCE_INLINE LinearInterpolation& operator=(const LinearInterpolation&) noexcept = default;
	FORCE_INLINE LinearInterpolation& operator=(LinearInterpolation&&) noexcept = default;

	/**************************
	 * @brief Reserves a rank position for one observation.
	 *
	 * @pre Replay has not started.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void CountSample() noexcept;

	/**************************
	 * @brief Consumes one sample at its sorted position. Half-nanosecond ties round toward the greater value.
	 *
	 * @param nanoseconds Next signed duration in ascending order.
	 *
	 * @pre The caller has counted the entire group and supplies exactly that many samples.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void AddSorted(int64_t nanoseconds) noexcept;

	/**************************
	 * @return Number of observations in this group.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetSampleCount() const noexcept;

	/**************************
	 * @pre All counted samples have been replayed.
	 *
	 * @return Interpolated nanoseconds in RANKS order.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const std::array<int64_t, RANKS.size()>& GetPercentiles() const noexcept;
};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
LinearInterpolation
---------------------------------------------------------------------------------*/

FORCE_INLINE void LinearInterpolation::CountSample() noexcept { ++m_sampleCount; }

FORCE_INLINE void LinearInterpolation::AddSorted(const int64_t nanoseconds) noexcept
{
	constexpr uint64_t scale{ 100 };
	const uint64_t last{ m_sampleCount - 1 };
	for (uint64_t index{}; index < RANKS.size(); ++index) {
		// Split (count - 1) * rank / 100 to avoid overflowing the scaled rank.
		const uint64_t rank{ RANKS[index] };
		const uint64_t remainder{ last % scale * rank };
		const uint64_t lower{ last / scale * rank + remainder / scale };
		if (m_position < lower) {
			break;
		}

		const uint64_t fraction{ remainder % scale };
		if (m_position == lower) {
			m_percentiles[index] = nanoseconds;
		}
		else if (m_position == lower + 1 && fraction != 0) {
			// Unsigned offsets span the full signed range, even when the two neighbors have opposite signs.
			const uint64_t base{ static_cast<uint64_t>(m_percentiles[index]) };
			const uint64_t distance{ static_cast<uint64_t>(nanoseconds) - base };
			const uint64_t offset{ distance / scale * fraction + (distance % scale * fraction + scale / 2) / scale };
			m_percentiles[index] = static_cast<int64_t>(base + offset);
		}
	}
	++m_position;
}

FORCE_INLINE uint64_t LinearInterpolation::GetSampleCount() const noexcept { return m_sampleCount; }

FORCE_INLINE const std::array<int64_t, LinearInterpolation::RANKS.size()>&
LinearInterpolation::GetPercentiles() const noexcept
{
	return m_percentiles;
}

} // namespace MSAPI

#endif // MSAPI_LINEAR_INTERPOLATION_INL
