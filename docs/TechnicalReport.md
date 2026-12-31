# Technical Report: Manufacturing Production Monitoring System

**Student Name:** Abraham Albert R  
**Register Number:** 310625104601  
**Section:** C  
**Course:** Data Structures Using C++ (Level 1 – Question 1)  

## 1. Introduction
Modern automotive manufacturing relies on accurate, hour-by-hour visibility across assembly lines and shifts. This project implements a C++17 terminal-based **Manufacturing Production Monitoring System** that records hourly machine outputs, computes shift performance, triggers quality alerts, ranks production lines, compares Linear vs. Binary Search, and exports Excel-compatible CSV reports.

## 2. Problem Definition
A plant operates **5 production lines (`L01`–`L05`)** across **3 eight-hour shifts (`Morning`, `Afternoon`, `Night`)**. Each hourly slot captures: Line ID, Machine ID, Shift, Date, Hour, Target, Actual Production, Accepted Count, Rejected Count, and Downtime (minutes). Night-shift records (`22:00-06:00`, including post-midnight `00:00-06:00` slots) are keyed to their **shift start date** so all 8 hours of a shift aggregate into a single shift summary. The system must store and validate these records, compute shift achievement and rejection rates, flag rejection rates strictly above `5%`, rank all five lines, search by `(MachineID, Date, Shift)`, export CSVs, and benchmark search performance.

## 3. Requirements Analysis
- **Functional:** Record storage & filtering; shift totals & target achievement; record-level and shift-level quality alerts (`> 5%`); manual Selection Sort ranking; Linear and manual Binary Search; CSV export.
- **Non-Functional:** C++17 standard library only; zero crashes on malformed input; deterministic validation; reproducible `std::chrono` benchmarks.

## 4. System Design
The application follows a modular layered architecture:
- **Data Model (`ProductionRecord.h`):** Defines `ProductionRecord`, `ShiftSummary`, `LineRanking`, `QualityAlert`, and factory constants.
- **Validation (`Validation.h/.cpp`):** Enforces all 11 business/data-integrity rules and safe `std::getline`-based terminal input.
- **Core Manager (`ProductionManager.h/.cpp`):** Manages `std::vector<ProductionRecord>`, computes shift summaries, alerts, and line rankings.
- **Algorithms (`SearchAlgorithms.h/.cpp`, `SortingAlgorithms.h/.cpp`):** Implements Linear Search, manual Binary Search, and manual Selection Sort.
- **Reporting & Benchmarking (`ReportGenerator.h/.cpp`, `Benchmark.h/.cpp`):** Handles CSV export and `std::chrono` performance benchmarks.
- **CLI & Tests (`main.cpp`, `tests/`):** Interactive 11-option menu and 28-case automated test suite.

## 5. Data Structure Selection and Justification
- `struct ProductionRecord`: Groups 10 hourly attributes with `O(1)` field access.
- `std::vector<ProductionRecord>`: Contiguous dynamic array offering `O(1)` random access (required for Binary Search), amortized `O(1)` append, and optimal cache locality.
- `std::array<std::string, 5>`: Fixed-size representation of the 5 production lines (`L01`–`L05`) with zero heap overhead.
- `std::unordered_set<std::string>`: Indexes `(machineId, date, shift, hour)` keys for average `O(1)` duplicate detection, using `O(n)` extra space.
- `std::map<std::tuple<...>, ShiftSummary>`: Deterministic sorted aggregation by `(Date, LineID, Shift)`.
- `std::ofstream` / `std::ifstream`: Buffered standard file I/O for CSV generation and overwrite checks.

(See `docs/DataStructureAnalysis.md` for full advantages, limitations, and complexity tables.)

## 6. Algorithm Design
- **Linear Search:** Scans `records_` sequentially for `(machineId, date, shift)` matches.
- **Binary Search:** Sorts a separate copy by `(machineId, date, shift, hour)` to preserve original insertion order, then runs manual lower-bound binary search to locate the first match in `O(log n)` and collects all `k` matching hourly slots.
- **Selection Sort:** Manually ranks all 5 lines by `achievementPct` descending, then `totalActual` descending, assigning identical ranks to ties.

## 7. Pseudocode

### Linear Search (All Matches)
```text
FUNCTION linearSearchRecords(records, key):
    matches <- empty list
    FOR EACH rec IN records:
        IF rec.machineId == key.machineId AND
           rec.date == key.date AND
           rec.shift == key.shift:
            APPEND rec TO matches
    RETURN matches
```

