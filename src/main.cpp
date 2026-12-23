#include "Benchmark.h"
#include "ProductionManager.h"
#include "ProductionRecord.h"
#include "ReportGenerator.h"
#include "SearchAlgorithms.h"
#include "Validation.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using namespace mpm;

void printSeparator(char ch = '-', int width = 96) {
    std::cout << std::string(static_cast<std::size_t>(width), ch) << '\n';
}

void printSectionHeader(const std::string& title) {
    std::cout << '\n';
    printSeparator('=', 96);
    std::cout << "  " << title << '\n';
    printSeparator('=', 96);
}

void printRecordsTable(const std::vector<ProductionRecord>& records) {
    if (records.empty()) {
        std::cout << "  [Info] No production records to display.\n";
        return;
    }

    printSeparator('-', 104);
    std::cout << std::left
              << std::setw(6) << "Line"
              << std::setw(9) << "Machine"
              << std::setw(11) << "Shift"
              << std::setw(12) << "Date"
              << std::setw(13) << "Hour"
              << std::right
              << std::setw(8) << "Target"
              << std::setw(8) << "Actual"
              << std::setw(10) << "Accepted"
              << std::setw(10) << "Rejected"
              << std::setw(9) << "Rej(%)"
              << std::setw(8) << "Down(m)"
              << '\n';
    printSeparator('-', 104);

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& rec : records) {
        double rejPct = ProductionManager::calculateRejectionPercentage(rec.rejected, rec.actual);
        std::cout << std::left
                  << std::setw(6) << rec.lineId
                  << std::setw(9) << rec.machineId
                  << std::setw(11) << rec.shift
                  << std::setw(12) << rec.date
                  << std::setw(13) << rec.hour
                  << std::right
                  << std::setw(8) << rec.target
                  << std::setw(8) << rec.actual
                  << std::setw(10) << rec.accepted
                  << std::setw(10) << rec.rejected
                  << std::setw(9) << rejPct
                  << std::setw(8) << rec.downtimeMinutes
                  << '\n';
    }
    printSeparator('-', 104);
    std::cout << "  Total Records Displayed: " << records.size() << '\n';
}

void handleAddRecord(ProductionManager& manager) {
    printSectionHeader("ADD PRODUCTION RECORD");
    std::cout << "  Valid Lines : L01, L02, L03, L04, L05\n";
    std::cout << "  Valid Shifts: Morning (06:00-14:00), Afternoon (14:00-22:00), Night (22:00-06:00)\n\n";

    ProductionRecord rec;

    while (true) {
        rec.lineId = normalizeId(promptNonEmptyLine("  Enter Line ID (e.g., L01): "));
        if (isValidLineId(rec.lineId)) {
            break;
        }
        std::cout << "  [Error] Invalid Line ID. Must be one of L01..L05.\n";
    }

    rec.machineId = normalizeId(promptNonEmptyLine("  Enter Machine ID (e.g., M101): "));

    while (true) {
        rec.shift = normalizeShift(promptNonEmptyLine("  Enter Shift (Morning / Afternoon / Night): "));
        if (isValidShift(rec.shift)) {
            break;
        }
        std::cout << "  [Error] Invalid Shift. Enter Morning, Afternoon, or Night.\n";
    }

    if (rec.shift == "Night") {
        std::cout << "  [Note] Night shift (22:00-06:00) uses the shift start date for all 8 slots\n"
                  << "         (including 00:00-06:00 after midnight) so the shift stays grouped together.\n";
    }

    while (true) {
        rec.date = promptNonEmptyLine("  Enter Date (YYYY-MM-DD): ");
        if (isValidDate(rec.date)) {
            break;
        }
        std::cout << "  [Error] Invalid calendar date. Expected YYYY-MM-DD.\n";
    }

    std::cout << "  Available Hourly Slots for " << rec.shift << ":\n    ";
    const auto& slots = (rec.shift == "Morning")
                            ? MORNING_SLOTS
                            : (rec.shift == "Afternoon" ? AFTERNOON_SLOTS : NIGHT_SLOTS);
    for (std::size_t i = 0; i < slots.size(); ++i) {
        std::cout << (i + 1) << ") " << slots[i] << (i + 1 < slots.size() ? "  " : "\n");
    }
    int slotChoice = promptInt("  Select Hourly Slot (1-8): ", 1, 8);
    rec.hour = slots[static_cast<std::size_t>(slotChoice - 1)];

    rec.target = promptInt("  Enter Target Quantity (>= 0): ", 0, 1000000);
    rec.actual = promptInt("  Enter Actual Production (>= 0): ", 0, 1000000);

    while (true) {
        rec.accepted = promptInt("  Enter Accepted Count (0-" + std::to_string(rec.actual) + "): ", 0, rec.actual);
        rec.rejected = promptInt("  Enter Rejected Count (0-" + std::to_string(rec.actual) + "): ", 0, rec.actual);
        if (static_cast<long long>(rec.accepted) + static_cast<long long>(rec.rejected) ==
            static_cast<long long>(rec.actual)) {
            break;
        }
        std::cout << "  [Error] Accepted (" << rec.accepted << ") + Rejected (" << rec.rejected
                  << ") must equal Actual (" << rec.actual << "). Please re-enter.\n";
    }

    rec.downtimeMinutes = promptInt("  Enter Downtime in minutes (0-60): ", 0, 60);

    std::string errorMsg;
    if (manager.addRecord(rec, errorMsg)) {
        std::cout << "\n  [Success] Production record added. Total stored records: "
                  << manager.getRecordCount() << '\n';
    } else {
        std::cout << "\n  [Error] Could not add record: " << errorMsg << '\n';
    }
}

