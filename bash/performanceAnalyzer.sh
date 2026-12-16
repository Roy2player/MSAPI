#!/bin/bash
# Runs an MSAPI test until its elapsed wall time percentiles stabilize.
# The analyzer reports elapsed wall time and linearly interpolated p50, p75, p90, p95, p98 and p99 in nanoseconds across all valid passes.
# Every invocation consumes one attempt. Only valid passes contribute to the statistics.
set -eo pipefail

readonly PERCENTILES=(50 75 90 95 98 99)
readonly WINDOW_COUNT=3
readonly WINDOW_SIZE=${MSAPI_PERF_WINDOW_SIZE:-100}
readonly TOLERANCE_PERCENT=${MSAPI_PERF_TOLERANCE_PERCENT:-5}
readonly MIN_STABLE=${MSAPI_PERF_MIN_STABLE:-6}
readonly MAX_ATTEMPTS=${MSAPI_PERF_MAX_ATTEMPTS:-10000}

# @brief Calculates linearly interpolated percentiles at zero-based ranks (n - 1) * p / 100.
#
# @param mode "window" emits hundredths of a nanosecond for comparison. "summary" reports all successful runs.
# @param samples Elapsed wall times in nanoseconds.
#
# @return Zero on success, nonzero on calculation failure.
#
# @test Yes.
Measure() {
	local mode=$1
	shift
	printf '%s\n' "$@" | LC_ALL=C sort -n | LC_ALL=C awk -v mode="$mode" -v probes="${PERCENTILES[*]}" '
		{ samples[NR - 1] = $1; total += $1 }
		END {
			if (mode == "summary")
				printf "Mean elapsed wall time: %.2f ns\n", total / NR

			count = split(probes, p)
			for (i = 1; i <= count; ++i) {
				rank = (NR - 1) * p[i]
				lower = int(rank / 100)
				weight = rank % 100
				# Integer weights keep exact threshold matches from drifting during comparison.
				value = samples[lower] * 100
				if (weight)
					value += (samples[lower + 1] - samples[lower]) * weight

				if (mode == "summary")
					printf "p%d: %.2f ns\n", p[i], value / 100
				else
					printf "%.0f ", value
			}
		}'
}

# @brief Lists percentiles whose spread exceeds the tolerance relative to their minimum.
#
# @param windows Percentile rows for consecutive, non-overlapping windows.
#
# @return Zero on success, nonzero on calculation failure.
#
# @test Yes.
UnstablePercentiles() {
	printf '%s\n' "$@" | LC_ALL=C awk -v probes="${PERCENTILES[*]}" -v tolerance="$TOLERANCE_PERCENT" '
		BEGIN { count = split(probes, p) }
		{
			for (i = 1; i <= count; ++i) {
				if (NR == 1 || $i < low[i]) low[i] = $i
				if (NR == 1 || $i > high[i]) high[i] = $i
			}
		}
		END {
			for (i = 1; i <= count; ++i) {
				if (low[i] == 0 ? high[i] > 0 : (high[i] - low[i]) * 100 / low[i] > tolerance)
					printf "p%d ", p[i]
			}
		}'
}

# @brief Repeats the test and checks stability only after each complete window.
#
# @param executable Path to the test executable.
#
# @return Zero on stability or one if the attempt limit expires.
#
# @test Yes.
Analyze() {
	local executable=$1
	local passedPattern='^Passed, elapsed wall time: ([0-9]{1,19}) ns$'
	local attempt lastRow status window unstable stableCount
	local failed=0 unexpected=0 isStable=0
	local -a samples=() windows=() outside=()

	echo "Stop when at least $MIN_STABLE of ${#PERCENTILES[@]} percentiles vary by at most $TOLERANCE_PERCENT%" \
		"across the last $WINDOW_COUNT windows of $WINDOW_SIZE passes each."
	for ((attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt)); do
		# MSAPI colors the result word on stdout. A nonzero exit overrides a passing line.
		status=0
		lastRow=$("$executable" | awk 'END { gsub(/\033\[[0-9;]*m/, ""); print }') || status=$?
		if (( status != 0 )) || [[ $lastRow == Failed,* ]]; then
			((++failed))
			echo "Attempt №$attempt: failed (exit $status)"
			continue
		fi

		if [[ ! $lastRow =~ $passedPattern ]]; then
			((++unexpected))
			echo "Attempt №$attempt: unexpected latest line"
			continue
		fi

		samples+=("${BASH_REMATCH[1]}")
		echo "Attempt №$attempt: elapsed wall time: ${BASH_REMATCH[1]} ns"
		if (( ${#samples[@]} % WINDOW_SIZE != 0 )); then
			continue
		fi

		window=$(Measure window "${samples[@]: -WINDOW_SIZE}")
		windows+=("$window")
		if (( ${#windows[@]} < WINDOW_COUNT )); then
			continue
		fi

		unstable=$(UnstablePercentiles "${windows[@]: -WINDOW_COUNT}")
		read -ra outside <<< "$unstable"
		stableCount=$((${#PERCENTILES[@]} - ${#outside[@]}))
		echo "Stable percentiles: $stableCount/${#PERCENTILES[@]}, outside tolerance: ${outside[*]:-none}"
		if (( stableCount >= MIN_STABLE )); then
			isStable=1
			break
		fi
	done

	echo
	if (( isStable )); then
		echo "Stability target reached"
	else
		echo "Attempt limit reached without stability"
	fi

	echo "Total counter      : $((${#samples[@]} + failed + unexpected))"
	echo "Passed counter     : ${#samples[@]}"
	echo "Failed counter     : $failed"
	echo "Unexpected counter : $unexpected"
	echo "Maximum attempts   : $MAX_ATTEMPTS"
	if (( ${#samples[@]} > 0 )); then
		echo "Elapsed wall time across all passes"
		Measure summary "${samples[@]}"
	fi

	(( isStable ))
}

if [[ $# != 1 || ! -f $1 || ! -x $1 ]]; then
	echo "Usage: $0 <test-executable>" >&2
	exit 2
fi

if [[ ! $WINDOW_SIZE =~ ^[1-9][0-9]{0,8}$ || ! $MAX_ATTEMPTS =~ ^[1-9][0-9]{0,8}$ ||
	! $TOLERANCE_PERCENT =~ ^[0-9]+([.][0-9]+)?$ || ! $MIN_STABLE =~ ^[1-6]$ ]]; then

	echo "Expected positive window size and attempt limit, nonnegative tolerance (%) and 1-6 stable percentiles." >&2
	exit 2
fi

EXECUTABLE=$1
if [[ $EXECUTABLE != /* ]]; then
	EXECUTABLE="./$EXECUTABLE"
fi

# Keep logs under perfBashResults even for tests outside the working directory.
RESULT_NAME=$1
if [[ $1 == /* || /$1/ == */../* ]]; then
	RESULT_NAME=${1##*/}
fi

Analyze "$EXECUTABLE"