# Manufacturing Production Monitoring System

**Course / Domain:** Data Structures Using C++ (Q1 – Level 1 Industry-Oriented Problem Solving)  
**Industry Context:** Automotive Manufacturing  
**Language & Standard:** C++17 (GCC / G++, STL only)

---

## 1. Problem Statement
An automotive manufacturing plant operates **five production lines (`L01`–`L05`)** across **three eight-hour shifts (`Morning`, `Afternoon`, `Night`)** with hourly production targets. This system records hourly machine production metrics, computes shift totals and target achievement, flags quality rejection rates strictly above `5%`, ranks production lines, supports Linear and Binary Search by `(MachineID, Date, Shift)`, exports CSV reports, and benchmarks search performance.

## 2. Project Objectives
- Demonstrate clean C++17 modular design without external dependencies.
- Apply and justify core data structures (`struct`, `std::vector`, `std::array`, `std::fstream`).
- Manually implement **Selection Sort** (line ranking) and **Binary Search** (composite-key lookup) alongside **Linear Search**.
- Enforce strict input validation and boundary-safe arithmetic (zero target, zero actual, 5% threshold, 0–60 min downtime).
- Measure real execution times with `std::chrono` across 100 to 100,000 records.

## 3. Functional Requirements
1. **Store Hourly Records:** Add, view, filter (by line, shift, date), and count `ProductionRecord` entries in `std::vector<ProductionRecord>`.
2. **Shift Totals & Target Achievement:** Aggregate target, actual, accepted, rejected, downtime, achievement %, and production difference; classify as `Above Target`, `On Target`, or `Below Target`.
3. **Rejection Percentage & Quality Alerts:** Compute `(Rejected / Actual) * 100`; trigger alerts strictly when `> 5.0%` (both hourly record-level and aggregated shift-level).
4. **Rank Production Lines:** Rank all 5 lines using manual **Selection Sort** (primary: target achievement % descending; secondary: total actual production descending).
5. **Search by Machine, Date & Shift:** Compare **Linear Search** `O(n)` and manual **Binary Search** `O(log n + k)` on a composite-key sorted copy.
6. **Export CSV:** Export all records, filtered date/shift records, shift summaries, line summaries, and quality alerts with RFC-4180 CSV escaping, automatic parent directory creation, and overwrite confirmation.

> **Night-Shift Date Convention:** Night shifts (`22:00-06:00`), including post-midnight `00:00-06:00` slots, are recorded under the **shift start date** so all 8 hourly slots stay in a single shift summary. Shift input is case-insensitive (`morning` -> `Morning`).

## 4. Technology Used
- **Language:** C++17
- **Compiler:** GCC / G++ (`-std=c++17 -O2 -Wall -Wextra -Wpedantic`)
- **Standard Library:** `<vector>`, `<array>`, `<string>`, `<algorithm>`, `<fstream>`, `<chrono>`, `<iomanip>`, `<map>`, `<sstream>`
- **Build Systems:** `Makefile` and `CMakeLists.txt`

## 5. System Architecture
```
ManufacturingProductionMonitoring/
├── CMakeLists.txt
├── Makefile
├── README.md
├── include/
│   ├── Benchmark.h
│   ├── ProductionManager.h
│   ├── ProductionRecord.h
│   ├── ReportGenerator.h
│   ├── SearchAlgorithms.h
│   ├── SortingAlgorithms.h
│   └── Validation.h
├── src/
│   ├── Benchmark.cpp
│   ├── ProductionManager.cpp
│   ├── ReportGenerator.cpp
│   ├── SearchAlgorithms.cpp
│   ├── SortingAlgorithms.cpp
│   ├── Validation.cpp
│   └── main.cpp
├── tests/
│   ├── test_cases.h
│   ├── test_cases.cpp
│   └── test_main.cpp
├── data/
│   └── sample_data.csv
├── reports/
└── docs/
    ├── AlgorithmAnalysis.md
    ├── DataStructureAnalysis.md
    ├── Requirements.md
    ├── TechnicalReport.md
    └── TestReport.md
```

## 6. Data Structures & Algorithms Summary
- **`struct ProductionRecord`**: Models one machine's hourly production slot.
- **`std::vector<ProductionRecord>`**: Dynamic contiguous storage for hourly records.
- **`std::array<std::string, 5>`**: Fixed-size representation of the 5 production lines (`L01`–`L05`).
- **`std::ofstream` / `std::ifstream`**: Standard file streams for CSV export and existence checks.
- **Linear Search**: Sequential scan over unsorted records (`O(n)` worst-case).
- **Binary Search**: Manual lower-bound binary search over a composite-key sorted copy (`O(log n)` lookup + `O(k)` match collection).
- **Selection Sort**: Manual in-place sorting for ranking the 5 production lines (`O(L^2)` where `L = 5`).

## 7. Build & Execution Instructions

### Using Make
```bash
make
./production_monitor
```

### Using CMake
```bash
cmake -B build
cmake --build build
./build/production_monitor
```

### Running Automated Tests
```bash
make test
# or with CMake:
./build/test_runner
```

## 8. Main Menu Overview
1. **Add Production Record** – Guided entry with 11-rule validation.
2. **View All Production Records** – Display all records or filter by Line, Shift, or Date.
3. **Search Production Records** – Linear Search, Binary Search, or side-by-side comparison.
4. **Generate Shift Production Report** – Aggregated shift metrics with optional filters.
5. **View Production Line Rankings** – Manual Selection Sort ranking across all 5 lines.
6. **View Quality Rejection Alerts** – Separate hourly record-level and shift-level alerts (`> 5%`).
7. **Export Production Data to CSV** – Export records, summaries, or alerts to CSV.
8. **Run Search Performance Benchmark** – Benchmark 100, 1,000, 10,000, and 100,000 synthetic records.
9. **Load Sample Dataset** – Loads 20 realistic records covering `L01`–`L05` and all 3 shifts.
10. **View Application Statistics** – Displays vector size/capacity and overall factory metrics.
11. **Exit** – Cleanly terminates the application.

## 9. Sample Input & Output
**Sample Input Record:**
- Line ID: `L01`, Machine ID: `M101`, Shift: `Morning`, Date: `2026-12-22`, Hour: `09:00-10:00`
- Target: `100`, Actual: `95`, Accepted: `90`, Rejected: `5`, Downtime: `15`

**Shift Summary Output (`L01`, `Morning`, `2026-12-22`, 8 hourly slots):**
- Total Target: `800`, Total Actual: `780`, Achievement: `97.50%`, Production Difference: `-20` (`Below Target`)

## 10. Known Limitations
- Data is stored in-memory during runtime; persistence is achieved via CSV export rather than a database.
- Interactive binary search creates a sorted copy (`O(n log n)` time, `O(n)` space) on demand to preserve insertion order.
- Terminal UI is designed for standard UTF-8/ASCII consoles with at least 120 columns for wide report tables.