void handleViewRecords(const ProductionManager& manager) {
    printSectionHeader("VIEW PRODUCTION RECORDS");
    if (manager.getRecordCount() == 0) {
        std::cout << "  [Info] The production database is currently empty.\n";
        return;
    }

    std::cout << "  1. View All Records\n"
              << "  2. Filter by Production Line\n"
              << "  3. Filter by Shift\n"
              << "  4. Filter by Date\n"
              << "  5. Return to Main Menu\n";
    int choice = promptInt("  Select option (1-5): ", 1, 5);

    switch (choice) {
        case 1:
            printRecordsTable(manager.getAllRecords());
            break;
        case 2: {
            std::string line = normalizeId(promptNonEmptyLine("  Enter Line ID (L01-L05): "));
            if (!isValidLineId(line)) {
                std::cout << "  [Error] Invalid Line ID.\n";
                return;
            }
            printRecordsTable(manager.getRecordsByLine(line));
            break;
        }
        case 3: {
            std::string shift = normalizeShift(promptNonEmptyLine("  Enter Shift (Morning/Afternoon/Night): "));
            if (!isValidShift(shift)) {
                std::cout << "  [Error] Invalid Shift.\n";
                return;
            }
            printRecordsTable(manager.getRecordsByShift(shift));
            break;
        }
        case 4: {
            std::string date = promptNonEmptyLine("  Enter Date (YYYY-MM-DD): ");
            if (!isValidDate(date)) {
                std::cout << "  [Error] Invalid Date.\n";
                return;
            }
            printRecordsTable(manager.getRecordsByDate(date));
            break;
        }
        default:
            break;
    }
}

