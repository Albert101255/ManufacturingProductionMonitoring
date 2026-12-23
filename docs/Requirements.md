# Requirements Checklist

All mandatory requirements from the official problem statement and acceptance criteria are tracked below:

- [x] **Five Production Lines:** Fixed-size `std::array<std::string, 5>` (`L01`–`L05`) in `include/ProductionRecord.h`.
- [x] **Three Shifts & Eight Hourly Slots:** `Morning` (`06:00-14:00`), `Afternoon` (`14:00-22:00`), `Night` (`22:00-06:00`), 8 hourly slots each.
- [x] **Store & Display Hourly Records:** `std::vector<ProductionRecord>` with add, view all, filter by line/shift/date, and total count.
- [x] **Input Validation (11 Rules):** Line ID, non-empty Machine ID, Shift, valid calendar Date, valid hourly slot, non-negative quantities, `Accepted + Rejected == Actual`, Downtime `0..60`, malformed input handling, duplicate prevention.
- [x] **Shift Totals & Target Achievement:** Calculates totals, `(Actual / Target) * 100`, `Actual - Target`, safe zero-target handling, and `Above Target` / `On Target` / `Below Target` status.
- [x] **Rejection Percentage & Quality Alerts:** `(Rejected / Actual) * 100`, safe zero-actual handling, strict `> 5%` rule, separate hourly record-level and aggregated shift-level alerts.
- [x] **Rank Production Lines:** Manual **Selection Sort** ranking all 5 lines by target achievement % (desc) then total actual production (desc), with consistent tie handling.
- [x] **Linear & Binary Search:** Composite key `(MachineID, Date, Shift)`, manual lower-bound Binary Search over a sorted copy preserving original order, retrieving all matching hourly slots, and verifying equivalence.
- [x] **CSV Export:** All records, date-filtered, shift-filtered, shift summaries, line summaries, and quality alerts with RFC-4180 escaping, automatic parent directory creation, and overwrite confirmation.
- [x] **Performance Benchmarking:** `std::chrono` benchmarks across 100, 1,000, 10,000, and 100,000 synthetic records with separate sort timing and compiler-optimization prevention.
- [x] **Automated Testing:** 10 normal, 5 empty/invalid, 8 boundary, and 5 stress tests (`28 / 28` PASS).
- [x] **Technical Documentation:** `README.md`, `TechnicalReport.md`, `DataStructureAnalysis.md`, `AlgorithmAnalysis.md`, `TestReport.md`, `BugReport.md`.
