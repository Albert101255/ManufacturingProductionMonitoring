# Data Structure Selection and Justification

This document analyzes every primary data structure used in the **Manufacturing Production Monitoring System**.

---

## 1. `struct ProductionRecord`
- **Why it is used:** Groups all 10 heterogeneous attributes of a single machine's hourly production slot (`lineId`, `machineId`, `shift`, `date`, `hour`, `target`, `actual`, `accepted`, `rejected`, `downtimeMinutes`) into one cohesive value type.
- **How it works:** Allocates fields contiguously in memory within each record object, enabling direct member access and clean pass-by-const-reference semantics.
- **Advantages:** Type safety, zero heap indirection for numeric fields, readable code, easy serialization to CSV.
- **Limitations:** Fixed schema at compile time; adding new attributes requires recompiling.
- **Time Complexity:** Field access is `O(1)`.
- **Space Complexity:** `O(1)` per record (fixed number of scalar/string fields).

## 2. `std::vector<ProductionRecord>`
- **Why it is used:** Stores an arbitrary number of hourly production records that grow dynamically as operators enter data or load datasets.
- **How it works:** Maintains a dynamically resized contiguous heap array. Appending via `push_back` is amortized `O(1)`, and contiguous layout maximizes CPU cache locality during linear scans and sorting.
- **Advantages:** `O(1)` random access by index (essential for Binary Search), cache-friendly iteration, automatic memory management, `O(1)` `size()`.
- **Limitations:** Occasional `O(n)` reallocation on capacity growth; `O(n)` middle insertion/deletion (not needed in append-only monitoring logs).
- **Time Complexity:** Append `O(1)` amortized; random access `O(1)`; linear scan `O(n)`.
- **Space Complexity:** `O(n)` for `n` stored records.

## 3. `std::array<std::string, 5>`
- **Why it is used:** Represents the factory's **exactly five** fixed production lines (`L01`–`L05`), three shifts (`Morning`, `Afternoon`, `Night`), and eight hourly slots per shift.
- **How it works:** Fixed-size stack/static container with compile-time bounds (`std::size_t`), avoiding dynamic heap allocation for constant factory topology.
- **Advantages:** Zero dynamic allocation overhead, compile-time size guarantee, STL iterator compatibility (`std::find`).
- **Limitations:** Cannot grow at runtime if the plant adds a 6th line without updating `NUM_PRODUCTION_LINES`.
- **Time Complexity:** Index access `O(1)`; validation lookup `O(L)` where `L = 5` (`O(1)` constant).
- **Space Complexity:** `O(1)` (fixed 5 elements).

## 4. `std::map<std::tuple<std::string, std::string, std::string>, ShiftSummary>` (Reporting Aggregation)
- **Why it is used:** Groups hourly records by `(Date, LineID, Shift)` when generating shift-level summaries and shift-level quality alerts.
- **How it works:** Balanced red-black tree keyed by the 3-tuple `(date, lineId, shift)`, accumulating totals in a single pass over `records_`.
- **Advantages:** Deterministic sorted output by date, line, and shift; no hash-collision edge cases.
- **Limitations:** `O(log S)` per insertion where `S` is the number of distinct shifts.
- **Time Complexity:** `O(n log S)` to aggregate `n` records into `S` shifts.
- **Space Complexity:** `O(S)` for `S` shift summaries.

## 5. `std::unordered_set<std::string>` (Duplicate Key Index)
- **Why it is used:** Enforces uniqueness on `(MachineID, Date, Shift, Hour)` during `addRecord` in `O(1)` average time instead of scanning `records_` in `O(n)` (which made bulk insertion `O(n^2)`).
- **How it works:** Stores a composite key string (`machineId + '\x1F' + date + '\x1F' + shift + '\x1F' + hour`) in a hash table (`recordKeys_`), cleared alongside `records_` in `clearRecords()`.
- **Advantages:** `O(1)` average duplicate detection; scales linearly (`O(n)`) for 100,000+ bulk insertions.
- **Limitations:** `O(n)` extra memory for the hash table and key strings; average-case `O(1)` assumes low hash collisions.
- **Time Complexity:** `O(1)` average lookup and insertion (`O(n)` worst-case on pathological hash collisions).
- **Space Complexity:** `O(n)` for `n` stored keys.

## 6. C++ File Streams (`std::ofstream` / `std::ifstream`)
- **Why it is used:** Exports production records, line rankings, and quality alerts to Excel/LibreOffice-compatible CSV files, and checks file existence before overwriting.
- **How it works:** Buffered character I/O streams writing comma-separated rows with RFC-4180 quoting/escaping.
- **Advantages:** Standard C++17, portable, buffered for high throughput, explicit error state checking (`is_open()`, `good()`).
- **Limitations:** Sequential text format; not indexed for random-access queries.
- **Time Complexity:** `O(n)` to write `n` records.
- **Space Complexity:** `O(1)` auxiliary buffer space.

---

## 7. Candidate Data Structures Comparison (Chosen vs. Rejected Alternatives)

| Role | Candidate Options | Chosen | Why Chosen / Why Alternatives Rejected |
|---|---|---|---|
| **Hourly Record Store** | `std::vector<ProductionRecord>`, `std::list<ProductionRecord>`, raw C-style array | `std::vector<ProductionRecord>` | `std::vector` provides `O(1)` random access (required by Binary Search) and contiguous cache locality. `std::list` has `O(n)` indexing (incompatible with `O(log n)` Binary Search) and per-node heap overhead. Raw C-style arrays have fixed capacity and require manual `new[]`/`delete[]` resizing. |
| **Duplicate Key Index** | `std::unordered_set<std::string>`, linear scan on `std::vector`, `std::set<std::string>` | `std::unordered_set<std::string>` | `std::unordered_set` gives `O(1)` average duplicate checks during `addRecord`, turning 100,000-row bulk loading from `O(n^2)` (~12 s) into `O(n)` (< 0.2 s). A linear vector scan is `O(n)` per insert, and `std::set` adds `O(log n)` tree-balancing overhead when ordering isn't needed. |
| **Fixed Plant Topology** | `std::array<std::string, 5>`, `std::vector<std::string>`, C-style `const char*[]` | `std::array<std::string, 5>` | The plant has exactly 5 lines (`L01`–`L05`) and 3 shifts (`Morning`, `Afternoon`, `Night`). `std::array` enforces compile-time size with zero heap allocation while supporting STL algorithms (`std::find`). |
| **Shift Aggregation** | `std::map<tuple, ShiftSummary>`, `std::unordered_map<tuple, ShiftSummary>` | `std::map<tuple, ShiftSummary>` | `std::map` produces deterministic, chronologically sorted `(Date, LineID, Shift)` reports without custom tuple hashers. `std::unordered_map` offers `O(1)` average lookup but yields unordered output and requires writing a custom `std::hash` for `std::tuple`. |
