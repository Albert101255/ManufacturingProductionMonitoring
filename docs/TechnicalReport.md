# Technical Report: Manufacturing Production Monitoring System

## 1. Introduction
Modern automotive manufacturing relies on accurate, hour-by-hour visibility across assembly lines and shifts. This project implements a C++17 terminal-based **Manufacturing Production Monitoring System** that records hourly machine outputs, computes shift performance, triggers quality alerts, ranks production lines, compares Linear vs. Binary Search, and exports Excel-compatible CSV reports.

## 2. Problem Definition
A plant operates **5 production lines (`L01`–`L05`)** across **3 eight-hour shifts (`Morning`, `Afternoon`, `Night`)**. Each hourly slot captures: Line ID, Machine ID, Shift, Date, Hour, Target, Actual Production, Accepted Count, Rejected Count, and Downtime (minutes). The system must store and validate these records, compute shift achievement and rejection rates, flag rejection rates strictly above `5%`, rank all five lines, search by `(MachineID, Date, Shift)`, export CSVs, and benchmark search performance.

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
- **CLI & Tests (`main.cpp`, `tests/`):** Interactive 11-option menu and 17-case automated test suite.

## 5. Data Structure Selection and Justification
- `struct ProductionRecord`: Groups 10 hourly attributes with `O(1)` field access.
- `std::vector<ProductionRecord>`: Contiguous dynamic array offering `O(1)` random access (required for Binary Search), amortized `O(1)` append, and optimal cache locality.
- `std::array<std::string, 5>`: Fixed-size representation of the 5 production lines (`L01`–`L05`) with zero heap overhead.
- `std::map<std::tuple<...>, ShiftSummary>`: Deterministic sorted aggregation by `(Date, LineID, Shift)`.
- `std::ofstream` / `std::ifstream`: Buffered standard file I/O for CSV generation and overwrite checks.

(See `docs/DataStructureAnalysis.md` for full advantages, limitations, and complexity tables.)

## 6. Algorithm Design
- **Linear Search:** Scans `records_` sequentially for `(machineId, date, shift)` matches.
- **Binary Search:** Sorts a separate copy by `(machineId, date, shift, hour)` to preserve original insertion order, then runs manual lower-bound binary search to locate the first match in `O(log n)` and collects all `k` matching hourly slots.
- **Selection Sort:** Manually ranks all 5 lines by `totalActual` descending, then `achievementPct` descending, assigning identical ranks to ties.

## 7. Pseudocode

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

## 8. Implementation Details
- Zero global variables; all state is encapsulated in `mpm::ProductionManager`.
- Division-by-zero guards return `0.0` when `totalTarget <= 0` or `totalActual <= 0`.
- Input parsing uses `std::getline` + `std::stringstream` exclusively, avoiding `cin >>` / `getline` newline bugs.
- CSV export implements RFC-4180 quoting/escaping for fields containing `,`, `"`, `\n`, or `\r`.

## 9. Test Cases
All 17 automated test cases (Normal `T-N01..04`, Empty/Invalid `T-E01..04`, Boundary `T-B01..05`, Stress `T-S01..04`) passed (`17 / 17 PASS`). See `docs/TestReport.md` for the full matrix.

## 10. Performance Benchmarking
Measured using `./production_monitor` (Menu Option 8, compiled with `g++ -std=c++17 -O2`, 500 search iterations per dataset, `std::chrono::steady_clock`, compiler optimization prevented via `volatile std::size_t sink`):

| Dataset Size | Linear Avg (us) | Binary Avg (us) | Sort Copy (us) | Speedup (x) | Equivalence |
|---:|---:|---:|---:|---:|---|
| 100 | 2.284 | 1.226 | 121.456 | 1.863 | PASS |
| 1,000 | 9.713 | 1.065 | 1,451.785 | 9.117 | PASS |
| 10,000 | 94.493 | 0.585 | 10,702.155 | 161.432 | PASS |
| 100,000 | 1,957.537 | 2.957 | 126,173.195 | 661.951 | PASS |

## 11. Time and Space Complexity
- **Linear Search:** Best `O(1)`, Average `O(n)`, Worst `O(n)`; Space `O(1)` aux.
- **Binary Search:** Best `O(1)`, Average `O(log n)`, Worst `O(log n)` (plus `O(k)` to copy `k` matches); Space `O(n)` for sorted copy.
- **Selection Sort:** `O(L^2)` where `L = 5` lines; Space `O(1)` aux.
- **Sorting Prerequisite Cost:** `O(n log n)` time and `O(n)` space to build a sorted copy.

## 12. Results and Discussion
At `n = 100`, Linear Search (`2.284 us`) and Binary Search (`1.226 us`) are both near-instantaneous, and the one-time sort cost (`121.456 us`) exceeds a single linear scan. However, by `n = 100,000`, Binary Search (`2.957 us`) is **661.95x faster** than Linear Search (`1,957.537 us`). Amortizing the `126.17 ms` sort cost pays off after roughly ~65 queries (`126,173 / (1,957.5 - 2.96) ≈ 64.6` searches).

## 13. Limitations
- In-memory storage only (no persistent database engine).
- Re-sorting a copy on every interactive binary search trades `O(n log n)` time and `O(n)` memory to keep `records_` in insertion order.

## 14. Conclusion
The system satisfies all functional, algorithmic, validation, testing, and documentation requirements for an academic Data Structures using C++ project, demonstrating measurable `O(n)` vs. `O(log n)` scaling and clean C++17 engineering.
