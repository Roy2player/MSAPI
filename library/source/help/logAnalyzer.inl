/**************************
 * @file        logAnalyzer.inl
 * @date        2026-12-08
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
 * @todo Must be part of the Log module. Suggested structure is:
 * ```cpp
 * namespace Log {
 *
 * class Logger ...
 *
 * class Analyzer ...
 *
 * } // namespace Log
 * ```
 */

#ifndef MSAPI_LOG_ANALYZER_INL
#define MSAPI_LOG_ANALYZER_INL

#include "basicSString.inl"
#include "io.inl"
#include "log.h"
#include "probeGraph.inl"
#include "sequencePatterns.inl"
#include <algorithm>
#include <chrono>
#include <optional>
#include <ranges>
#include <span>
#include <sstream>
#include <sys/stat.h>
#include <tuple>

namespace MSAPI {

/**************************
 * @brief Owns parsed runs and finalizes per-context duration statistics for a complete scenario.
 *
 * @concurrency No.
 */
class LogAnalyzer {
public:
	// Maximum length of a log file path.
	static inline constexpr uint64_t PATH_MAX_SIZE{ 512 };
	// Maximum source history plus the closing probe.
	static inline constexpr uint64_t HISTORY_LENGTH{ 8 };
	// Longer histories must be observed at least twice after repetitions are folded.
	static inline constexpr uint64_t MINIMUM_OCCURRENCES{ 2 };

public:
	using PatternsT = SequencePatterns<std::string, HISTORY_LENGTH>;
	using Analytics = ProbeGraph;

	class Tree {
	public:
		class Entry {
		private:
			const Timer m_timestamp;
			Timer::Duration m_duration;
			const std::string m_functionNameAndLine;
			std::string m_text;

		public:
			Entry(const Timer timestamp, std::string functionNameAndLine, std::string text)
				: m_timestamp{ timestamp }
				, m_functionNameAndLine{ std::move(functionNameAndLine) }
				, m_text{ std::move(text) }
			{
			}

			Entry(const Entry&) = delete;
			FORCE_INLINE Entry(Entry&&) noexcept = default;
			Entry& operator=(const Entry&) = delete;
			Entry& operator=(Entry&&) = delete;

			FORCE_INLINE [[nodiscard]] Timer GetTimestamp() const noexcept { return m_timestamp; }

			FORCE_INLINE [[nodiscard]] Timer::Duration GetDuration() const noexcept { return m_duration; }

			FORCE_INLINE [[nodiscard]] std::string_view GetFunctionNameAndLine() const noexcept
			{
				return m_functionNameAndLine;
			}

			FORCE_INLINE [[nodiscard]] std::string_view GetText() const noexcept { return m_text; }

			FORCE_INLINE void Print() const noexcept
			{
				std::cout << std::format("Timestamp: {}, Duration: {}, Function: {}, Text: {}|", m_timestamp.ToString(),
					m_duration.ToString(Timer::Duration::Type::Nanoseconds), m_functionNameAndLine, m_text)
						  << '\n';
			}

		private:
			FORCE_INLINE void SliceText(const uint64_t equalTill) noexcept
			{
				if (equalTill < m_text.size()) {
					m_text.resize(equalTill);
				}
			}

			FORCE_INLINE void SetDuration(const Timer::Duration duration) noexcept { m_duration = duration; }

			// To slice.
			friend class Tree;
		};

		/**************************
		 * @brief Tracks a thread's log entries and their timestamp bounds.
		 *
		 * @concurrency No.
		 */
		class BranchView {
		private:
			const uint64_t m_pthreadId;
			Timer m_minTimestamp{ 0, 0 };
			Timer m_maxTimestamp{ 0, 0 };
			std::vector<Entry*> m_entries;
			Analytics m_analytics;
			std::string m_outline;

		public:
			FORCE_INLINE explicit BranchView(const uint64_t pthreadId)
				: m_pthreadId{ pthreadId }
			{
			}

			BranchView(const BranchView&) = delete;
			FORCE_INLINE BranchView(BranchView&&) noexcept = default;
			BranchView& operator=(const BranchView&) = delete;
			BranchView& operator=(BranchView&&) = delete;

			FORCE_INLINE [[nodiscard]] uint64_t GetPthreadId() const noexcept { return m_pthreadId; }
			FORCE_INLINE [[nodiscard]] const std::vector<Entry*>& GetEntries() const noexcept { return m_entries; }