### Manual Binary Search (All Matches)
```text
FUNCTION binarySearchRecords(sortedRecords, key):
    left <- 0
    right <- length(sortedRecords)
    WHILE left < right:
        mid <- left + (right - left) / 2
        IF compareRecordToKey(sortedRecords[mid], key) < 0:
            left <- mid + 1
        ELSE:
            right <- mid
    matches <- empty list
    FOR idx FROM left TO length(sortedRecords) - 1:
        IF compareRecordToKey(sortedRecords[idx], key) != 0:
            BREAK
        APPEND sortedRecords[idx] TO matches
    RETURN matches
```

### Manual Selection Sort (Line Rankings)
```text
FUNCTION selectionSortLineRankings(rankings):
    n <- length(rankings)
    FOR i FROM 0 TO n - 1:
        bestIdx <- i
        FOR j FROM i + 1 TO n - 1:
            IF compareLineRankings(rankings[j], rankings[bestIdx]):
                bestIdx <- j
        SWAP rankings[i], rankings[bestIdx]
    FOR i FROM 0 TO n - 1:
        IF i > 0 AND tiedWithPrevious(rankings[i], rankings[i - 1]):
            rankings[i].rank <- rankings[i - 1].rank
        ELSE:
            rankings[i].rank <- i + 1
```

### Shift Summary Aggregation
```text
FUNCTION getShiftSummaries(records, filterDate, filterLine, filterShift):
    summaryMap <- empty ordered map keyed by (date, lineId, shift)
    FOR EACH rec IN records:
        IF filters do not match rec:
            CONTINUE
        entry <- summaryMap[(rec.date, rec.lineId, rec.shift)]
        entry.recordCount   += 1
        entry.totalTarget   += rec.target
        entry.totalActual   += rec.actual
        entry.totalAccepted += rec.accepted
        entry.totalRejected += rec.rejected
        entry.totalDowntime += rec.downtimeMinutes
    FOR EACH (key, entry) IN summaryMap:
        entry.achievementPct <- (entry.totalTarget > 0) ? (entry.totalActual * 100.0 / entry.totalTarget) : 0.0
        entry.productionDiff <- entry.totalActual - entry.totalTarget
        entry.rejectionPct   <- (entry.totalActual > 0) ? (entry.totalRejected * 100.0 / entry.totalActual) : 0.0
        entry.alertTriggered <- (entry.rejectionPct > 5.0)
    RETURN list of values from summaryMap
```

## 8. Implementation Details
- Zero global variables; all state is encapsulated in `mpm::ProductionManager`.
- 64-bit `long long` integer accumulators are used for aggregated totals (`totalTarget`, `totalActual`, `totalAccepted`, `totalRejected`, `totalDowntime`, `productionDiff`) in `ShiftSummary`, `LineRanking`, and application statistics, and `accepted + rejected == actual` validation is overflow-safe.
- Division-by-zero guards return `0.0` internally when `totalTarget <= 0` or `totalActual <= 0`; for zero-target shifts (`totalTarget <= 0`), Achievement % is displayed and exported as `N/A` instead of `0.00%`.
- Input parsing uses `std::getline` + `std::stringstream` exclusively, avoiding `cin >>` / `getline` newline bugs.
- CSV export implements RFC-4180 quoting/escaping for fields containing `,`, `"`, `\n`, or `\r`.

## 9. Test Cases
All 28 automated test cases (10 Normal `T-N01..10`, 5 Empty/Invalid `T-E01..05`, 8 Boundary `T-B01..08`, 5 Stress `T-S01..05`) passed (`28 / 28 PASS`). See `docs/TestReport.md` for the full matrix.

## 10. Performance Benchmarking
Measured using `./production_monitor` (Menu Option 8, compiled with `g++ -std=c++17 -O2`, 500 search iterations per dataset, `std::chrono::steady_clock`, compiler optimization prevented via `volatile std::size_t sink`). Raw data saved to `reports/benchmark_results.csv`.

### Execution Time Benchmark

