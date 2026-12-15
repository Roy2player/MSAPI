/**************************
 * @file        sequencePatterns.inl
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
 * @brief Recognizes repeated blocks and counts observed probe paths across independent sequences.
 */

#ifndef MSAPI_SEQUENCE_PATTERNS_INL
#define MSAPI_SEQUENCE_PATTERNS_INL

#include "log.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <functional>
#include <initializer_list>
#include <map>
#include <ostream>
#include <ranges>
#include <span>
#include <utility>

namespace MSAPI {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Indexes contiguous paths and their continuations without assuming caller and callee relationships.
 *
 * @note The index owns one key per distinct path and stores no timestamps or copies of the input sequences.
 * Each run contains independent sequences. Only adjacent probes in the same sequence close a gap.
 *
 * @tparam Probe Ordered, owning probe identifier.
 * @tparam MaxLength Maximum probes in an indexed path, a repeated period or the interior of a bounded route.
 *
 * @concurrency No.
 */
template <typename Probe, uint64_t MaxLength> class SequencePatterns {
	static_assert(MaxLength >= 2, "A transition requires two probes");

public:
	/**************************
	 * @brief Counts an exact path and indexes the probes observed immediately after it.
	 *
	 * @concurrency No.
	 */
	class Node {
	private:
		std::map<Probe, Node, std::less<>> m_children;
		uint64_t m_occurrences{};
		uint64_t m_sequenceCount{};
		uint64_t m_runCount{};
		uint64_t m_endCount{};
		uint64_t m_lastSequence{};
		uint64_t m_lastRun{};

	public:
		FORCE_INLINE Node() noexcept = default;
		Node(const Node&) = delete;
		FORCE_INLINE Node(Node&&) noexcept = default;
		Node& operator=(const Node&) = delete;
		FORCE_INLINE Node& operator=(Node&&) noexcept = default;

		/**************************
		 * @return Number of matches, including overlapping occurrences.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetOccurrences() const noexcept;

		/**************************
		 * @return Number of distinct sequences containing this path.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetSequenceCount() const noexcept;

		/**************************
		 * @return Number of distinct runs containing this path.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetRunCount() const noexcept;

		/**************************
		 * @return Number of occurrences ending at the last probe of a sequence.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetEndCount() const noexcept;

		/**************************
		 * @return Observed continuations, empty at the configured length limit.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] const std::map<Probe, Node, std::less<>>& GetChildren() const noexcept;

	private:
		// Only the index records occurrences and merges evidence from independent runs.
		friend class SequencePatterns;
	};

private:
	Node m_root;
	uint64_t m_runCount{};
	uint64_t m_sequenceCount{};
	uint64_t m_gapCount{};

public:
	FORCE_INLINE SequencePatterns() noexcept = default;
	SequencePatterns(const SequencePatterns&) = delete;
	FORCE_INLINE SequencePatterns(SequencePatterns&&) noexcept = default;
	SequencePatterns& operator=(const SequencePatterns&) = delete;
	FORCE_INLINE SequencePatterns& operator=(SequencePatterns&&) noexcept = default;

	/**************************
	 * @brief Records one run. Each nonempty sequence starts with a fresh history.
	 *
	 * @param sequences Range of independent probe ranges in observation order.
	 *
	 * @return True on success. A storage failure clears the incomplete index and returns false.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool AddRun(const auto& sequences) noexcept;

	/**************************
	 * @brief Merges exact counts before any context selection. No transition joins the inputs.
	 *
	 * @param other Index of disjoint runs.
	 *
	 * @return False for a self-merge or a storage failure. A storage failure clears the incomplete index.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Merge(const SequencePatterns& other) noexcept;

	/**************************
	 * @return Number of runs, including empty runs.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetRunCount() const noexcept;

	/**************************
	 * @return Number of nonempty sequences.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetSequenceCount() const noexcept;

	/**************************
	 * @return Number of original adjacent pairs across all sequences.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetGapCount() const noexcept;

	/**************************
	 * @param path Contiguous probe identifiers in observation order.
	 *
	 * @return The matching node, or nullptr for an empty, unseen or overlong path.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const Node* Find(std::span<const Probe> path) const noexcept;

	/**************************
	 * @param path Literal sequence of probes in observation order.
	 *
	 * @return The same result as the span overload.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const Node* Find(std::initializer_list<Probe> path) const noexcept;

	/**************************
	 * @brief Replays one sequence and selects one context per original gap. The longest supported suffix wins.
	 *
	 * @param sequence Probes from one sequence.
	 * @param minimumOccurrences Minimum count for a context longer than the closing pair.
	 * @param visit Receives the closing index, path length and matching node. An unseen pair yields nullptr.
	 *
	 * @pre The visitor does not change the index or the input.
	 *
	 * @return True if the visitor processed every gap without throwing.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool ForEachGap(
		const auto& sequence, uint64_t minimumOccurrences, const auto& visit) const noexcept;

	/**************************
	 * @brief Prints observed transitions and their possible next probes with support counts.
	 *
	 * @param out Destination stream.
	 *
	 * @return True if the stream accepted the report.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Print(std::ostream& out) const noexcept;

	/**************************
	 * @brief Visits repeated blocks and alternate routes in preorder. Unmatched probes remain siblings.
	 *
	 * @note At a given start, the longest covered range wins. Equal coverage selects the shortest period.
	 * A multi-probe repeat expands one representative period at the next depth. If a probe returns with the same
	 * successor but the paths then diverge, the return bounds the first route. Its interior is one level deeper.
	 * The final route has no confirmed end and stays flat unless it contains its own repeated pattern.
	 *
	 * @param sequence Random-access probe range in observation order.
	 * @param visit Receives depth, start offset, block length and copy count. A single copy of a multi-probe
	 * block describes a bounded route whose first probe introduces the following children.
	 *
	 * @pre The visitor leaves the input unchanged.
	 *
	 * @return True if the visitor processed the whole outline without throwing.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE [[nodiscard]] bool ForEachBlock(const auto& sequence, const auto& visit) noexcept;

	/**************************
	 * @brief Prints a lossless outline of recurring probe sequences, without assigning call stack semantics.
	 *
	 * @param sequence Random-access probe range in observation order.
	 * @param out Destination stream.
	 *
	 * @return True if the stream accepted the report.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE [[nodiscard]] bool PrintSequence(const auto& sequence, std::ostream& out) noexcept;
};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
SequencePatterns::Node
---------------------------------------------------------------------------------*/

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::Node::GetOccurrences() const noexcept
{
	return m_occurrences;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::Node::GetSequenceCount() const noexcept
{
	return m_sequenceCount;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::Node::GetRunCount() const noexcept
{
	return m_runCount;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::Node::GetEndCount() const noexcept
{
	return m_endCount;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE const std::map<Probe, typename SequencePatterns<Probe, MaxLength>::Node, std::less<>>&
SequencePatterns<Probe, MaxLength>::Node::GetChildren() const noexcept
{
	return m_children;
}

/*---------------------------------------------------------------------------------
SequencePatterns
---------------------------------------------------------------------------------*/

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE bool SequencePatterns<Probe, MaxLength>::AddRun(const auto& sequences) noexcept
{
	try {
		++m_runCount;
		for (const auto& sequence : sequences) {
			// Active paths end at the previous probe. Extend longest first so every path consumes this probe once.
			std::array<Node*, MaxLength + 1> active{ &m_root };
			uint64_t length{};
			for (const auto& probe : sequence) {
				if (length == 0) {
					++m_sequenceCount;
				}
				else {
					++m_gapCount;
				}

				length = std::min(length + 1, MaxLength);
				for (uint64_t depth{ length }; depth != 0; --depth) {
					// Friendship keeps the mutable trie and coverage counters inside this index.
					auto& children{ active[depth - 1]->m_children };
					auto it{ children.find(probe) };
					if (it == children.end()) {
						it = children.emplace_hint(it, Probe{ probe }, Node{});
					}

					auto& node{ it->second };
					active[depth] = &node;
					++node.m_occurrences;
					if (node.m_lastSequence != m_sequenceCount) {
						node.m_lastSequence = m_sequenceCount;
						++node.m_sequenceCount;
					}
					if (node.m_lastRun != m_runCount) {
						node.m_lastRun = m_runCount;
						++node.m_runCount;
					}
				}
			}

			// Friendship records real sequence ends separately from the history length limit.
			for (uint64_t depth{ 1 }; depth <= length; ++depth) {
				++active[depth]->m_endCount;
			}
		}

		return true;
	}
	catch (const std::exception& error) {
		*this = SequencePatterns{};
		LOG_ERROR_NEW("Cannot index probe sequences, error: \"{}\"", error.what());
		return false;
	}
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE bool SequencePatterns<Probe, MaxLength>::Merge(const SequencePatterns& other) noexcept
{
	if (this == &other) {
		return false;
	}

	try {
		// Friendship adds raw evidence only. The last-seen identifiers belong to the destination index.
		const auto merge{ [](this const auto& recurse, Node& target, const Node& source) -> void {
			target.m_occurrences += source.m_occurrences;
			target.m_sequenceCount += source.m_sequenceCount;
			target.m_runCount += source.m_runCount;
			target.m_endCount += source.m_endCount;
			for (const auto& [probe, child] : source.m_children) {
				recurse(target.m_children[probe], child);
			}
		} };
		merge(m_root, other.m_root);
		m_runCount += other.m_runCount;
		m_sequenceCount += other.m_sequenceCount;
		m_gapCount += other.m_gapCount;
		return true;
	}
	catch (const std::exception& error) {
		*this = SequencePatterns{};
		LOG_ERROR_NEW("Cannot merge probe sequences, error: \"{}\"", error.what());
		return false;
	}
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::GetRunCount() const noexcept
{
	return m_runCount;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::GetSequenceCount() const noexcept
{
	return m_sequenceCount;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE uint64_t SequencePatterns<Probe, MaxLength>::GetGapCount() const noexcept
{
	return m_gapCount;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE const typename SequencePatterns<Probe, MaxLength>::Node* SequencePatterns<Probe, MaxLength>::Find(
	const std::span<const Probe> path) const noexcept
{
	if (path.empty() || path.size() > MaxLength) {
		return nullptr;
	}

	const Node* node{ &m_root };
	for (const auto& probe : path) {
		const auto& children{ node->GetChildren() };
		const auto it{ children.find(probe) };
		if (it == children.end()) {
			return nullptr;
		}

		node = &it->second;
	}
	return node;
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE const typename SequencePatterns<Probe, MaxLength>::Node* SequencePatterns<Probe, MaxLength>::Find(
	const std::initializer_list<Probe> path) const noexcept
{
	return Find(std::span<const Probe>{ path.begin(), path.size() });
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE bool SequencePatterns<Probe, MaxLength>::ForEachGap(
	const auto& sequence, const uint64_t minimumOccurrences, const auto& visit) const noexcept
{
	try {
		std::array<const Node*, MaxLength + 1> active{ &m_root };
		uint64_t index{};
		for (const auto& probe : sequence) {
			uint64_t selected{ 2 };
			for (uint64_t depth{ std::min(index + 1, MaxLength) }; depth != 0; --depth) {
				const auto* parent{ active[depth - 1] };
				active[depth] = nullptr;
				if (parent == nullptr) {
					continue;
				}

				const auto& children{ parent->GetChildren() };
				const auto it{ children.find(probe) };
				if (it != children.end()) {
					active[depth] = &it->second;
					if (depth > selected && it->second.GetOccurrences() >= minimumOccurrences) {
						selected = depth;
					}
				}
			}

			// No gap precedes the first probe. Rare contexts fall back to their exact closing pair.
			if (index != 0) {
				visit(index, selected, active[selected]);
			}
			++index;
		}
		return true;
	}
	catch (const std::exception& error) {
		LOG_ERROR_NEW("Cannot replay probe sequence, error: \"{}\"", error.what());
		return false;
	}
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE bool SequencePatterns<Probe, MaxLength>::Print(std::ostream& out) const noexcept
{
	try {
		out << "Runs: " << m_runCount << ", Sequences: " << m_sequenceCount << ", Gaps: " << m_gapCount << '\n';
		out << "Transition | Occurrences | Sequences | Runs | Ends | Next probes\n";
		for (const auto& [from, start] : m_root.GetChildren()) {
			for (const auto& [to, pair] : start.GetChildren()) {
				out << from << " -> " << to << " | " << pair.GetOccurrences() << " | " << pair.GetSequenceCount()
					<< " | " << pair.GetRunCount() << " | " << pair.GetEndCount() << " |";
				for (const auto& [next, path] : pair.GetChildren()) {
					out << ' ' << next << " x" << path.GetOccurrences();
				}
				out << '\n';
			}
		}
		return out.good();
	}
	catch (const std::exception& error) {
		LOG_ERROR_NEW("Cannot print probe transitions, error: \"{}\"", error.what());
		return false;
	}
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE bool SequencePatterns<Probe, MaxLength>::ForEachBlock(const auto& sequence, const auto& visit) noexcept
{
	try {
		const auto begin{ std::ranges::begin(sequence) };
		const auto at{ [begin](const uint64_t index) -> decltype(auto) { return begin[static_cast<int64_t>(index)]; } };
		const auto routeLength{ [&at](const uint64_t start, const uint64_t end) -> uint64_t {
			// Only the first return can bound this route. ABC ABD supplies a boundary, ABC AB may be truncated.
			for (uint64_t offset{ 1 }; offset <= MaxLength + 1 && offset + 2 < end - start; ++offset) {
				if (at(start) != at(start + offset)) {
					continue;
				}
				if (at(start + 1) != at(start + offset + 1)) {
					return 0;
				}
				for (uint64_t index{ 2 }; index < offset && offset + index < end - start; ++index) {
					if (at(start + index) != at(start + offset + index)) {
						return offset;
					}
				}
				break;
			}
			return 0;
		} };
		const auto walk{ [&at, &routeLength, &visit](this const auto& recurse, uint64_t start, const uint64_t end,
							 const uint64_t depth) -> void {
			while (start < end) {
				uint64_t period{ 1 };
				uint64_t covered{ 1 };
				const uint64_t limit{ std::min(MaxLength, (end - start) / 2) };
				for (uint64_t candidate{ 1 }; candidate <= limit; ++candidate) {
					uint64_t matched{ candidate };
					while (matched < end - start && at(start + matched) == at(start + matched - candidate)) {
						++matched;
					}

					// Leave incomplete copies for the next block. Iterating from one breaks ties in favor of shorter
					// periods.
					const uint64_t complete{ matched - matched % candidate };
					if (complete >= 2 * candidate && complete > covered) {
						period = candidate;
						covered = complete;
						if (covered == end - start) {
							break;
						}
					}
				}

				if (period == 1) {
					// The last probe in a run can also begin a route. Emit each probe exactly once.
					const uint64_t anchor{ start + covered - 1 };
					const uint64_t length{ routeLength(anchor, end) };
					if (length != 0) {
						if (anchor != start) {
							visit(depth, start, 1, anchor - start);
						}
						visit(depth, anchor, length, 1);
						recurse(anchor + 1, anchor + length, depth + 1);
						start = anchor + length;
						continue;
					}
				}

				visit(depth, start, period, covered / period);
				if (period > 1) {
					recurse(start, start + period, depth + 1);
				}
				start += covered;
			}
		} };
		walk(0, std::ranges::size(sequence), 0);
		return true;
	}
	catch (const std::exception& error) {
		LOG_ERROR_NEW("Cannot visit probe blocks, error: \"{}\"", error.what());
		return false;
	}
}

template <typename Probe, uint64_t MaxLength>
FORCE_INLINE bool SequencePatterns<Probe, MaxLength>::PrintSequence(const auto& sequence, std::ostream& out) noexcept
{
	return ForEachBlock(sequence,
			   [&sequence, &out](
				   const uint64_t depth, const uint64_t start, const uint64_t period, const uint64_t repetitions) {
				   for (uint64_t level{}; level < depth; ++level) {
					   out << "  ";
				   }
				   if (period == 1 || repetitions == 1) {
					   out << std::ranges::begin(sequence)[static_cast<int64_t>(start)];
				   }
				   else {
					   out << "Block";
				   }
				   if (repetitions > 1) {
					   out << " x" << repetitions;
				   }
				   out << '\n';
			   })
		&& out.good();
}

} // namespace MSAPI

#endif // MSAPI_SEQUENCE_PATTERNS_INL
