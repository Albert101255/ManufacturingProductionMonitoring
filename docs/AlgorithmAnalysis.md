# Algorithm Design and Complexity Analysis

---

## 1. Linear Search (`linearSearchRecords`)
- **Why it is used:** Searches unsorted `std::vector<ProductionRecord>` directly without requiring a pre-sorted copy.
- **How it works:** Iterates sequentially from index `0` to `n - 1`, checking whether `machineId`, `date`, and `shift` all match the `SearchKey`. Every matching record is appended to the result vector.
- **Advantages:** Works on unsorted data; `O(1)` auxiliary space; zero preprocessing cost for single ad-hoc queries.
- **Limitations:** Scans the entire dataset even when no records match.
- **Time Complexity:**
  - Best Case: `Θ(n)` (since this implementation collects **all** matching records, it always inspects all `n` elements even if the first record matches; a single-match variant could terminate in `O(1)`).
  - Average Case: `Θ(n)`
  - Worst Case: `Θ(n)`
- **Space Complexity:** `O(1)` auxiliary (excluding `O(k)` output vector for `k` matches).

## 2. Binary Search (`binarySearchRecords`)
- **Why it is used:** Demonstrates logarithmic-time lookup over large production datasets using a composite key `(MachineID, Date, Shift)`.
- **Sorting Prerequisite:** Binary search **requires** the target collection to be sorted by the exact same composite key `(machineId, date, shift)` used during comparison. Applying binary search to unsorted data produces undefined/incorrect results. To preserve the original `records_` order, `prepareSortedCopyForBinarySearch` creates a sorted copy (`O(n log n)` time, `O(n)` space).
- **How it works:**
  1. Uses manual lower-bound binary search (`left = 0`, `right = n`, `mid = left + (right - left) / 2`) to locate the first index where `record >= key` in `O(log n)` comparisons.
  2. Scans forward from `left` while `record == key` to collect **all** matching hourly slots (`O(k)` for `k` matches).
- **Advantages:** `O(log n)` search time scales effortlessly to 100,000+ records (observed ~1,987x speedup over Linear Search at `n = 100,000` in the `TechnicalReport.md` benchmark run).
- **Limitations:** Requires `O(n log n)` sorting preprocessing and `O(n)` extra memory for the sorted copy if the primary vector must remain unsorted.
- **Time Complexity:**
  - Best Case: `Θ(log n)` for the lower-bound search phase on nontrivial datasets (the `while (left < right)` loop always converges to the first matching position), plus `O(k)` to collect `k` matches.
  - Average Case: `Θ(log n)` to locate key (`O(log n + k)` to return all `k` matches).
  - Worst Case: `Θ(log n)` to locate key (`O(log n + k)` to return all `k` matches).
- **Space Complexity:** `O(1)` auxiliary during search; `O(n)` for the sorted copy.

## 3. Selection Sort (`selectionSortLineRankings`)
- **Why it is used:** Manually ranks the five production lines (`L01`–`L05`) without delegating to `std::sort`.
- **How it works:** For each position `i` from `0` to `n - 1`, scans `j = i + 1 .. n - 1` to find the highest-ranked line according to:
  1. `achievementPct` descending (primary — ensures fair comparison across lines with different target capacities)
  2. `totalActual` descending (secondary)
  3. `lineId` ascending (deterministic tie-breaker)
  Swaps `rankings[i]` with `rankings[bestIdx]`, then assigns consistent ranks (tied lines share the same rank).
- **Advantages:** Simple, deterministic, minimal swaps (`O(L)` swaps), no extra heap memory.
- **Limitations:** `O(L^2)` comparisons; unsuitable for very large arrays, but ideal for `L = 5` production lines (only `5 * 4 / 2 = 10` comparisons).
- **Time Complexity:** Best `O(L^2)`, Average `O(L^2)`, Worst `O(L^2)` (with `L = 5`, constant `O(1)`).
- **Space Complexity:** `O(1)` auxiliary (in-place).

## 4. Line Ranking Aggregation (`computeLineRankings`)
- **How it works:** Before calling `selectionSortLineRankings`, `computeLineRankings` iterates over the `L = 5` production lines and scans `records_` to accumulate each line's totals, achievement %, and rejection %.
- **Time Complexity:** `O(L × n)` for aggregation + `O(L²)` for Selection Sort (`O(L × n + L²)` total). With large `n` and fixed `L = 5`, the aggregation scan dominates runtime.
- **Space Complexity:** `O(L)` (`O(1)` constant for 5 lines).