void handleSearchRecords(const ProductionManager& manager) {
    printSectionHeader("SEARCH PRODUCTION RECORDS (MACHINE + DATE + SHIFT)");
    if (manager.getRecordCount() == 0) {
        std::cout << "  [Info] The production database is currently empty. Cannot search.\n";
        return;
    }

    std::cout << "  1. Linear Search (O(n) on unsorted records)\n"
              << "  2. Binary Search (O(log n) on sorted composite-key copy)\n"
              << "  3. Compare Both Methods\n"
              << "  4. Return to Main Menu\n";
    int choice = promptInt("  Select search method (1-4): ", 1, 4);
    if (choice == 4) {
        return;
    }

    SearchKey key;
    key.machineId = normalizeId(promptNonEmptyLine("  Enter Machine ID (e.g., M101): "));
    while (true) {
        key.date = promptNonEmptyLine("  Enter Date (YYYY-MM-DD): ");
        if (isValidDate(key.date)) {
            break;
        }
        std::cout << "  [Error] Invalid Date format. Expected YYYY-MM-DD.\n";
    }
    while (true) {
        key.shift = normalizeShift(promptNonEmptyLine("  Enter Shift (Morning/Afternoon/Night): "));
        if (isValidShift(key.shift)) {
            break;
        }
        std::cout << "  [Error] Invalid Shift.\n";
    }

    std::cout << "\n  Search Criteria -> Machine: " << key.machineId
              << " | Date: " << key.date
              << " | Shift: " << key.shift << '\n';

    const auto& records = manager.getAllRecords();

    if (choice == 1) {
        auto start = std::chrono::steady_clock::now();
        auto matches = linearSearchRecords(records, key);
        auto end = std::chrono::steady_clock::now();
        double us = std::chrono::duration<double, std::micro>(end - start).count();

        std::cout << "  Method: Linear Search | Execution Time: "
                  << std::fixed << std::setprecision(3) << us << " us\n";
        std::cout << "  Match Found: " << (matches.empty() ? "No" : "Yes")
                  << " | Matching Records: " << matches.size() << '\n';
        printRecordsTable(matches);
    } else if (choice == 2) {
        std::cout << "  [Note] Binary Search requires data sorted by composite key (MachineID, Date, Shift).\n"
                  << "         Preparing a sorted copy while preserving original storage order...\n";
        auto sortStart = std::chrono::steady_clock::now();
        auto sortedCopy = prepareSortedCopyForBinarySearch(records);
        auto sortEnd = std::chrono::steady_clock::now();

        auto searchStart = std::chrono::steady_clock::now();
        auto matches = binarySearchRecords(sortedCopy, key);
        auto searchEnd = std::chrono::steady_clock::now();

        double sortUs = std::chrono::duration<double, std::micro>(sortEnd - sortStart).count();
        double searchUs = std::chrono::duration<double, std::micro>(searchEnd - searchStart).count();

        std::cout << std::fixed << std::setprecision(3);
        std::cout << "  Method: Binary Search | Sort Time: " << sortUs
                  << " us | Search Time: " << searchUs << " us\n";
        std::cout << "  Match Found: " << (matches.empty() ? "No" : "Yes")
                  << " | Matching Records: " << matches.size() << '\n';
        printRecordsTable(matches);
    } else if (choice == 3) {
        auto linStart = std::chrono::steady_clock::now();
        auto linMatches = linearSearchRecords(records, key);
        auto linEnd = std::chrono::steady_clock::now();

        auto sortStart = std::chrono::steady_clock::now();
        auto sortedCopy = prepareSortedCopyForBinarySearch(records);
        auto sortEnd = std::chrono::steady_clock::now();

        auto binStart = std::chrono::steady_clock::now();
        auto binMatches = binarySearchRecords(sortedCopy, key);
        auto binEnd = std::chrono::steady_clock::now();

        double linUs = std::chrono::duration<double, std::micro>(linEnd - linStart).count();
        double sortUs = std::chrono::duration<double, std::micro>(sortEnd - sortStart).count();
        double binUs = std::chrono::duration<double, std::micro>(binEnd - binStart).count();

        bool equiv = areSearchResultsEquivalent(linMatches, binMatches);

        std::cout << std::fixed << std::setprecision(3);
        std::cout << "  Linear Search Time : " << linUs << " us (Matches: " << linMatches.size() << ")\n";
        std::cout << "  Sort Copy Time     : " << sortUs << " us\n";
        std::cout << "  Binary Search Time : " << binUs << " us (Matches: " << binMatches.size() << ")\n";
        std::cout << "  Result Equivalence : " << (equiv ? "VERIFIED (Identical)" : "MISMATCH") << '\n';
        printRecordsTable(binMatches);
    }
}

