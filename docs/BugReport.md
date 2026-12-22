# Bug & QA Audit Report

This document records the defects identified during QA testing of the **Manufacturing Production Monitoring System**, their root causes, observed impact, implemented fixes, and verification results.

---

## BUG-001: Infinite Loop on Standard Input EOF (`Ctrl+D` / Closed Pipe)

- **Severity:** High (Process Hang / Unresponsive CLI)
- **Affected Files:**
  - `include/Validation.h`
  - `src/Validation.cpp` (`promptLine`, `promptNonEmptyLine`, `promptInt`)
  - `src/main.cpp` (`main`)

### Root Cause
In `src/Validation.cpp`, `promptLine()` handled `std::getline(std::cin, input)` failure by unconditionally calling `std::cin.clear()` and returning `""`:

```cpp
if (!std::getline(std::cin, input)) {
    std::cin.clear();
    return "";
}
```

When `std::cin` reached End-Of-File (`std::cin.eof() == true`, such as pressing `Ctrl+D` in a terminal or piping finite input into `./production_monitor`), `std::cin.clear()` cleared the `eofbit` flag and returned `""`. The callers `promptNonEmptyLine()` and `promptInt()` both run `while (true)` retry loops that reject empty strings, causing them to call `promptLine()` again immediately on an already-exhausted stream.

### What It Caused
1. **Infinite Error Loop:** The program printed `[Error] Input cannot be empty. Please try again.` or `[Error] Please enter a valid integer.` indefinitely at 100% CPU until killed with `Ctrl+C` or `SIGKILL`.
2. **Broken Automated/Piped CLI Usage:** Any scripted test or pipe that ended before selecting menu option `11` (`Exit`) hung forever instead of terminating cleanly.

### Fix Applied
1. Added `mpm::InputEofException` (inheriting `std::runtime_error`) in `include/Validation.h`.
2. Updated `promptLine()` in `src/Validation.cpp` to check `if (std::cin.eof()) { throw InputEofException(); }` before calling `std::cin.clear()`.
3. Wrapped the main menu loop in `src/main.cpp` with a `try / catch (const mpm::InputEofException&)` block that prints `[Info] End of input reached. Exiting cleanly.` and returns `0`.

### Verification
- **Command:** `printf "1\n" | ./production_monitor`
- **Result:** Printed the Add Production Record prompt, detected EOF on the next read, printed `[Info] End of input reached. Exiting cleanly.`, and exited with status `0`.

---

## Additional QA Audits & Edge-Case Verification

During QA, the following potential defect areas were audited and verified via automated tests (`tests/test_cases.cpp`):

1. **Exact 5% Rejection Threshold Floating-Point Boundary (`T-B01`, `T-B02`):**
   - Checked `(k / (20.0 * k)) * 100.0 > 5.0` across `k = 1..9999` in IEEE-754 `double` arithmetic; no false-positive rounding above `5.0` occurred, and `isRejectionAlert` uses strict `>`.
2. **Record-Level vs. Shift-Level Quality Alert Separation (`T-N05`):**
   - Verified that a shift containing one high-rejection hour (`10%`) and one high-volume clean hour (`0%`) triggers **1** hourly record alert and **0** shift-level alerts (`2.50%` overall).
3. **Tied Production Line Rankings (`T-B06`):**
   - Verified that Selection Sort assigns standard competition ranks (`1, 1, 3, 4, 4`) when lines tie on `totalActual` and `achievementPct`.
4. **Invalid Line, Shift, Hourly Slot & Negative Accepted Count (`T-E05`):**
   - Verified that `L06`, `Evening`, `Night` with `09:00-10:00`, and `accepted = -5` are all rejected without modifying stored records.