			/**************************
			 * @return The earliest entry timestamp, or an empty timer for an empty branch.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] Timer GetMinTimestamp() const noexcept
			{
				return m_minTimestamp;
			}

			/**************************
			 * @return The latest entry timestamp, or an empty timer for an empty branch.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] Timer GetMaxTimestamp() const noexcept
			{
				return m_maxTimestamp;
			}

			/**************************
			 * @brief Appends an entry, sets its duration from the preceding entry, and updates the timestamp bounds.
			 *
			 * @param entry The entry to append.
			 *
			 * @pre The entry is non-null and outlives its use by this branch.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE void AddEntry(Entry* entry) noexcept
			{
				try {
					Append(entry);
				}
				catch (const std::exception& error) {
					LOG_ERROR_NEW("Cannot append a log entry, error: \"{}\"", error.what());
				}
			}

			FORCE_INLINE [[nodiscard]] bool Empty() const noexcept { return m_entries.empty(); }

			/**************************
			 * @return A view of probe identifiers in log order, valid while the branch and entries remain alive.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] auto GetProbes() const noexcept
			{
				return m_entries
					| std::views::transform([](const Entry* entry) { return entry->GetFunctionNameAndLine(); });
			}

			/**************************
			 * @return An independent pattern index for this thread, or std::nullopt on failure.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] std::optional<PatternsT> AnalyzePatterns() const noexcept
			{
				PatternsT patterns;
				if (!patterns.AddRun(std::views::single(GetProbes()))) [[unlikely]] {
					return std::nullopt;
				}

				return patterns;
			}

			/**************************
			 * @brief Prints the probe outline with repeated blocks folded in log order.
			 *
			 * @param out Destination stream.
			 *
			 * @return True if the stream accepted the branch outline.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] bool PrintPatterns(std::ostream& out) const noexcept
			{
				// Manually assembled branches can be inspected before they belong to a parsed tree.
				if (m_outline.empty()) {
					return PatternsT::PrintSequence(GetProbes(), out);
				}
				try {
					out << m_outline;
					return out.good();
				}
				catch (const std::exception& error) {
					LOG_ERROR_NEW("Cannot print branch outline, error: \"{}\"", error.what());
					return false;
				}
			}

			/**************************
			 * @return The cached analysis, valid until the next construction or destruction of the owner.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] const Analytics& GetAnalytics() const noexcept { return m_analytics; }

			/**************************
			 * @brief Prints the cached duration graph and timestamp bounds for this scope.
			 *
			 * @param out Destination stream.
			 *
			 * @return True if the stream accepted the report.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] bool Print(std::ostream& out) const noexcept
			{
				return PrintReport(out, m_analytics, m_minTimestamp, m_maxTimestamp, [this](std::ostream& stream) {
					stream << "PthreadId: " << m_pthreadId << ", Total entries: " << m_entries.size();
				});
			}

			/**************************
			 * @brief Prints the cached duration report to standard output.
			 */
			FORCE_INLINE void Print() const noexcept { (void)Print(std::cout); }

		private:
			/**************************
			 * @brief Grows the branch before updating its bounds. The owning parser handles allocation failure
			 * for the complete run.
			 *
			 * @param entry Probe from this thread.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE void Append(Entry* entry)
			{
				const auto* previous{ m_entries.empty() ? nullptr : m_entries.back() };
				m_entries.push_back(entry);
				const Timer timestamp{ entry->GetTimestamp() };
				if (previous != nullptr) [[likely]] {
					entry->SetDuration(timestamp - previous->GetTimestamp());
					m_minTimestamp = std::min(m_minTimestamp, timestamp);
					m_maxTimestamp = std::max(m_maxTimestamp, timestamp);
				}
				else {
					m_minTimestamp = timestamp;
					m_maxTimestamp = timestamp;
				}
			}

			/**************************
			 * @brief Folds repetitions within this thread while the file is finalized.
			 *
			 * @return True when the outline is complete.
			 *
			 * @test Yes.
			 */
			FORCE_INLINE [[nodiscard]] bool BuildOutline()
			{
				std::ostringstream out;
				if (!PatternsT::PrintSequence(GetProbes(), out)) [[unlikely]] {
					return false;
				}
				m_outline = std::move(out).str();
				return true;
			}

			// Only the owning tree builds the outline and the analyzer populates the cached statistics.
			friend class Tree;
			friend class LogAnalyzer;
		};

	private:
		// Transparent hash for string views
		struct StringHash : std::hash<std::string_view> {
			using is_transparent = void;
		};

	private:
		Timer m_minTimestamp{ 0, 0 };
		Timer m_maxTimestamp{ 0, 0 };
		SString<PATH_MAX_SIZE> m_path;
		// Some logs can have dynamic content, this map is involved in identifying
		// and slicing out the dynamic parts for consistent analysis.
		std::unordered_multimap<std::string, Entry, StringHash, std::equal_to<>> m_nameToEntries;
		PatternsT m_patterns;
		Analytics m_analytics;
		std::map<uint64_t, BranchView> m_pthreadIdToBranchView;

	public:
		Tree() = default;

		Tree(const Tree&) = delete;
		FORCE_INLINE Tree(Tree&&) noexcept = default;
		Tree& operator=(const Tree&) = delete;
		Tree& operator=(Tree&&) = delete;

		/**************************
		 * @brief Parses and finalizes a standalone file using its own branches as the complete scenario.
		 *
		 * @tparam BufferSize Line reader buffer size.
		 * @tparam SStringType Input path type.
		 * @param path Log file to parse.
		 *
		 * @return True when all branch and file reports are ready.
		 *
		 * @test Yes.
		 */
		template <uint64_t BufferSize, typename SStringType>
		FORCE_INLINE [[nodiscard]] bool Construct(SStringType&& path) noexcept
		{
			try {
				if (Parse<BufferSize>(std::forward<SStringType>(path))
					&& Finalize(std::span<Tree>{ this, 1 }, m_patterns, nullptr)) {
					return true;
				}
			}
			catch (const std::exception& error) {
				LOG_ERROR_NEW("Cannot construct log tree, error: \"{}\"", error.what());
			}
			Clear();
			return false;
		}