void handleShiftReport(const ProductionManager& manager) {
    printSectionHeader("SHIFT PRODUCTION REPORT");
    if (manager.getRecordCount() == 0) {
        std::cout << "  [Info] No records available to generate shift reports.\n";
        return;
    }

    std::string filterDate = promptLine("  Filter by Date (YYYY-MM-DD, or leave blank for all): ");
    if (!filterDate.empty() && !isValidDate(filterDate)) {
        std::cout << "  [Error] Invalid Date format.\n";
        return;
    }
    std::string filterLine = normalizeId(promptLine("  Filter by Line ID (L01-L05, or leave blank for all): "));
    if (!filterLine.empty() && !isValidLineId(filterLine)) {
        std::cout << "  [Error] Invalid Line ID.\n";
        return;
    }
    std::string filterShift = normalizeShift(
        promptLine("  Filter by Shift (Morning/Afternoon/Night, or leave blank for all): "));
    if (!filterShift.empty() && !isValidShift(filterShift)) {
        std::cout << "  [Error] Invalid Shift.\n";
        return;
    }

    auto summaries = manager.getShiftSummaries(filterDate, filterLine, filterShift);
    if (summaries.empty()) {
        std::cout << "  [Info] No shift records matched the specified filter criteria.\n";
        return;
    }

    printSeparator('-', 120);
    std::cout << std::left
              << std::setw(12) << "Date"
              << std::setw(6) << "Line"
              << std::setw(11) << "Shift"
              << std::right
              << std::setw(6) << "Slots"
              << std::setw(8) << "Target"
              << std::setw(8) << "Actual"
              << std::setw(8) << "Accept"
              << std::setw(8) << "Reject"
              << std::setw(9) << "Diff"
              << std::setw(9) << "Ach(%)"
              << std::setw(9) << "Rej(%)"
              << std::setw(8) << "Down(m)"
              << "  " << std::left << std::setw(14) << "Status"
              << '\n';
    printSeparator('-', 120);

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& s : summaries) {
        std::ostringstream achOss;
        if (s.totalTarget > 0) {
            achOss << std::fixed << std::setprecision(2) << s.achievementPct;
        } else {
            achOss << "N/A";
        }
        std::cout << std::left
                  << std::setw(12) << s.date
                  << std::setw(6) << s.lineId
                  << std::setw(11) << s.shift
                  << std::right
                  << std::setw(6) << s.recordCount
                  << std::setw(8) << s.totalTarget
                  << std::setw(8) << s.totalActual
                  << std::setw(8) << s.totalAccepted
                  << std::setw(8) << s.totalRejected
                  << std::setw(9) << s.productionDiff
                  << std::setw(9) << achOss.str()
                  << std::setw(9) << s.rejectionPct
                  << std::setw(8) << s.totalDowntime
                  << "  " << std::left << std::setw(14) << s.targetStatus
                  << (s.alertTriggered ? " [ALERT]" : "")
                  << '\n';
    }
    printSeparator('-', 120);
}

void handleLineRankings(const ProductionManager& manager) {
    printSectionHeader("PRODUCTION LINE RANKINGS (SELECTION SORT)");
    if (manager.getRecordCount() == 0) {
        std::cout << "  [Info] No records available. Add records or load sample data first.\n";
        return;
    }

    std::string filterDate = promptLine("  Filter by Date (YYYY-MM-DD, or leave blank for all dates): ");
    if (!filterDate.empty() && !isValidDate(filterDate)) {
        std::cout << "  [Error] Invalid Date format.\n";
        return;
    }
    if (!filterDate.empty() && manager.getRecordsByDate(filterDate).empty()) {
        std::cout << "  [Info] No production records found for date " << filterDate << ".\n";
        return;
    }

    auto rankings = manager.computeLineRankings(filterDate);
    std::cout << "  Ranking Criteria: 1) Target Achievement % (Desc)  2) Total Actual Production (Desc)\n";
    std::cout << "  Algorithm Used  : Manual Selection Sort (O(L^2) where L = 5 lines)\n\n";

    printSeparator('-', 96);
    std::cout << std::left
              << std::setw(6) << "Rank"
              << std::setw(8) << "Line"
              << std::right
              << std::setw(10) << "Target"
              << std::setw(10) << "Actual"
              << std::setw(10) << "Accepted"
              << std::setw(10) << "Rejected"
              << std::setw(12) << "Achiev(%)"
              << std::setw(12) << "Reject(%)"
              << std::setw(12) << "Downtime(m)"
              << '\n';
    printSeparator('-', 96);

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& lr : rankings) {
        std::ostringstream achOss;
        if (lr.totalTarget > 0) {
            achOss << std::fixed << std::setprecision(2) << lr.achievementPct;
        } else {
            achOss << "N/A";
        }
        std::cout << std::left
                  << std::setw(6) << lr.rank
                  << std::setw(8) << lr.lineId
                  << std::right
                  << std::setw(10) << lr.totalTarget
                  << std::setw(10) << lr.totalActual
                  << std::setw(10) << lr.totalAccepted
                  << std::setw(10) << lr.totalRejected
                  << std::setw(12) << achOss.str()
                  << std::setw(12) << lr.rejectionPct
                  << std::setw(12) << lr.totalDowntime
                  << '\n';
    }
    printSeparator('-', 96);
}

