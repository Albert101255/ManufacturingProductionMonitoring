# Automated Test Report

**Executable:** `./test_runner` (compiled with `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`)  
**Total Executed:** 28 (10 Normal, 5 Empty/Invalid, 8 Boundary, 5 Stress)  
**Total Passed:** 28  
**Total Failed:** 0  

| Test ID | Description | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| `T-N01` | Add valid production record | `L01, M101, Morning, 2026-12-22, 09:00-10:00` | Added, count=1 | Added, count=1 | **PASS** |
| `T-N02` | Calculate shift totals & target achievement | `L01 Morning 2026-12-22` (8 slots) | Target=800, Actual=780, Ach=97.5%, Diff=-20 | Target=800, Actual=780, Ach=97.5%, Diff=-20 | **PASS** |
| `T-N03` | Search valid records (Linear & Binary) | `M101, 2026-12-22, Morning` | 8 matches, Linear == Binary | Linear=8, Binary=8 | **PASS** |
| `T-N04` | Export CSV & verify escaped data row on disk | `MachineID=M1,"01"` -> `reports/test_export_records.csv` | Header & escaped row match RFC-4180 | `L01,"M1,""01""",Morning,2026-12-22,09:00-10:00,100,95,90,5,15` | **PASS** |
| `T-N05` | Distinguish record-level vs shift-level alerts | Slot1=10% (10/100), Slot2=0% (0/300), Shift=2.5% | RecordAlerts=1, ShiftAlerts=0 | RecordAlerts=1, ShiftAlerts=0 | **PASS** |
| `T-N06` | Export Rankings & Alerts CSVs + `fileExists` check | 120 sample records -> rankings & alerts CSVs | Both CSVs valid, `fileExists=true` | Rankings (`1,L02`) & Alerts CSVs verified | **PASS** |
| `T-N07` | End-to-end CLI workflow & overwrite-cancel check | Menu `9->5->6->7(cancel)->11` | Exit=0, all menu outputs & cancel verified | CLI workflow & overwrite-cancel PASS | **PASS** |
| `T-N08` | Export Shift Summaries CSV & auto-create parent dir | 120 sample records -> `reports/auto_created_dir/shift_summaries.csv` | Directory created, Shift Summary CSV valid | Shift Summary CSV & dir creation PASS | **PASS** |
| `T-N09` | Case-insensitive shift normalization | `morning`, `AFTERNOON`, `nIgHt` | Normalized to `Morning`, `Afternoon`, `Night` | All 3 normalized & accepted | **PASS** |
| `T-N10` | Uppercase Machine/Line ID normalization & search | `l01`/`m101` then duplicate `L01`/`M101` | Stored as `L01`/`M101`, dup rejected, search=1 | Normalized, dup rejected, search=1 | **PASS** |
| `T-E01` | Search an empty dataset | Empty vector, `(M101, 2026-12-22, Morning)` | 0 matches, no crash | Linear=0, Binary=0 | **PASS** |
| `T-E02` | Reject empty/whitespace Machine ID | `MachineID="   "` | Rejected with error | Rejected: Machine ID cannot be empty. | **PASS** |
| `T-E03` | Reject invalid calendar dates | `2026-02-29` and `2026-13-01` | Both rejected | Both rejected | **PASS** |
| `T-E04` | Reject negative, inconsistent & duplicate | `actual=-5`, `acc+rej!=actual`, duplicate | Invalid/duplicate rejected, valid accepted | All 4 checks passed | **PASS** |
| `T-E05` | Reject invalid line, shift, slot & negative accepted | `L06`, `Evening`, `Night+09:00-10:00`, `acc=-5` | All 4 invalid inputs rejected | All 4 rejected | **PASS** |
| `T-B01` | Boundary: Exactly 5.00% rejection | `Rejected=5, Actual=100` | 5.00%, Alert=false | Pct=5.000000, Alert=false | **PASS** |
| `T-B02` | Boundary: Just above 5% rejection | `Rejected=5, Actual=95` (5.26%) | >5.00%, Alert=true | Pct=5.263158, Alert=true | **PASS** |
| `T-B03` | Boundary: Zero actual & zero target | `Actual=0, Target=0, Rejected=0` | 0.00% without division by zero | Ach=0.000000, Rej=0.000000 | **PASS** |
| `T-B04` | Boundary: Downtime 0, 60 (valid) and 61 (invalid) | `downtime=0, 60, 61` | 0 & 60 accepted, 61 rejected | 0 & 60 accepted, 61 rejected | **PASS** |
| `T-B05` | Boundary: Rank all 5 production lines (Selection Sort) | Sample dataset across `L01`–`L05` | 5 lines ranked descending by Achievement % | Count=5, Top=L02 | **PASS** |
| `T-B06` | Boundary: Tied production line rankings (`1,1,3,4,4`) | `L01=100, L02=100, L03=50, L04=0, L05=0` | Ranks: `1, 1, 3, 4, 4` | Ranks: `1,1,3,4,4` | **PASS** |
| `T-B07` | Boundary: 64-bit totals avoid 32-bit int overflow | `3 x 1,000,000,000` actual units | `totalActual=3000000000` | `totalActual=3000000000` | **PASS** |
| `T-B08` | Boundary: Zero target with production shows `N/A` | `Target=0, Actual=50` | `AchievementPct=N/A`, `Above Target` | `AchievementPct=N/A` verified | **PASS** |
| `T-S01` | Stress test & search equivalence (100 records) | 100 synthetic records | Equivalence=true, completes cleanly | Lin=0.78351us, Bin=0.51196us, Equiv=true | **PASS** |
| `T-S02` | Stress test & search equivalence (1,000 records) | 1,000 synthetic records | Equivalence=true, completes cleanly | Lin=5.00392us, Bin=0.65152us, Equiv=true | **PASS** |
| `T-S03` | Stress test & search equivalence (10,000 records) | 10,000 synthetic records | Equivalence=true, completes cleanly | Lin=79.1797us, Bin=1.07585us, Equiv=true | **PASS** |
| `T-S04` | Stress test & search equivalence (100,000 records) | 100,000 synthetic records | Equivalence=true, completes cleanly | Lin=1408.25us, Bin=1.61978us, Equiv=true | **PASS** |
| `T-S05` | Bulk `addRecord` 100,000 unique synthetic rows (`O(1)` dedup) | 100,000 generated records | Accepted=100000, no duplicate key wrap | Accepted=100000 | **PASS** |
