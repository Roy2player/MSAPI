/**************************
 * @file        probeGraph.inl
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
 * @brief A directed graph of contextual probe sites, transition timings and repeated block spans.
 */

#ifndef MSAPI_PROBE_GRAPH_INL
#define MSAPI_PROBE_GRAPH_INL

#include "linearInterpolation.inl"
#include <algorithm>
#include <charconv>
#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace MSAPI {

/*---------------------------------------------------------------------------------
Declarations
---------------------------------------------------------------------------------*/

/**************************
 * @brief Groups observations by directed edge. A backward edge also identifies a repeated block.
 *
 * @note Node IDs distinguish equal probe names reached through different histories. The graph owns its
 * labels and distributions. Its adjacency lists reference stable nodes in the same graph.
 *
 * @concurrency No.
 */
class ProbeGraph {
public:
	/**************************
	 * @brief Counts complete runs by copy count and tracks their first-to-last durations.
	 *
	 * @concurrency No.
	 */
	class Repeat {
	private:
		std::map<uint64_t, uint64_t> m_repetitions;
		LinearInterpolation m_durations;

	public:
		FORCE_INLINE Repeat() noexcept = default;
		Repeat(const Repeat&) = delete;
		FORCE_INLINE Repeat(Repeat&&) noexcept = default;
		Repeat& operator=(const Repeat&) = delete;
		FORCE_INLINE Repeat& operator=(Repeat&&) noexcept = default;

		/**************************
		 * @return Number of complete runs for each observed copy count.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] const std::map<uint64_t, uint64_t>& GetRepetitions() const noexcept;

		/**************************
		 * @return Distribution of one elapsed time per run, excluding entry and exit gaps.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] const LinearInterpolation& GetDurations() const noexcept;

	private:
		// The graph counts complete occurrences independently of individual edges.
		friend class ProbeGraph;
	};

	using RowsT = std::map<std::string, LinearInterpolation, std::less<>>;
	using RepeatsT = std::map<std::string, Repeat, std::less<>>;

private:
	/**************************
	 * @brief Identifies a contextual probe and its outgoing edges in observation order.
	 *
	 * @concurrency No.
	 */
	class Node {
	private:
		uint64_t m_id{};
		std::string_view m_name;
		std::vector<std::tuple<const Node*, const LinearInterpolation*, const Repeat*>> m_edges;

	public:
		FORCE_INLINE Node() noexcept = default;
		Node(const Node&) = delete;
		FORCE_INLINE Node(Node&&) noexcept = default;
		Node& operator=(const Node&) = delete;
		FORCE_INLINE Node& operator=(Node&&) noexcept = default;

	private:
		// Only the owning graph links nodes and visits adjacency lists.
		friend class ProbeGraph;
	};

private:
	RowsT m_rows;
	RepeatsT m_repeats;
	std::map<std::string, Node, std::less<>> m_nodes;
	std::vector<const Node*> m_order;
	uint64_t m_sampleCount{};
	uint64_t m_negativeCount{};

public:
	FORCE_INLINE ProbeGraph() noexcept = default;
	ProbeGraph(const ProbeGraph&) = delete;
	FORCE_INLINE ProbeGraph(ProbeGraph&&) noexcept = default;
	ProbeGraph& operator=(const ProbeGraph&) = delete;
	FORCE_INLINE ProbeGraph& operator=(ProbeGraph&&) noexcept = default;