void printAlertsTable(const std::string& title, const std::vector<QualityAlert>& alerts) {
    std::cout << "\n  " << title << " (" << alerts.size() << " found)\n";
    if (alerts.empty()) {
        std::cout << "  [OK] No alerts triggered (all rejection rates <= 5.00%).\n";
        return;
    }

    printSeparator('-', 104);
    std::cout << std::left
              << std::setw(6) << "Line"
              << std::setw(13) << "Machine"
              << std::setw(12) << "Date"
              << std::setw(11) << "Shift"
              << std::setw(13) << "Hour"
              << std::right
              << std::setw(10) << "Rejected"
              << std::setw(10) << "Actual"
              << std::setw(10) << "Rej(%)"
              << "  " << std::left << std::setw(17) << "Alert Status"
              << '\n';
    printSeparator('-', 104);

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& a : alerts) {
        std::cout << std::left
                  << std::setw(6) << a.lineId
                  << std::setw(13) << a.machineId
                  << std::setw(12) << a.date
                  << std::setw(11) << a.shift
                  << std::setw(13) << a.hour
                  << std::right
                  << std::setw(10) << a.rejected
                  << std::setw(10) << a.actual
                  << std::setw(10) << a.rejectionPct
                  << "  " << std::left << std::setw(17) << a.alertStatus
                  << '\n';
    }
    printSeparator('-', 104);
}

void handleQualityAlerts(const ProductionManager& manager) {
    printSectionHeader("QUALITY REJECTION ALERTS (THRESHOLD: STRICTLY > 5.00%)");
    if (manager.getRecordCount() == 0) {
        std::cout << "  [Info] No records in database.\n";
        return;
    }

    auto recordAlerts = manager.getRecordLevelAlerts();
    auto shiftAlerts = manager.getShiftLevelAlerts();

    printAlertsTable("INDIVIDUAL HOURLY RECORD ALERTS", recordAlerts);
    printAlertsTable("AGGREGATED SHIFT-LEVEL ALERTS", shiftAlerts);

    std::cout << "\n  Quality Alert Summary:\n"
              << "    Total Hourly Records Checked : " << manager.getRecordCount() << '\n'
              << "    Hourly Record Alerts (>5%)   : " << recordAlerts.size() << '\n'
              << "    Aggregated Shift Alerts (>5%): " << shiftAlerts.size() << '\n';
}

bool confirmOverwriteIfExists(const std::string& path) {
    if (!fileExists(path)) {
        return true;
    }
    std::string ans = promptNonEmptyLine("  [Warning] File '" + path + "' already exists. Overwrite? (y/n): ");
    return ans == "y" || ans == "Y" || ans == "yes" || ans == "YES";
}

void handleCsvExport(const ProductionManager& manager) {
    printSectionHeader("EXPORT PRODUCTION DATA TO CSV");
    std::cout << "  1. Export All Production Records\n"
              << "  2. Export Records for Selected Date\n"
              << "  3. Export Records for Selected Shift\n"
              << "  4. Export Production Line Summaries\n"
              << "  5. Export Quality Rejection Alerts\n"
              << "  6. Export Shift Summary Report\n"
              << "  7. Return to Main Menu\n";
    int choice = promptInt("  Select export type (1-7): ", 1, 7);
    if (choice == 7) {
        return;
    }

    std::string filePath = promptNonEmptyLine("  Enter output CSV path (e.g., reports/export.csv): ");
    if (!confirmOverwriteIfExists(filePath)) {
        std::cout << "  [Info] Export cancelled by user.\n";
        return;
    }

    std::string err;
    bool ok = false;

    switch (choice) {
        case 1:
            if (manager.getRecordCount() == 0) {
                std::cout << "  [Warning] No production records to export. Nothing written.\n";
                return;
            }
            ok = exportProductionRecordsCsv(filePath, manager.getAllRecords(), err);
            break;
        case 2: {
            std::string date = promptNonEmptyLine("  Enter Date (YYYY-MM-DD): ");
            if (!isValidDate(date)) {
                std::cout << "  [Error] Invalid Date.\n";
                return;
            }
            auto filtered = manager.getRecordsByDate(date);
            if (filtered.empty()) {
                std::cout << "  [Warning] No records found for date " << date << ". Nothing written.\n";
                return;
            }
            ok = exportProductionRecordsCsv(filePath, filtered, err);
            break;
        }
        case 3: {
            std::string shift = normalizeShift(promptNonEmptyLine("  Enter Shift (Morning/Afternoon/Night): "));
            if (!isValidShift(shift)) {
                std::cout << "  [Error] Invalid Shift.\n";
                return;
            }
            auto filtered = manager.getRecordsByShift(shift);
            if (filtered.empty()) {
                std::cout << "  [Warning] No records found for shift " << shift << ". Nothing written.\n";
                return;
            }
            ok = exportProductionRecordsCsv(filePath, filtered, err);
            break;
        }
        case 4:
            if (manager.getRecordCount() == 0) {
                std::cout << "  [Warning] No production records available for line rankings. Nothing written.\n";
                return;
            }
            ok = exportLineRankingsCsv(filePath, manager.computeLineRankings(), err);
            break;
        case 5: {
            auto recAlerts = manager.getRecordLevelAlerts();
            auto shiftAlerts = manager.getShiftLevelAlerts();
            if (recAlerts.empty() && shiftAlerts.empty()) {
                std::cout << "  [Info] No quality alerts (>5%) to export. Nothing written.\n";
                return;
            }
            ok = exportQualityAlertsCsv(filePath, recAlerts, shiftAlerts, err);
            break;
        }
        case 6: {
            auto summaries = manager.getShiftSummaries();
            if (summaries.empty()) {
                std::cout << "  [Warning] No shift summaries to export. Nothing written.\n";
                return;
            }
            ok = exportShiftSummariesCsv(filePath, summaries, err);
            break;
        }
        default:
            break;
    }

    if (ok) {
        std::cout << "  [Success] CSV report successfully exported to: " << filePath << '\n';
    } else {
        std::cout << "  [Error] " << err << '\n';
    }
}