	private:
		/**************************
		 * @brief Reads one file and recognizes patterns independently on its threads.
		 *
		 * @tparam BufferSize Line reader buffer size.
		 * @tparam SStringType Input path type.
		 * @param path Log file to parse.
		 *
		 * @return True if parsing and indexing succeeded.
		 *
		 * @test Yes.
		 */
		template <uint64_t BufferSize, typename SStringType>
		FORCE_INLINE [[nodiscard]] bool Parse(SStringType&& path)
		{
			static_assert(BufferSize >= 128 && ((BufferSize - 1) & BufferSize) == 0,
				"BufferSize must be greater than or equal to 128 and a power of 2");

			Clear();
			if constexpr (std::is_rvalue_reference_v<SStringType&&>) {
				m_path = std::move(path);
			}
			else {
				m_path = path;
			}

			IO::FileGuard file{ m_path.Get(), O_RDONLY, 0644 };
			if (file.value == -1) [[unlikely]] {
				return false;
			}

			IO::LineReader<BufferSize> reader{ file };
			while (true) {
				const auto log{ reader.Read() };
				if (log.empty()) {
					break;
				}
				// # 2026-12-08 17:26:24.830311042 WARNING   862767 SetConnectionData(2139) log
				// # 2026-12-08 17:26:24.830311042 WARNING   862767 operator()(2139) log

				static constexpr uint64_t LOG_ENTRY_PATTERN_BEGIN{ 0 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_BEGIN_END{ 1 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_TIMESTAMP_BEGIN{ 2 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_TIMESTAMP_END{ 31 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_LEVEL_END{ 40 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_PTHREAD_ID_BEGIN{ 41 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_PTHREAD_ID_END{ 48 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_SIZE{ 49 };
				static constexpr uint64_t LOG_ENTRY_PATTERN_TIMESTAMP_SIZE{ LOG_ENTRY_PATTERN_TIMESTAMP_END
					- LOG_ENTRY_PATTERN_TIMESTAMP_BEGIN };

				if (log.size() <= LOG_ENTRY_PATTERN_SIZE || log[LOG_ENTRY_PATTERN_BEGIN] != '#'
					|| log[LOG_ENTRY_PATTERN_BEGIN_END] != ' ' || log[LOG_ENTRY_PATTERN_TIMESTAMP_END] != ' '
					|| log[LOG_ENTRY_PATTERN_LEVEL_END] != ' ' || log[LOG_ENTRY_PATTERN_PTHREAD_ID_END] != ' ')
					[[unlikely]] {

					continue;
				}

				const Timer timestamp{ Timer::Create(std::string_view{ log }.substr(
					LOG_ENTRY_PATTERN_TIMESTAMP_BEGIN, LOG_ENTRY_PATTERN_TIMESTAMP_SIZE)) };
				if (timestamp.Empty()) [[unlikely]] {
					continue;
				}

				uint64_t position{ LOG_ENTRY_PATTERN_PTHREAD_ID_BEGIN };
				while (position < LOG_ENTRY_PATTERN_PTHREAD_ID_END && log[position] == ' ') {
					++position;
				}

				uint64_t pthreadId [[indeterminate]];
				const auto pthreadIdResult{ std::from_chars(
					log.data() + position, log.data() + LOG_ENTRY_PATTERN_PTHREAD_ID_END, pthreadId) };
				if (pthreadIdResult.ec != std::errc{}
					|| pthreadIdResult.ptr != log.data() + LOG_ENTRY_PATTERN_PTHREAD_ID_END) [[unlikely]] {
					LOG_WARNING_NEW("Failed to parse pthread ID: {}",
						log.subview(position, LOG_ENTRY_PATTERN_PTHREAD_ID_END - position));
					continue;
				}

				position = log.find(' ', LOG_ENTRY_PATTERN_SIZE);
				if (position == std::string_view::npos || position == LOG_ENTRY_PATTERN_SIZE
					|| log.size() - position < 3) [[unlikely]] {
					continue;
				}

				uint64_t textSize{ log.size() - (position + 1) - 2 /* exclude dot and newline */ };
				for (uint64_t index{ log.size() - 1 - 2 /* exclude dot and newline */ };
					 log[index] == ' ' && textSize != 0; --index) {
					--textSize;
				}

				const std::string_view functionName{ log.substr(
					LOG_ENTRY_PATTERN_SIZE, position - LOG_ENTRY_PATTERN_SIZE) };
				if (textSize == 0) [[unlikely]] {
					LOG_WARNING_NEW("Text size is zero for function name: \"{}\"", functionName);
					continue;
				}
				const std::string_view text{ log.subview(position + 1, textSize) };

				const auto addEntry{ [timestamp, pthreadId, &functionName, &text, this]() {
					Entry newEntry{ timestamp, std::string{ functionName }, std::string{ text } };
					const auto it{ m_nameToEntries.emplace(functionName, std::move(newEntry)) };

					auto pthreadIdIt{ m_pthreadIdToBranchView.find(pthreadId) };
					if (pthreadIdIt == m_pthreadIdToBranchView.end()) {
						const auto [newIt,
							isSuccess]{ m_pthreadIdToBranchView.emplace(pthreadId, BranchView{ pthreadId }) };
						if (!isSuccess) [[unlikely]] {
							LOG_WARNING_NEW("Failed to insert branch for pthread ID: {}", pthreadId);
							return;
						}

						pthreadIdIt = newIt;
					}

					// Friendship lets the file parser discard the whole run on an allocation failure.
					pthreadIdIt->second.Append(&it->second);
					// Only accepted probes contribute to the bounds of this run.
					if (m_nameToEntries.size() == 1) [[unlikely]] {
						m_minTimestamp = timestamp;
						m_maxTimestamp = timestamp;
					}
					else {
						m_minTimestamp = std::min(m_minTimestamp, timestamp);
						m_maxTimestamp = std::max(m_maxTimestamp, timestamp);
					}
				} };

				const auto similarEntryIt{ m_nameToEntries.find(functionName) };
				if (similarEntryIt == m_nameToEntries.end()) {
					addEntry();
					continue;
				}

				const auto& similarEntry{ similarEntryIt->second };
				const std::string_view similarEntryText{ similarEntry.GetText() };
				if (similarEntryText == text) {
					addEntry();
					continue;
				}

				const uint64_t similarEntrySize{ similarEntryText.size() };
				uint64_t equalTill{};
				uint64_t minSize{ std::min(similarEntrySize, text.size()) };
				for (uint64_t index{}; index < minSize; ++index) {
					if (similarEntryText[index] != text[index]) {
						break;
					}

					++equalTill;
				}

				if (equalTill == similarEntrySize) {
					addEntry();
					continue;
				}

				if (equalTill < similarEntrySize) {
					while (equalTill != 0 && text[equalTill - 1] == ' ') {
						--equalTill;
					}

					auto [current, end]{ m_nameToEntries.equal_range(functionName) };
					while (current != end) {
						// Friendship access.
						current->second.SliceText(equalTill);
						++current;
					}

					addEntry();
					continue;
				}

				LOG_WARNING_NEW("Unexpectedly the new entry text size: \"{}\" is less than the already stored entry "
								"text size: \"{}\" for function name: \"{}\"",
					text, similarEntrySize, functionName);
			}

			// Each range starts a fresh history. A path seen on several threads still belongs to just one run.
			for (auto& branch : m_pthreadIdToBranchView | std::views::values) {
				if (!branch.BuildOutline()) [[unlikely]] {
					return false;
				}
			}
			const auto sequences{ m_pthreadIdToBranchView | std::views::values
				| std::views::transform([](const BranchView& branch) { return branch.GetProbes(); }) };
			return m_patterns.AddRun(sequences);
		}

	public:
		FORCE_INLINE void Clear() noexcept
		{
			m_patterns = PatternsT{};
			m_analytics = Analytics{};
			m_pthreadIdToBranchView.clear();
			m_nameToEntries.clear();
			m_minTimestamp = Timer{ 0, 0 };
			m_maxTimestamp = Timer{ 0, 0 };
			m_path.Clear();
		}

		FORCE_INLINE [[nodiscard]] Timer GetMinTimestamp() const noexcept { return m_minTimestamp; }

		FORCE_INLINE [[nodiscard]] Timer GetMaxTimestamp() const noexcept { return m_maxTimestamp; }

		FORCE_INLINE [[nodiscard]] std::string_view GetPath() const noexcept { return m_path.Get(); }

		FORCE_INLINE [[nodiscard]] bool IsEmpty() const noexcept { return m_pthreadIdToBranchView.empty(); }

		FORCE_INLINE [[nodiscard]] uint64_t GetBranchViewsCount() const noexcept
		{
			return m_pthreadIdToBranchView.size();
		}

		FORCE_INLINE [[nodiscard]] const std::map<uint64_t, BranchView>& GetBranchViews() const noexcept
		{
			return m_pthreadIdToBranchView;
		}

		/**************************
		 * @return An index for this file, counting its threads as independent sequences, or std::nullopt on failure.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] std::optional<PatternsT> AnalyzePatterns() const noexcept
		{
			PatternsT patterns;
			if (!AddPatterns(patterns)) [[unlikely]] {
				return std::nullopt;
			}

			return patterns;
		}

		/**************************
		 * @brief Adds the original sequences of this file as a single run without joining threads.
		 *
		 * @param patterns Index of earlier runs.
		 *
		 * @return True if the file index merged successfully.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool AddPatterns(PatternsT& patterns) const noexcept
		{
			return patterns.Merge(m_patterns);
		}

		/**************************
		 * @param out Destination stream.
		 *
		 * @return True if the file's transition and continuation counts were printed.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool PrintPatterns(std::ostream& out) const noexcept
		{
			return m_patterns.Print(out);
		}

		/**************************
		 * @return Cached counts of independent sequences in this file.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] const PatternsT& GetPatterns() const noexcept { return m_patterns; }

		/**************************
		 * @return The cached analysis, valid until the next construction or destruction of the owner.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] const Analytics& GetAnalytics() const noexcept { return m_analytics; }

		/**************************
		 * @brief Prints the cached duration graph and timestamp bounds for this scope.
		 *
		 * @param out Destination stream.
		 *
		 * @return True if the stream accepted the report.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool Print(std::ostream& out) const noexcept
		{
			return PrintReport(out, m_analytics, m_minTimestamp, m_maxTimestamp, [this](std::ostream& stream) {
				stream << "Path: " << GetPath() << ", Total branches: " << GetBranchViewsCount()
					   << ", Total entries: " << m_nameToEntries.size();
			});
		}

		/**************************
		 * @brief Prints the cached duration report to standard output.
		 */
		FORCE_INLINE void Print() const noexcept { (void)Print(std::cout); }

	private:
		// The analyzer defers finalization until it has combined evidence from every file.
		friend class LogAnalyzer;
	};

private:
	/**************************
	 * @brief Maps raw intervals to the first copy of each repeated unit in one thread.
	 *
	 * @note Offsets delimit maximal runs of equal probes. Positions map every run to a site in the
	 * folded sequence. All references remain local to the finalization pass.
	 *
	 * @concurrency No.
	 */
	class FoldedBranch {
	private:
		std::vector<uint64_t> m_offsets;
		std::vector<uint64_t> m_positions;
		std::vector<std::string_view> m_probes;
		uint64_t m_repeatedSites{};
		// Start, period and copy count in the sequence of runs, including nested occurrences.
		std::vector<std::tuple<uint64_t, uint64_t, uint64_t>> m_blocks;

	public:
		FORCE_INLINE FoldedBranch() noexcept = default;
		FoldedBranch(const FoldedBranch&) = delete;
		FORCE_INLINE FoldedBranch(FoldedBranch&&) noexcept = default;
		FoldedBranch& operator=(const FoldedBranch&) = delete;
		FORCE_INLINE FoldedBranch& operator=(FoldedBranch&&) noexcept = default;

		/**************************
		 * @brief Collapses adjacent duplicates, then recognizes repeated sequences of the remaining sites.
		 *
		 * @param branch Source thread in observation order.
		 *
		 * @return True when the branch has a complete mapping.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] bool Recognize(const Tree::BranchView& branch)
		{
			const auto& entries{ branch.GetEntries() };
			for (uint64_t index{}; index < entries.size(); ++index) {
				if (index == 0
					|| entries[index - 1]->GetFunctionNameAndLine() != entries[index]->GetFunctionNameAndLine()) {
					m_positions.push_back(m_offsets.size());
					m_offsets.push_back(index);
				}
				else if (index == m_offsets.back() + 1) {
					++m_repeatedSites;
				}
			}
			const auto runs{ m_offsets | std::views::transform([&entries](const uint64_t offset) {
				return entries[offset]->GetFunctionNameAndLine();
			}) };

			// The outline visits only the first copy of a nested block. Record spans in every parent copy.
			std::vector<std::tuple<uint64_t, uint64_t, uint64_t>> parents;
			const auto fold{ [this, &parents](const uint64_t depth, const uint64_t start, const uint64_t period,
								 const uint64_t copies) {
				// A nonrepeating route can have children too. End previous siblings before descending into it.
				while (!parents.empty() && std::get<0>(parents.back()) >= depth) {
					parents.pop_back();
				}
				if (copies == 1) {
					return;
				}
				for (uint64_t offset{ period }; offset < period * copies; ++offset) {
					m_positions[start + offset] = start + offset % period;
				}
				const auto emit{ [this, &parents, period, copies](
									 this const auto& recurse, const uint64_t level, const uint64_t base) -> void {
					if (level == parents.size()) {
						m_blocks.emplace_back(base, period, copies);
						return;
					}
					const auto& [parentDepth, stride, count]{ parents[level] };
					for (uint64_t copy{}; copy < count; ++copy) {
						recurse(level + 1, base + copy * stride);
					}
				} };
				emit(0, start);
				parents.emplace_back(depth, period, copies);
			} };
			if (!PatternsT::ForEachBlock(runs, fold)) [[unlikely]] {
				return false;
			}

			// Every later copy points backward, so the first copy already has a compact site index.
			for (uint64_t index{}; index < m_positions.size(); ++index) {
				auto& position{ m_positions[index] };
				if (position == index) {
					position = m_probes.size();
					m_probes.push_back(entries[m_offsets[index]]->GetFunctionNameAndLine());
				}
				else {
					position = m_positions[position];
				}
			}
			m_offsets.push_back(entries.size());
			return true;
		}

		/**************************
		 * @return One representative of each repeated unit in branch order.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] const auto& GetProbes() const noexcept { return m_probes; }

		/**************************
		 * @return Number of complete repetitions contributing a span, including nested occurrences.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE [[nodiscard]] uint64_t GetSpanCount() const noexcept { return m_repeatedSites + m_blocks.size(); }

		/**************************
		 * @brief Visits each raw edge exactly once and emits separate observations for complete runs.
		 *
		 * @param edge Receives source and destination sites and the raw closing index.
		 * @param span Receives the return edge, copy count and inclusive raw bounds.
		 *
		 * @test Yes.
		 */
		FORCE_INLINE void Replay(const auto& edge, const auto& span) const
		{
			for (uint64_t run{}; run < m_positions.size(); ++run) {
				const uint64_t site{ m_positions[run] };
				const uint64_t begin{ m_offsets[run] };
				const uint64_t end{ m_offsets[run + 1] };
				if (run != 0) {
					edge(m_positions[run - 1], site, begin);
				}
				for (uint64_t index{ begin + 1 }; index < end; ++index) {
					edge(site, site, index);
				}
				if (end - begin > 1) {
					span(site, site, end - begin, begin, end - 1);
				}
			}
			for (const auto& [start, period, copies] : m_blocks) {
				span(m_positions[start + period - 1], m_positions[start], copies, m_offsets[start],
					m_offsets[start + period * copies] - 1);
			}
		}
	};

private:
	bool m_isConstructed{};
	std::vector<Tree> m_trees;
	PatternsT m_patterns;
	Analytics m_analytics;
	Timer m_minTimestamp{ 0, 0 };
	Timer m_maxTimestamp{ 0, 0 };

public:
	LogAnalyzer() = default;

	LogAnalyzer(const LogAnalyzer&) = delete;
	LogAnalyzer(LogAnalyzer&&) = delete;
	LogAnalyzer& operator=(const LogAnalyzer&) = delete;
	LogAnalyzer& operator=(LogAnalyzer&&) = delete;

	/**************************
	 * @brief Parses independent files, combines branch observations and finalizes all duration tables.
	 *
	 * @note Starting a new parse invalidates all borrowed trees, entries and reports, including on failure.
	 *
	 * @tparam BufferSize Line reader buffer size.
	 * @tparam SStringSize Capacity of the input path.
	 * @param path File or directory containing the scenario.
	 *
	 * @return True when the analyzer owns a complete, queryable result.
	 *
	 * @test Yes.
	 */
	template <uint64_t BufferSize, uint64_t SStringSize>
	FORCE_INLINE [[nodiscard]] bool Construct(SString<SStringSize>& path) noexcept
	{
		Clear();
		try {
			if (!ConstructImpl<BufferSize>(path) || m_trees.empty()) [[unlikely]] {
				Clear();
				return false;
			}

			for (const auto& tree : m_trees) {
				// A single file already owns the complete scenario index.
				if (m_trees.size() > 1 && !tree.AddPatterns(m_patterns)) [[unlikely]] {
					Clear();
					return false;
				}
				if (!tree.IsEmpty()) {
					if (m_minTimestamp.Empty() || tree.GetMinTimestamp() < m_minTimestamp) {
						m_minTimestamp = tree.GetMinTimestamp();
					}
					if (m_maxTimestamp.Empty() || tree.GetMaxTimestamp() > m_maxTimestamp) {
						m_maxTimestamp = tree.GetMaxTimestamp();
					}
				}
			}
			if (!Finalize(m_trees, GetPatterns(), &m_analytics)) [[unlikely]] {
				Clear();
				return false;
			}
			m_isConstructed = true;
			return true;
		}
		catch (const std::exception& error) {
			Clear();
			LOG_ERROR_NEW("Cannot construct log analyzer, error: \"{}\"", error.what());
			return false;
		}
	}

	/**************************
	 * @return Scenario evidence, or an empty index before successful construction.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const PatternsT& GetPatterns() const noexcept
	{
		return m_trees.size() == 1 ? m_trees.front().GetPatterns() : m_patterns;
	}

	/**************************
	 * @return An independent snapshot of the scenario index, or std::nullopt on failure.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] std::optional<PatternsT> AnalyzePatterns() const noexcept
	{
		PatternsT snapshot;
		if (!m_isConstructed || !snapshot.Merge(GetPatterns())) {
			return std::nullopt;
		}
		return snapshot;
	}

	/**************************
	 * @param out Destination stream.
	 *
	 * @return True if the combined transition and continuation counts for all files were printed.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool PrintPatterns(std::ostream& out) const noexcept
	{
		return m_isConstructed && GetPatterns().Print(out);
	}

	/**************************
	 * @return The cached analysis, valid until the next construction or destruction of the owner.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] const Analytics& GetAnalytics() const noexcept { return m_analytics; }

	/**************************
	 * @brief Prints the cached duration graph and timestamp bounds for this scope.
	 *
	 * @param out Destination stream.
	 *
	 * @return True if the stream accepted the report.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE [[nodiscard]] bool Print(std::ostream& out) const noexcept
	{
		return m_isConstructed
			&& PrintReport(out, m_analytics, m_minTimestamp, m_maxTimestamp, [this](std::ostream& stream) {
				   const auto& patterns{ GetPatterns() };
				   stream << "Runs: " << m_trees.size() << ", Total branches: " << patterns.GetSequenceCount()
						  << ", Total entries: " << patterns.GetGapCount() + patterns.GetSequenceCount();
			   });
	}

	/**************************
	 * @brief Prints the cached duration report to standard output.
	 */
	FORCE_INLINE void Print() const noexcept { (void)Print(std::cout); }

	FORCE_INLINE [[nodiscard]] bool IsConstructed() const noexcept { return m_isConstructed; }

	FORCE_INLINE [[nodiscard]] const std::vector<Tree>& GetTrees() const noexcept { return m_trees; }

private:
	/**************************
	 * @brief Discards every result together with the parsed entries on which it depends.
	 *
	 * @test Yes.
	 */
	FORCE_INLINE void Clear() noexcept
	{
		m_isConstructed = false;
		m_analytics = Analytics{};
		m_patterns = PatternsT{};
		m_trees.clear();
		m_minTimestamp = Timer{ 0, 0 };
		m_maxTimestamp = Timer{ 0, 0 };
	}

	/**************************
	 * @brief Learns histories from folded branches, then replays original gaps and complete spans with one sort.
	 *
	 * @param trees Files whose branches are ready for replay.
	 * @param patterns Raw evidence used to verify conservation of measured intervals.
	 * @param scenario Destination for pooled results, or nullptr for a standalone tree.
	 *
	 * @return True if each indexed interval supplied exactly one edge sample.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE [[nodiscard]] bool Finalize(
		const std::span<Tree> trees, const PatternsT& patterns, Analytics* const scenario) noexcept
	{
		try {
			// A source keeps up to seven normalized probes. The destination completes the eight-probe edge key.
			SequencePatterns<std::string_view, HISTORY_LENGTH - 1> histories;
			std::vector<FoldedBranch> folded;
			folded.reserve(patterns.GetSequenceCount());
			uint64_t sampleCount{ patterns.GetGapCount() };
			for (const auto& tree : trees) {
				const uint64_t first{ folded.size() };
				for (const auto& branch : tree.GetBranchViews() | std::views::values) {
					if (!folded.emplace_back().Recognize(branch)) [[unlikely]] {
						return false;
					}
					sampleCount += folded.back().GetSpanCount();
				}
				const auto sequences{ std::span{ folded }.subspan(first)
					| std::views::transform([](const FoldedBranch& item) -> const auto& { return item.GetProbes(); }) };
				if (!histories.AddRun(sequences)) [[unlikely]] {
					return false;
				}
			}

			// Each row has a stable address. Spans and edges share the sort but never share a distribution.
			using SampleT = std::tuple<int64_t, LinearInterpolation*, LinearInterpolation*, LinearInterpolation*>;
			std::vector<SampleT> samples;
			samples.reserve(sampleCount);
			uint64_t gaps{};
			uint64_t next{};
			std::vector<std::string> sites;
			std::string key;
			for (auto& tree : trees) {
				// Friendship permits populating reports before exposing read-only trees and branches.
				for (auto& branch : tree.m_pthreadIdToBranchView | std::views::values) {
					const auto& path{ folded[next++] };
					const auto& probes{ path.GetProbes() };
					const auto& entries{ branch.GetEntries() };
					if (probes.empty()) {
						continue;
					}
					sites.resize(probes.size());
					sites.front() = probes.front();
					// Even a rare source keeps its immediate predecessor. Longer histories require repeated evidence.
					const auto identify{ [&sites, &probes](const uint64_t closing, const uint64_t length, const auto*) {
						auto& name{ sites[closing] };
						name = probes[closing + 1 - length];
						for (uint64_t index{ closing + 2 - length }; index <= closing; ++index) {
							name += " -> ";
							name += probes[index];
						}
					} };
					if (!histories.ForEachGap(probes, MINIMUM_OCCURRENCES, identify)) [[unlikely]] {
						return false;
					}

					// Retain isolated probes even when the thread has no intervals.
					(void)branch.m_analytics.Site(sites.front());
					(void)tree.m_analytics.Site(sites.front());
					if (scenario) {
						(void)scenario->Site(sites.front());
					}

					const auto edgeKey{ [&key, &sites, &probes](const uint64_t from, const uint64_t to) {
						if (from > to) {
							// A return identifies the entire normalized block. Different bodies can share both
							// endpoints and the same final pair, even when neither history occurs twice.
							key = sites[to];
							for (uint64_t index{ to + 1 }; index <= from; ++index) {
								key += " -> ";
								key += probes[index];
							}
							key += " ~> ";
							key += sites[to];
						}
						else {
							key = sites[from];
							key += " -> ";
							key += probes[to];
						}
					} };
					const auto edge{ [&samples, &gaps, &entries, &sites, &key, &edgeKey, &branch, &tree, scenario](
										 const uint64_t from, const uint64_t to, const uint64_t closing) {
						edgeKey(from, to);
						const int64_t gap{ entries[closing]->GetDuration().GetNanoseconds() };
						const auto count{ [&sites, from, to, &key, gap](Analytics& graph) {
							return graph.Count(sites[from], sites[to], key, gap, from >= to);
						} };
						samples.emplace_back(gap, count(branch.m_analytics), count(tree.m_analytics),
							scenario ? count(*scenario) : nullptr);
						++gaps;
					} };
					const auto span{ [&samples, &entries, &key, &edgeKey, &branch, &tree, scenario](const uint64_t from,
										 const uint64_t to, const uint64_t copies, const uint64_t first,
										 const uint64_t last) {
						edgeKey(from, to);
						const auto elapsed{ entries[last]->GetTimestamp() - entries[first]->GetTimestamp() };
						samples.emplace_back(elapsed.GetNanoseconds(), branch.m_analytics.CountSpan(key, copies),
							tree.m_analytics.CountSpan(key, copies),
							scenario ? scenario->CountSpan(key, copies) : nullptr);
					} };
					path.Replay(edge, span);
				}
			}
			if (gaps != patterns.GetGapCount() || samples.size() != sampleCount) [[unlikely]] {
				LOG_ERROR_NEW(
					"Unexpected probe measurements, gaps: {}, expected gaps: {}, samples: {}, expected samples: {}",
					gaps, patterns.GetGapCount(), samples.size(), sampleCount);
				return false;
			}

			std::ranges::sort(samples, {}, [](const SampleT& sample) { return std::get<0>(sample); });
			for (const auto& [gap, branch, tree, combined] : samples) {
				branch->AddSorted(gap);
				tree->AddSorted(gap);
				if (combined != nullptr) {
					combined->AddSorted(gap);
				}
			}
			return true;
		}
		catch (const std::exception& error) {
			LOG_ERROR_NEW("Cannot finalize log analytics, error: \"{}\"", error.what());
			return false;
		}
	}

	/**************************
	 * @brief Writes one cached graph without modifying the index or the underlying measurements.
	 *
	 * @param out Destination stream.
	 * @param analytics Finalized rows of the selected scope.
	 * @param minimum Earliest timestamp in this scope.
	 * @param maximum Latest timestamp in this scope.
	 * @param header Writes the scope identifier and counts.
	 *
	 * @return True if the stream accepted the report.
	 *
	 * @test Yes.
	 */
	static FORCE_INLINE [[nodiscard]] bool PrintReport(std::ostream& out, const Analytics& analytics,
		const Timer minimum, const Timer maximum, const auto& header) noexcept
	{
		try {
			header(out);
			out << ", Samples: " << analytics.GetSampleCount() << ", Negative gaps: " << analytics.GetNegativeCount()
				<< '\n';
			if (minimum.Empty()) {
				out << "Min timestamp: N/A, Max timestamp: N/A\n";
			}
			else {
				// Format directly into a fixed buffer so reading a cached report needs no temporary strings.
				const auto writeTimestamp{ [&out](const Timer timestamp) {
					const auto point{ timestamp.GetPoint() };
					const auto day{ std::chrono::floor<std::chrono::days>(point) };
					const std::chrono::year_month_day date{ day };
					const std::chrono::hh_mm_ss time{ point - day };
					std::array<char, sizeof("YYYY-MM-DD hh:mm:ss.nnnnnnnnn") - 1> digits{};
					std::format_to(digits.begin(), "{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:09}",
						static_cast<int32_t>(date.year()), static_cast<uint32_t>(date.month()),
						static_cast<uint32_t>(date.day()), time.hours().count(), time.minutes().count(),
						time.seconds().count(), time.subseconds().count());
					out.write(digits.data(), digits.size());
				} };
				out << "Min timestamp: ";
				writeTimestamp(minimum);
				out << ", Max timestamp: ";
				writeTimestamp(maximum);
				out << '\n';
			}

			return analytics.Print(out);
		}
		catch (const std::exception& error) {
			LOG_ERROR_NEW("Cannot print log analytics, error: \"{}\"", error.what());
			return false;
		}
	}

	template <uint64_t BufferSize, uint64_t SStringSize>
	FORCE_INLINE [[nodiscard]] bool ConstructImpl(SString<SStringSize>& path)
	{
		static_assert(BufferSize >= 128 && ((BufferSize - 1) & BufferSize) == 0,
			"BufferSize must be greater than or equal to 128 and a power of 2");

		if (path.Empty()) [[unlikely]] {
			LOG_WARNING("Empty path");
			return false;
		}

		if (!path.NullTerminate()) [[unlikely]] {
			return false;
		}

		if (!IO::HasPath(path.Get())) [[unlikely]] {
			LOG_WARNING_NEW("Path \"{}\" does not exist", path);
			return false;
		}

		struct stat s;
		if (stat(path.Get().data(), &s) != 0) [[unlikely]] {
			LOG_WARNING_NEW("Failed to get status of path \"{}\"", path);
			return false;
		}

		SString<PATH_MAX_SIZE> fullPath;
		if (S_ISDIR(s.st_mode)) {
			std::vector<std::string> paths;
			if (!IO::List<MSAPI::IO::FileType::Regular>(paths, path.Get())) [[unlikely]] {
				return false;
			}
			// if (!IO::List<MSAPI::IO::FileType::Directory>(paths, path.Get())) [[unlikely]] {
			//     return false;
			// }

			// Stable file order keeps graph node identifiers reproducible across directory scans.
			std::ranges::sort(paths);
			m_trees.reserve(paths.size());
			for (const auto& entry : paths) {
				fullPath = path;
				if ((!path.Get().ends_with('/') && !fullPath.Concatenate("/")) || !fullPath.Concatenate(entry))
					[[unlikely]] {
					return false;
				}

				// if (!ConstructImpl<PATH_MAX_SIZE>(fullPath)) [[unlikely]] {
				// 	return false;
				// }

				Tree tree;
				if (!tree.Parse<BufferSize>(fullPath)) [[unlikely]] {
					return false;
				}

				m_trees.push_back(std::move(tree));
			}

			return true;
		}

		if (!S_ISREG(s.st_mode)) [[unlikely]] {
			return true;
		}

		Tree tree;
		if (!tree.Parse<BufferSize>(path)) [[unlikely]] {
			return false;
		}

		m_trees.push_back(std::move(tree));
		return true;
	}
};

} // namespace MSAPI

#endif // MSAPI_LOG_ANALYZER_INL
