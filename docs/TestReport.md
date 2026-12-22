# Automated Test Report

**Executable:** `./test_runner` (compiled with `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`)  
**Total Executed:** 17  
**Total Passed:** 17  
**Total Failed:** 0  

| Test ID | Description | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| `T-N01` | Add valid production record | `L01, M101, Morning, 2026-12-22, 09:00-10:00` | Added, count=1 | Added, count=1 | **PASS** |
| `T-N02` | Calculate shift totals & target achievement | `L01 Morning 2026-12-22` (8 slots) | Target=800, Actual=780, Ach=97.5%, Diff=-20 | Target=800, Actual=780, Ach=97.5%, Diff=-20 | **PASS** |
| `T-N03` | Search valid records (Linear & Binary) | `M101, 2026-12-22, Morning` | 8 matches, Linear == Binary | Linear=8, Binary=8 | **PASS** |
| `T-N04` | Export CSV with header & RFC-4180 escaping | 20 sample records | Exported=true, valid header & escaping | Exported=true, header verified | **PASS** |
| `T-E01` | Search an empty dataset | Empty vector, `(M101, 2026-12-22, Morning)` | 0 matches, no crash | Linear=0, Binary=0 | **PASS** |
| `T-E02` | Reject empty/whitespace Machine ID | `MachineID="   "` | Rejected with error | Rejected: Machine ID cannot be empty. | **PASS** |
| `T-E03` | Reject invalid calendar dates | `2026-02-29` and `2026-13-01` | Both rejected | Both rejected | **PASS** |
| `T-E04` | Reject negative, inconsistent & duplicate | `actual=-5`, `acc+rej!=actual`, duplicate | Invalid/duplicate rejected, valid accepted | All 4 checks passed | **PASS** |
| `T-B01` | Boundary: Exactly 5.00% rejection | `Rejected=5, Actual=100` | 5.00%, Alert=false | Pct=5.000000, Alert=false | **PASS** |
| `T-B02` | Boundary: Just above 5% rejection | `Rejected=5, Actual=95` (5.26%) | >5.00%, Alert=true | Pct=5.263158, Alert=true | **PASS** |
| `T-B03` | Boundary: Zero actual & zero target | `Actual=0, Target=0, Rejected=0` | 0.00% without division by zero | Ach=0.000000, Rej=0.000000 | **PASS** |
| `T-B04` | Boundary: Downtime 0, 60 (valid) and 61 (invalid) | `downtime=0, 60, 61` | 0 & 60 accepted, 61 rejected | 0 & 60 accepted, 61 rejected | **PASS** |
| `T-B05` | Boundary: Rank all 5 production lines (Selection Sort) | Sample dataset across `L01`–`L05` | 5 lines ranked descending by Actual | Count=5, Top=L01 | **PASS** |
| `T-S01` | Stress test & search equivalence (100 records) | 100 synthetic records | Equivalence=true, completes cleanly | Lin=0.76476us, Bin=1.13362us, Equiv=true | **PASS** |
| `T-S02` | Stress test & search equivalence (1,000 records) | 1,000 synthetic records | Equivalence=true, completes cleanly | Lin=7.84195us, Bin=0.49415us, Equiv=true | **PASS** |
| `T-S03` | Stress test & search equivalence (10,000 records) | 10,000 synthetic records | Equivalence=true, completes cleanly | Lin=216.906us, Bin=0.59338us, Equiv=true | **PASS** |
| `T-S04` | Stress test & search equivalence (100,000 records) | 100,000 synthetic records | Equivalence=true, completes cleanly | Lin=1745.74us, Bin=1.75243us, Equiv=true | **PASS** |