void handleBenchmark() {
    printSectionHeader("SEARCH PERFORMANCE BENCHMARK (LINEAR VS BINARY SEARCH)");
    std::cout << "  Running synthetic benchmarks across 100, 1,000, 10,000, and 100,000 records...\n"
              << "  (500 search iterations per dataset; sorting time measured separately)\n\n";

    auto results = runFullSearchBenchmarkSuite();

    printSeparator('-', 122);
    std::cout << std::right
              << std::setw(10) << "Dataset"
              << std::setw(17) << "Linear Avg(us)"
              << std::setw(17) << "Binary Avg(us)"
              << std::setw(17) << "Sort Copy(us)"
              << std::setw(17) << "1-QueryBin(us)"
              << std::setw(16) << "RptSpeedup(x)"
              << "  " << std::left << std::setw(14) << "Equivalence"
              << '\n';
    printSeparator('-', 122);

    std::cout << std::fixed << std::setprecision(3);
    for (const auto& r : results) {
        double repeatedSpeedup = (r.binarySearchAvgUs > 0.0)
                                     ? (r.linearSearchAvgUs / r.binarySearchAvgUs)
                                     : 0.0;
        double singleQueryBinaryUs = r.sortTimeUs + r.binarySearchAvgUs;
        std::cout << std::right
                  << std::setw(10) << r.datasetSize
                  << std::setw(17) << r.linearSearchAvgUs
                  << std::setw(17) << r.binarySearchAvgUs
                  << std::setw(17) << r.sortTimeUs
                  << std::setw(17) << singleQueryBinaryUs
                  << std::setw(16) << repeatedSpeedup
                  << "  " << std::left << std::setw(14)
                  << (r.resultsEquivalent ? "PASS" : "FAIL")
                  << '\n';
    }
    printSeparator('-', 122);
    std::cout << "\n  Note: RptSpeedup(x) = Linear Avg / Binary Avg (repeated queries after sorting).\n"
              << "        1-QueryBin(us) = Sort Copy + Binary Avg (single ad-hoc query cost).\n\n"
              << "  Memory Footprint Benchmark (sizeof(ProductionRecord) = "
              << (results.empty() ? sizeof(ProductionRecord) : results.front().recordStructBytes)
              << " bytes):\n";

    printSeparator('-', 96);
    std::cout << std::right
              << std::setw(10) << "Dataset"
              << std::setw(20) << "Dataset Mem (KB)"
              << std::setw(20) << "Linear Aux (KB)"
              << std::setw(22) << "Sorted Copy (KB)"
              << std::setw(22) << "Total Binary (KB)"
              << '\n';
    printSeparator('-', 96);
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& r : results) {
        double datasetKb = static_cast<double>(r.datasetMemoryBytes) / 1024.0;
        double sortedCopyKb = static_cast<double>(r.sortedCopyMemoryBytes) / 1024.0;
        double totalBinaryKb = datasetKb + sortedCopyKb;
        std::cout << std::right
                  << std::setw(10) << r.datasetSize
                  << std::setw(20) << datasetKb
                  << std::setw(20) << 0.00
                  << std::setw(22) << sortedCopyKb
                  << std::setw(22) << totalBinaryKb
                  << '\n';
    }
    printSeparator('-', 96);
    std::cout << "\n  Complexity Summary:\n"
              << "    Linear Search : Best Theta(n), Average Theta(n), Worst Theta(n) [scans all records for all matches], Space O(1) aux\n"
              << "    Binary Search : Search phase Theta(log n), Total O(log n + k) for k matches, Space O(n) for sorted copy\n"
              << "    Sort Overhead : O(n log n) one-time preprocessing cost before repeated binary searches\n";
}