	/**************************
	 * @return Edge timings keyed by source context and destination. A tilde arrow returns to an earlier site.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const RowsT& GetRows() const noexcept;

	/**************************
	 * @return Complete pattern measurements keyed by the corresponding loop edge.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const RepeatsT& GetRepeats() const noexcept;

	/**************************
	 * @return Number of original gaps across all edges.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetSampleCount() const noexcept;

	/**************************
	 * @return Number of original gaps whose closing timestamp precedes their opening timestamp.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] uint64_t GetNegativeCount() const noexcept;

	/**************************
	 * @brief Lists the outgoing edges of each contextual probe and the spans of complete repetitions.
	 *
	 * @param out Destination stream.
	 *
	 * @return True if the stream accepted the graph.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Print(std::ostream& out) const noexcept;

	/**************************
	 * @brief Exports a Graphviz directed graph. Edge labels show interval statistics and tooltips include all ranks.
	 *
	 * @param out Destination stream.
	 *
	 * @return True if the stream accepted the DOT graph.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool PrintDot(std::ostream& out) const noexcept;

private:
	/**************************
	 * @param context Normalized history ending at a probe.
	 *
	 * @return Stable node keyed by the history.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] Node& Site(const std::string& context);

	/**************************
	 * @brief Registers one original interval. Only the first occurrence links the two nodes.
	 *
	 * @param from Source context.
	 * @param to Destination context.
	 * @param key Edge identifier.
	 * @param gap Signed duration in nanoseconds.
	 * @param loop Whether this edge returns to the start of a repetition.
	 *
	 * @return Destination row for the sorted sample.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] LinearInterpolation* Count(
		const std::string& from, const std::string& to, const std::string& key, int64_t gap, bool loop);

	/**************************
	 * @param key Identifier of the edge returning to the first probe of the repeated unit.
	 * @param copies Number of consecutive copies.
	 *
	 * @return Destination row for the sorted span.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] LinearInterpolation* CountSpan(const std::string& key, uint64_t copies);

	/**************************
	 * @brief Writes a duration with apostrophes between groups of three digits.
	 *
	 * @param out Destination stream.
	 * @param value Duration in nanoseconds.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE void WriteDuration(std::ostream& out, int64_t value);

	/**************************
	 * @brief Writes percentile labels and their values in rank order.
	 *
	 * @param out Destination stream.
	 * @param row Sorted distribution.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE void WriteRanks(std::ostream& out, const LinearInterpolation& row);

	/**************************
	 * @brief Writes observed copy counts and their frequencies.
	 *
	 * @param out Destination stream.
	 * @param repeat Complete pattern occurrences.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE void WriteCopies(std::ostream& out, const Repeat& repeat);

private:
	// Only finalization can populate the graph before the analyzer exposes it as read-only.
	friend class LogAnalyzer;
};

/*---------------------------------------------------------------------------------
Definitions
---------------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------------
ProbeGraph::Repeat
---------------------------------------------------------------------------------*/

FORCE_INLINE const std::map<uint64_t, uint64_t>& ProbeGraph::Repeat::GetRepetitions() const noexcept
{
	return m_repetitions;
}

FORCE_INLINE const LinearInterpolation& ProbeGraph::Repeat::GetDurations() const noexcept { return m_durations; }

/*---------------------------------------------------------------------------------
ProbeGraph
---------------------------------------------------------------------------------*/

FORCE_INLINE const ProbeGraph::RowsT& ProbeGraph::GetRows() const noexcept { return m_rows; }

FORCE_INLINE const ProbeGraph::RepeatsT& ProbeGraph::GetRepeats() const noexcept { return m_repeats; }

FORCE_INLINE uint64_t ProbeGraph::GetSampleCount() const noexcept { return m_sampleCount; }

FORCE_INLINE uint64_t ProbeGraph::GetNegativeCount() const noexcept { return m_negativeCount; }

FORCE_INLINE ProbeGraph::Node& ProbeGraph::Site(const std::string& context)
{
	const auto [it, inserted]{ m_nodes.try_emplace(context) };
	auto& node{ it->second };
	if (inserted) {
		const std::string_view key{ it->first };
		const auto separator{ key.rfind(" -> ") };
		node.m_name = separator == std::string_view::npos ? key : key.substr(separator + 4);
		m_order.push_back(&node);
		node.m_id = m_order.size();
	}
	return node;
}

FORCE_INLINE LinearInterpolation* ProbeGraph::Count(
	const std::string& from, const std::string& to, const std::string& key, const int64_t gap, const bool loop)
{
	const auto [it, inserted]{ m_rows.try_emplace(key) };
	auto& row{ it->second };
	if (inserted) {
		auto& source{ Site(from) };
		source.m_edges.emplace_back(&Site(to), &row, loop ? &m_repeats[key] : nullptr);
	}
	row.CountSample();
	++m_sampleCount;
	m_negativeCount += gap < 0;
	return &row;
}

FORCE_INLINE LinearInterpolation* ProbeGraph::CountSpan(const std::string& key, const uint64_t copies)
{
	// Replay has already observed the corresponding return edge for every complete block.
	auto& repeat{ m_repeats.at(key) };
	++repeat.m_repetitions[copies];
	repeat.m_durations.CountSample();
	return &repeat.m_durations;
}

FORCE_INLINE bool ProbeGraph::Print(std::ostream& out) const noexcept
{
	try {
		out << "Probe graph (ns)    → transition    ↻ repeat    Span = first to last probe\n";
		const auto writeDistribution{ [&out](const LinearInterpolation& row, const std::string_view unit) {
			out << "  | " << row.GetSampleCount() << ' ' << unit;
			if (row.GetSampleCount() == 1) {
				out << "  ";
				WriteDuration(out, row.GetPercentiles().front());
				out << " ns";
			}
			else {
				out << 's';
				WriteRanks(out, row);
			}
			out << '\n';
		} };
		for (const auto* node : m_order) {
			out << '#' << node->m_id << ' ' << node->m_name << '\n';
			for (const auto& [target, row, repeat] : node->m_edges) {
				out << (repeat ? "  ↻ " : "  → ") << '#' << target->m_id;
				if (target != node) {
					out << ' ' << target->m_name;
				}
				writeDistribution(*row, "gap");
				if (repeat) {
					out << "    Span ";
					WriteCopies(out, *repeat);
					writeDistribution(repeat->GetDurations(), "run");
				}
			}
		}
		return out.good();
	}
	catch (const std::exception& error) {
		LOG_ERROR_NEW("Cannot print probe graph, error: \"{}\"", error.what());
		return false;
	}
}

FORCE_INLINE bool ProbeGraph::PrintDot(std::ostream& out) const noexcept
{
	try {
		const auto writeName{ [&out](const std::string_view name) {
			for (const char ch : name) {
				if (ch == '"' || ch == '\\') {
					out.put('\\');
				}
				out.put(ch);
			}
		} };
		// A vertical layout keeps long traces from spreading across many screen widths.
		constexpr uint64_t horizontalNodeLimit{ 10 };
		out << "digraph Probes {\n  graph [rankdir=" << (m_order.size() <= horizontalNodeLimit ? "LR" : "TB")
			<< ", nodesep=0.5, ranksep=0.7, pad=0.25, bgcolor=\"#ffffff\"];\n"
			   "  node [shape=box, style=\"rounded,filled\", margin=\"0.16,0.10\", fontname=\"Helvetica\", fontsize=12,"
			   " color=\"#7ba5cc\", fillcolor=\"#eff6ff\", fontcolor=\"#173651\"];\n"
			   "  edge [fontname=\"Helvetica\", fontsize=10, arrowsize=0.75, penwidth=1.3, color=\"#4677a4\","
			   " fontcolor=\"#244563\"];\n";
		for (const auto* node : m_order) {
			out << "  n" << node->m_id << " [label=\"";
			writeName(node->m_name);
			out << "\"];\n";
			for (const auto& [target, row, repeat] : node->m_edges) {
				out << "  n" << node->m_id << " -> n" << target->m_id << " [";
				if (repeat) {
					out << "constraint=false, style=dashed, color=\"#007866\", fontcolor=\"#006453\", ";
				}
				out << "label=\"" << row->GetSampleCount() << (row->GetSampleCount() == 1 ? " gap, " : " gaps, P50 ");
				WriteDuration(out, row->GetPercentiles().front());
				out << " ns";
				if (repeat) {
					out << "\\nSpan ";
					// Keep long histograms in the tooltip so the return edge stays readable.
					constexpr uint64_t maxVisibleLengths{ 3 };
					if (repeat->GetRepetitions().size() <= maxVisibleLengths) {
						WriteCopies(out, *repeat);
					}
					else {
						out << 'x' << repeat->GetRepetitions().begin()->first << "..x"
							<< repeat->GetRepetitions().rbegin()->first;
					}
					out << (repeat->GetDurations().GetSampleCount() == 1 ? ", " : ", P50 ");
					WriteDuration(out, repeat->GetDurations().GetPercentiles().front());
					out << " ns";
				}
				out << "\", tooltip=\"Gaps (ns)";
				WriteRanks(out, *row);
				if (repeat) {
					out << " / ";
					WriteCopies(out, *repeat);
					out << " / Spans (ns)";
					WriteRanks(out, repeat->GetDurations());
				}
				out << "\"];\n";
			}
		}
		out << "}\n";
		return out.good();
	}
	catch (const std::exception& error) {
		LOG_ERROR_NEW("Cannot export probe graph, error: \"{}\"", error.what());
		return false;
	}
}

FORCE_INLINE void ProbeGraph::WriteDuration(std::ostream& out, const int64_t value)
{
	std::array<char, sizeof("-9'223'372'036'854'775'808") - 1> buffer{};
	auto* end{ std::to_chars(buffer.data(), buffer.data() + buffer.size(), value).ptr };
	const auto* first{ buffer.data() + (value < 0) };
	for (auto* position{ end }; position - first > 3;) {
		position -= 3;
		std::move_backward(position, end, end + 1);
		*position = '\'';
		++end;
	}
	out << std::string_view{ buffer.data(), end };
}

FORCE_INLINE void ProbeGraph::WriteRanks(std::ostream& out, const LinearInterpolation& row)
{
	for (uint64_t rank{}; rank < LinearInterpolation::RANKS.size(); ++rank) {
		out << "  P" << LinearInterpolation::RANKS[rank] << ' ';
		WriteDuration(out, row.GetPercentiles()[rank]);
	}
}

FORCE_INLINE void ProbeGraph::WriteCopies(std::ostream& out, const Repeat& repeat)
{
	bool first{ true };
	for (const auto& [copies, count] : repeat.GetRepetitions()) {
		if (!first) {
			out << ", ";
		}
		out << 'x' << copies;
		if (count > 1) {
			out << " (" << count << " runs)";
		}
		first = false;
	}
}

} // namespace MSAPI

#endif // MSAPI_PROBE_GRAPH_INL