| Dataset Size | Linear Avg (us) | Binary Avg (us) | Sort Copy (us) | Single-Query Binary (us) | Repeated-Query Speedup (x) | Equivalence |
|---:|---:|---:|---:|---:|---:|---|
| 100 | 1.018 | 0.667 | 57.621 | 58.288 | 1.527 | PASS |
| 1,000 | 7.451 | 0.827 | 770.970 | 771.797 | 9.008 | PASS |
| 10,000 | 116.196 | 0.756 | 10,655.580 | 10,656.336 | 153.648 | PASS |
| 100,000 | 1,594.999 | 0.710 | 119,950.810 | 119,951.520 | 2,246.870 | PASS |

### Memory Footprint Benchmark (`sizeof(ProductionRecord) = 184 bytes`)

| Dataset Size | Dataset Mem (KB) | Linear Aux (KB) | Sorted Copy (KB) | Total Binary Mem (KB) |
|---:|---:|---:|---:|---:|
| 100 | 17.97 | 0.00 | 17.97 | 35.94 |
| 1,000 | 179.69 | 0.00 | 179.69 | 359.38 |
| 10,000 | 1,796.88 | 0.00 | 1,796.88 | 3,593.75 |
| 100,000 | 17,968.75 | 0.00 | 17,968.75 | 35,937.50 |

![Linear vs Binary Search and Sort Overhead Benchmark](benchmark_graph.png)
*Figure 1: Search and sort overhead benchmark generated from `reports/benchmark_results.csv` (Menu Option 8). Left: log-scale comparison of Linear Search (unsorted), Binary Search (pre-sorted), and one-time Sort Copy cost across 100–100,000 records. Right: cumulative time at `n = 100,000` showing Binary Search breaking even after ~76 queries.*

> **Note on Duplicate-Key Index Memory:** The table above measures the `std::vector<ProductionRecord>` dataset and sorted copy used by the search benchmark; it **excludes** the `std::unordered_set<std::string>` duplicate-key index (`recordKeys_`) maintained by `ProductionManager` during live insertion (`O(n)` extra memory).

> **Important Distinction (Single Search vs. Repeated Searches):**  
> - **Linear search does not require sorted input:** It scans `records_` directly with zero preprocessing cost and `0.00 KB` auxiliary memory.  
> - **Binary search requires sorted data, and sorting has an upfront cost:** Building the sorted copy takes `O(n log n)` time (`119,950.810 us` at `n = 100,000`) and doubles memory (`35,937.50 KB` vs `17,968.75 KB`).  
> - **Search-time comparisons must account for sort cost where appropriate:** For a **single ad-hoc search**, Binary Search (`119,950.810 + 0.710 = 119,951.520 us`) is **~75.2x slower** than a single Linear Search (`1,594.999 us`). For **repeated queries** on a pre-sorted dataset, Binary Search takes `0.710 us` vs. `1,594.999 us` (**2,246.87x faster per query**).

## 11. Time and Space Complexity
- **Linear Search:** Best `Θ(n)`, Average `Θ(n)`, Worst `Θ(n)` (collects all matching records, so it always inspects the entire vector); Space `O(1)` aux.
- **Binary Search:** Search phase `Θ(log n)` in Best, Average, and Worst cases (manual lower-bound binary search always converges to the first matching index), Total `O(log n + k)` to copy `k` matches; Space `O(n)` for sorted copy.
- **Selection Sort:** `O(L^2)` where `L = 5` lines; Space `O(1)` aux.
- **Sorting Prerequisite Cost:** `O(n log n)` time and `O(n)` space to build a sorted copy.

## 12. Results and Discussion
For a **single** query on unsorted records, Linear Search is always faster because it avoids the `O(n log n)` sorting overhead (`1,594.999 us` vs. `119,951.520 us` total at `n = 100,000`) and uses `0.00 KB` auxiliary memory. However, for **repeated** queries on a static or infrequently updated dataset, Binary Search's `O(log n)` lookup (`0.710 us` at `n = 100,000`) quickly amortizes the `119.95 ms` sort cost: breaking even after roughly **76 queries** (`119,950.810 / (1,594.999 - 0.710) ≈ 75.24`), at the cost of `17,968.75 KB` additional memory for the sorted copy.

## 13. Limitations
- In-memory storage only (no persistent database engine).
- Re-sorting a copy on every interactive binary search trades `O(n log n)` time and `O(n)` memory to keep `records_` in insertion order.

## 14. Conclusion
The system satisfies all functional, algorithmic, validation, testing, and documentation requirements for an academic Data Structures using C++ project, demonstrating measurable `O(n)` vs. `O(log n)` scaling and clean C++17 engineering.