void handleLoadSampleData(ProductionManager& manager) {
    printSectionHeader("LOAD SAMPLE DATASET");
    std::size_t added = manager.loadSampleDataset();
    std::cout << "  [Success] Loaded " << added << " new sample records across Lines L01-L05.\n"
              << "  Total stored records: " << manager.getRecordCount() << '\n';
}

void handleStatistics(const ProductionManager& manager) {
    printSectionHeader("APPLICATION STATISTICS & DATA STRUCTURE SUMMARY");
    const auto& records = manager.getAllRecords();
    long long totalActual = 0;
    long long totalTarget = 0;
    long long totalRejected = 0;
    long long totalDowntime = 0;
    for (const auto& rec : records) {
        totalActual += rec.actual;
        totalTarget += rec.target;
        totalRejected += rec.rejected;
        totalDowntime += rec.downtimeMinutes;
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Primary Storage        : std::vector<ProductionRecord>\n"
              << "  Production Lines Array : std::array<std::string, 5> (L01-L05)\n"
              << "  Stored Records Count   : " << records.size() << '\n'
              << "  Vector Capacity        : " << records.capacity() << '\n'
              << "  Total Target Units     : " << totalTarget << '\n'
              << "  Total Actual Units     : " << totalActual << '\n'
              << "  Overall Achievement    : "
              << ProductionManager::calculateTargetAchievement(totalActual, totalTarget) << "%\n"
              << "  Total Rejected Units   : " << totalRejected << " ("
              << ProductionManager::calculateRejectionPercentage(totalRejected, totalActual) << "%)\n"
              << "  Total Downtime         : " << totalDowntime << " minutes\n"
              << "  Hourly Record Alerts   : " << manager.getRecordLevelAlerts().size() << '\n'
              << "  Shift-Level Alerts     : " << manager.getShiftLevelAlerts().size() << '\n';
}

void printMainMenu() {
    std::cout << '\n';
    printSeparator('=', 64);
    std::cout << "  MANUFACTURING PRODUCTION MONITORING SYSTEM (AUTOMOTIVE)\n";
    printSeparator('=', 64);
    std::cout << "   1. Add Production Record\n"
              << "   2. View All Production Records\n"
              << "   3. Search Production Records\n"
              << "   4. Generate Shift Production Report\n"
              << "   5. View Production Line Rankings\n"
              << "   6. View Quality Rejection Alerts\n"
              << "   7. Export Production Data to CSV\n"
              << "   8. Run Search Performance Benchmark\n"
              << "   9. Load Sample Dataset\n"
              << "  10. View Application Statistics\n"
              << "  11. Exit\n";
    printSeparator('-', 64);
}

} // namespace

int main() {
    mpm::ProductionManager manager;
    bool running = true;

    try {
        while (running) {
            printMainMenu();
            int choice = mpm::promptInt("  Select menu option (1-11): ", 1, 11);

            switch (choice) {
                case 1: handleAddRecord(manager); break;
                case 2: handleViewRecords(manager); break;
                case 3: handleSearchRecords(manager); break;
                case 4: handleShiftReport(manager); break;
                case 5: handleLineRankings(manager); break;
                case 6: handleQualityAlerts(manager); break;
                case 7: handleCsvExport(manager); break;
                case 8: handleBenchmark(); break;
                case 9: handleLoadSampleData(manager); break;
                case 10: handleStatistics(manager); break;
                case 11:
                    std::cout << "\n  Exiting Manufacturing Production Monitoring System. Goodbye.\n";
                    running = false;
                    break;
                default:
                    break;
            }
        }
    } catch (const mpm::InputEofException&) {
        std::cout << "\n  [Info] End of input reached. Exiting cleanly.\n";
    }

    return 0;
}
