#include "test_cases.h"

#include "Benchmark.h"
#include "ProductionManager.h"
#include "ReportGenerator.h"
#include "SearchAlgorithms.h"
#include "SortingAlgorithms.h"
#include "Validation.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace mpm::tests {

namespace {

bool approxEqual(double a, double b, double eps = 1e-2) {
    return std::fabs(a - b) <= eps;
}

TestCaseResult makeResult(const std::string& id,
                          const std::string& desc,
                          const std::string& input,
                          const std::string& expected,
                          const std::string& actual,
                          bool passed) {
    return {id, desc, input, expected, actual, passed};
}

} // namespace

std::vector<TestCaseResult> runAllTests() {
    std::vector<TestCaseResult> results;
    std::string err;

    // =========================================================================
    // A. NORMAL TESTS
    // =========================================================================

    // T-N01: Add valid record
    {
        ProductionManager mgr;
        ProductionRecord rec{"L01", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, 95, 90, 5, 15};
        bool ok = mgr.addRecord(rec, err);
        results.push_back(makeResult(
            "T-N01",
            "Add valid production record",
            "L01, M101, Morning, 2026-12-22, 09:00-10:00",
            "Added, count=1",
            ok ? ("Added, count=" + std::to_string(mgr.getRecordCount())) : ("Rejected: " + err),
            ok && mgr.getRecordCount() == 1));
    }

    // T-N02: Shift totals and target achievement (800 target, 780 actual -> 97.50%, diff -20)
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        ShiftSummary s = mgr.calculateShiftSummary("2026-12-22", "L01", "Morning");
        bool ok = (s.totalTarget == 800 && s.totalActual == 780 &&
                   approxEqual(s.achievementPct, 97.50) &&
                   s.productionDiff == -20 &&
                   s.targetStatus == "Below Target");
        std::ostringstream oss;
        oss << "Target=" << s.totalTarget << ", Actual=" << s.totalActual
            << ", Ach=" << s.achievementPct << "%, Diff=" << s.productionDiff;
        results.push_back(makeResult(
            "T-N02",
            "Calculate shift totals & target achievement",
            "L01 Morning 2026-12-22 (8 slots)",
            "Target=800, Actual=780, Ach=97.5%, Diff=-20",
            oss.str(),
            ok));
    }

    // T-N03: Search valid records (Linear vs Binary equivalence)
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        SearchKey key{"M101", "2026-12-22", "Morning"};
        auto lin = linearSearchRecords(mgr.getAllRecords(), key);
        auto sorted = prepareSortedCopyForBinarySearch(mgr.getAllRecords());
        auto bin = binarySearchRecords(sorted, key);
        bool ok = (lin.size() == 8 && bin.size() == 8 && areSearchResultsEquivalent(lin, bin));
        results.push_back(makeResult(
            "T-N03",
            "Search valid records (Linear & Binary)",
            "M101, 2026-12-22, Morning",
            "8 matches, Linear == Binary",
            "Linear=" + std::to_string(lin.size()) + ", Binary=" + std::to_string(bin.size()),
            ok));
    }

    // T-N04: CSV export and RFC-4180 escaping end-to-end row verification
    {
        ProductionManager mgr;
        ProductionRecord specialRec{"L01", "M1,\"01\"", "Morning", "2026-12-22", "09:00-10:00", 100, 95, 90, 5, 15};
        mgr.addRecord(specialRec, err);
        std::filesystem::create_directories("reports");
        const std::string csvPath = "reports/test_export_records.csv";
        bool exported = exportProductionRecordsCsv(csvPath, mgr.getAllRecords(), err);
        std::ifstream in(csvPath);
        std::string header;
        std::string dataRow;
        std::getline(in, header);
        std::getline(in, dataRow);
        const std::string expectedRow =
            "L01,\"M1,\"\"01\"\"\",Morning,2026-12-22,09:00-10:00,100,95,90,5,15";
        bool ok = exported &&
                  header == "LineID,MachineID,Shift,Date,Hour,Target,Actual,Accepted,Rejected,Downtime" &&
                  dataRow == expectedRow;
        results.push_back(makeResult(
            "T-N04",
            "Export CSV & verify escaped data row on disk",
            "MachineID=M1,\"01\" -> reports/test_export_records.csv",
            "Header & escaped row match RFC-4180",
            exported ? ("Row=" + dataRow) : ("Failed: " + err),
            ok));
        std::remove(csvPath.c_str());
    }

    // T-N05: Record-level alert vs Shift-level alert distinction
    {
        ProductionManager mgr;
        // Slot 1: 10% rejection (10/100) -> Record alert
        // Slot 2: 0% rejection (0/300) -> Normal
        // Shift total: 10/400 = 2.50% -> NO shift alert
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 100, 100, 90, 10, 0}, err);
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "07:00-08:00", 300, 300, 300, 0, 0}, err);
        auto recAlerts = mgr.getRecordLevelAlerts();
        auto shiftAlerts = mgr.getShiftLevelAlerts();
        bool ok = (recAlerts.size() == 1 && shiftAlerts.empty());
        results.push_back(makeResult(
            "T-N05",
            "Distinguish record-level vs shift-level alerts",
            "Slot1=10% (10/100), Slot2=0% (0/300), Shift=2.5%",
            "RecordAlerts=1, ShiftAlerts=0",
            "RecordAlerts=" + std::to_string(recAlerts.size()) +
                ", ShiftAlerts=" + std::to_string(shiftAlerts.size()),
            ok));
    }

    // T-N06: Integration test for Line Rankings & Quality Alerts CSV exports + fileExists
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        std::filesystem::create_directories("reports");
        const std::string rankCsv = "reports/test_rankings.csv";
        const std::string alertCsv = "reports/test_alerts.csv";

        bool okRank = exportLineRankingsCsv(rankCsv, mgr.computeLineRankings(), err);
        bool okAlert = exportQualityAlertsCsv(
            alertCsv, mgr.getRecordLevelAlerts(), mgr.getShiftLevelAlerts(), err);

        std::ifstream rIn(rankCsv);
        std::string rHeader, rRow1;
        std::getline(rIn, rHeader);
        std::getline(rIn, rRow1);

        std::ifstream aIn(alertCsv);
        std::string aHeader, aRow1;
        std::getline(aIn, aHeader);
        std::getline(aIn, aRow1);

        bool existsCheck = fileExists(rankCsv) && fileExists(alertCsv);
        bool ok = okRank && okAlert && existsCheck &&
                  rHeader.rfind("Rank,LineID,TotalTarget", 0) == 0 &&
                  rRow1.rfind("1,L02,", 0) == 0 &&
                  aHeader.rfind("AlertScope,LineID,MachineID", 0) == 0 &&
                  aRow1.rfind("Hourly-Record,", 0) == 0;

        results.push_back(makeResult(
            "T-N06",
            "Export Rankings & Alerts CSVs + fileExists check",
            "120 sample records -> rankings & alerts CSVs",
            "Both CSVs valid, fileExists=true",
            ok ? "Rankings & Alerts CSVs verified" : "CSV verification failed",
            ok));
        std::remove(rankCsv.c_str());
        std::remove(alertCsv.c_str());
    }

    // T-N07: End-to-end CLI workflow & overwrite-cancel integration test
    {
        std::filesystem::create_directories("reports");
        const std::string inPath = "reports/cli_test_in.txt";
        const std::string outPath = "reports/cli_test_out.txt";
        const std::string expPath = "reports/cli_test_export.csv";

        // Pre-create expPath to trigger overwrite warning, then answer 'n'
        {
            std::ofstream pre(expPath);
            pre << "existing\n";
        }
        {
            std::ofstream inFile(inPath);
            inFile << "9\n5\n\n6\n7\n1\n" << expPath << "\nn\n11\n";
        }

        bool ok = false;
        std::string actualMsg = "production_monitor binary not found";
        if (fileExists("./production_monitor")) {
            std::string cmd = "./production_monitor < " + inPath + " > " + outPath;
            int rc = std::system(cmd.c_str());
            std::ifstream outFile(outPath);
            std::ostringstream buf;
            buf << outFile.rdbuf();
            std::string outStr = buf.str();

            ok = (rc == 0) &&
                 outStr.find("Loaded 120 new sample records") != std::string::npos &&
                 outStr.find("PRODUCTION LINE RANKINGS") != std::string::npos &&
                 outStr.find("QUALITY REJECTION ALERTS") != std::string::npos &&
                 outStr.find("Export cancelled by user.") != std::string::npos &&
                 outStr.find("Exiting Manufacturing Production Monitoring System.") != std::string::npos;
            actualMsg = ok ? "CLI workflow & overwrite-cancel PASS" : "Unexpected CLI output";
        }

        results.push_back(makeResult(
            "T-N07",
            "End-to-end CLI workflow & overwrite-cancel check",
            "Menu 9->5->6->7(cancel)->11",
            "Exit=0, all menu outputs & cancel verified",
            actualMsg,
            ok));
        std::remove(inPath.c_str());
        std::remove(outPath.c_str());
        std::remove(expPath.c_str());
    }

    // T-N08: Export Shift Summaries CSV + auto-create missing parent directories
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        const std::string nestedDir = "reports/auto_created_dir";
        std::filesystem::remove_all(nestedDir);
        const std::string shiftCsv = nestedDir + "/shift_summaries.csv";

        bool exported = exportShiftSummariesCsv(shiftCsv, mgr.getShiftSummaries(), err);
        std::ifstream sIn(shiftCsv);
        std::string sHeader, sRow1;
        std::getline(sIn, sHeader);
        std::getline(sIn, sRow1);

        bool ok = exported && fileExists(shiftCsv) &&
                  sHeader.rfind("Date,LineID,Shift,Slots,TotalTarget", 0) == 0 &&
                  sRow1.find("L01,Afternoon") != std::string::npos;
        results.push_back(makeResult(
            "T-N08",
            "Export Shift Summaries CSV & auto-create parent dir",
            "120 sample records -> reports/auto_created_dir/shift_summaries.csv",
            "Directory created, Shift Summary CSV valid",
            ok ? "Shift Summary CSV & dir creation PASS" : ("Failed: " + err),
            ok));
        std::filesystem::remove_all(nestedDir);
    }

    // T-N09: Case-insensitive shift input normalization
    {
        ProductionManager mgr;
        ProductionRecord r1{"L01", "M101", "morning", "2026-12-22", "06:00-07:00", 100, 100, 100, 0, 0};
        ProductionRecord r2{"L01", "M101", "AFTERNOON", "2026-12-22", "14:00-15:00", 100, 100, 100, 0, 0};
        ProductionRecord r3{"L01", "M101", "nIgHt", "2026-12-22", "22:00-23:00", 100, 100, 100, 0, 0};
        bool ok = mgr.addRecord(r1, err) && mgr.addRecord(r2, err) && mgr.addRecord(r3, err) &&
                  mgr.getAllRecords()[0].shift == "Morning" &&
                  mgr.getAllRecords()[1].shift == "Afternoon" &&
                  mgr.getAllRecords()[2].shift == "Night";
        results.push_back(makeResult(
            "T-N09",
            "Case-insensitive shift normalization",
            "morning, AFTERNOON, nIgHt",
            "Normalized to Morning, Afternoon, Night",
            ok ? "All 3 normalized & accepted" : ("Failed: " + err),
            ok));
    }

    // T-N10: Case-insensitive Machine ID normalization & duplicate prevention
    {
        ProductionManager mgr;
        ProductionRecord r1{"l01", "m101", "Morning", "2026-12-22", "06:00-07:00", 100, 100, 100, 0, 0};
        ProductionRecord r2{"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 100, 100, 100, 0, 0};
        bool addedFirst = mgr.addRecord(r1, err);
        bool rejectedDup = !mgr.addRecord(r2, err);
        auto lin = linearSearchRecords(mgr.getAllRecords(), {"m101", "2026-12-22", "morning"});
        auto sorted = prepareSortedCopyForBinarySearch(mgr.getAllRecords());
        auto bin = binarySearchRecords(sorted, {"m101", "2026-12-22", "morning"});
        bool ok = addedFirst && rejectedDup &&
                  mgr.getAllRecords()[0].machineId == "M101" &&
                  mgr.getAllRecords()[0].lineId == "L01" &&
                  lin.size() == 1 && bin.size() == 1;
        results.push_back(makeResult(
            "T-N10",
            "Uppercase Machine/Line ID normalization & search",
            "l01/m101 then duplicate L01/M101; search m101",
            "Stored as L01/M101, dup rejected, search=1",
            ok ? "Normalized, dup rejected, search=1" : "Check failed",
            ok));
    }

    // =========================================================================
    // B. EMPTY AND INVALID INPUT TESTS
    // =========================================================================

    // T-E01: Search empty dataset
    {
        ProductionManager mgr;
        SearchKey key{"M101", "2026-12-22", "Morning"};
        auto lin = linearSearchRecords(mgr.getAllRecords(), key);
        auto sorted = prepareSortedCopyForBinarySearch(mgr.getAllRecords());
        auto bin = binarySearchRecords(sorted, key);
        bool ok = lin.empty() && bin.empty();
        results.push_back(makeResult(
            "T-E01",
            "Search an empty dataset",
            "Empty vector, key=(M101,2026-12-22,Morning)",
            "0 matches, no crash",
            "Linear=" + std::to_string(lin.size()) + ", Binary=" + std::to_string(bin.size()),
            ok));
    }

    // T-E02: Invalid machine ID (empty / spaces)
    {
        ProductionManager mgr;
        ProductionRecord rec{"L01", "   ", "Morning", "2026-12-22", "09:00-10:00", 100, 95, 90, 5, 10};
        bool ok = !mgr.addRecord(rec, err);
        results.push_back(makeResult(
            "T-E02",
            "Reject empty/whitespace Machine ID",
            "MachineID=\"   \"",
            "Rejected with error",
            ok ? ("Rejected: " + err) : "Accepted unexpectedly",
            ok));
    }

    // T-E03: Invalid date (non-leap Feb 29, bad month)
    {
        ProductionManager mgr;
        ProductionRecord rec1{"L01", "M101", "Morning", "2026-02-29", "09:00-10:00", 100, 95, 90, 5, 10};
        ProductionRecord rec2{"L01", "M101", "Morning", "2026-13-01", "09:00-10:00", 100, 95, 90, 5, 10};
        bool ok = !mgr.addRecord(rec1, err) && !mgr.addRecord(rec2, err);
        results.push_back(makeResult(
            "T-E03",
            "Reject invalid calendar dates",
            "2026-02-29 and 2026-13-01",
            "Both rejected",
            ok ? "Both rejected" : "At least one accepted",
            ok));
    }

    // T-E04: Negative production & mismatched accepted+rejected & duplicate
    {
        ProductionManager mgr;
        ProductionRecord negRec{"L01", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, -5, 0, 0, 10};
        ProductionRecord misRec{"L01", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, 95, 90, 4, 10};
        ProductionRecord validRec{"L01", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, 95, 90, 5, 10};
        bool r1 = !mgr.addRecord(negRec, err);
        bool r2 = !mgr.addRecord(misRec, err);
        bool r3 = mgr.addRecord(validRec, err);
        bool r4 = !mgr.addRecord(validRec, err); // duplicate
        bool ok = r1 && r2 && r3 && r4;
        results.push_back(makeResult(
            "T-E04",
            "Reject negative, inconsistent & duplicate records",
            "actual=-5; acc+rej!=actual; duplicate key",
            "Invalid/duplicate rejected, valid accepted",
            ok ? "All 4 checks passed" : "Check failed",
            ok));
    }

    // T-E05: Invalid Line ID, invalid Shift, invalid Hour slot, negative accepted
    {
        ProductionManager mgr;
        ProductionRecord badLine{"L06", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, 100, 100, 0, 0};
        ProductionRecord badShift{"L01", "M101", "Evening", "2026-12-22", "09:00-10:00", 100, 100, 100, 0, 0};
        ProductionRecord badSlot{"L01", "M101", "Night", "2026-12-22", "09:00-10:00", 100, 100, 100, 0, 0};
        ProductionRecord negAcc{"L01", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, 95, -5, 100, 0};
        bool ok = !mgr.addRecord(badLine, err) &&
                  !mgr.addRecord(badShift, err) &&
                  !mgr.addRecord(badSlot, err) &&
                  !mgr.addRecord(negAcc, err);
        results.push_back(makeResult(
            "T-E05",
            "Reject invalid line, shift, slot & negative accepted",
            "L06, Evening, Night+09:00-10:00, acc=-5",
            "All 4 invalid inputs rejected",
            ok ? "All 4 rejected" : "At least one accepted",
            ok));
    }

    // =========================================================================
    // C. BOUNDARY TESTS
    // =========================================================================

    // T-B01: Exactly 5% rejection -> NO alert
    {
        double pct = ProductionManager::calculateRejectionPercentage(5, 100);
        bool alert = ProductionManager::isRejectionAlert(pct);
        bool ok = approxEqual(pct, 5.0) && !alert;
        results.push_back(makeResult(
            "T-B01",
            "Boundary: Exactly 5.00% rejection",
            "Rejected=5, Actual=100",
            "5.00%, Alert=false",
            "Pct=" + std::to_string(pct) + ", Alert=" + (alert ? "true" : "false"),
            ok));
    }

    // T-B02: Just above 5% rejection -> ALERT
    {
        double pct = ProductionManager::calculateRejectionPercentage(5, 95);
        bool alert = ProductionManager::isRejectionAlert(pct);
        bool ok = (pct > 5.0) && alert;
        results.push_back(makeResult(
            "T-B02",
            "Boundary: Just above 5% rejection",
            "Rejected=5, Actual=95 (5.26%)",
            ">5.00%, Alert=true",
            "Pct=" + std::to_string(pct) + ", Alert=" + (alert ? "true" : "false"),
            ok));
    }

    // T-B03: Zero actual production & zero target (safe division)
    {
        double rejPct = ProductionManager::calculateRejectionPercentage(0, 0);
        double achPct = ProductionManager::calculateTargetAchievement(0, 0);
        bool ok = approxEqual(rejPct, 0.0) && approxEqual(achPct, 0.0) &&
                  !ProductionManager::isRejectionAlert(rejPct);
        results.push_back(makeResult(
            "T-B03",
            "Boundary: Zero actual & zero target",
            "Actual=0, Target=0, Rejected=0",
            "0.00% without division by zero",
            "Ach=" + std::to_string(achPct) + ", Rej=" + std::to_string(rejPct),
            ok));
    }

    // T-B04: Downtime boundaries (0 min valid, 60 min valid, 61 min invalid)
    {
        ProductionManager mgr;
        ProductionRecord d0{"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 100, 100, 100, 0, 0};
        ProductionRecord d60{"L01", "M101", "Morning", "2026-12-22", "07:00-08:00", 100, 0, 0, 0, 60};
        ProductionRecord d61{"L01", "M101", "Morning", "2026-12-22", "08:00-09:00", 100, 0, 0, 0, 61};
        bool ok = mgr.addRecord(d0, err) && mgr.addRecord(d60, err) && !mgr.addRecord(d61, err);
        results.push_back(makeResult(
            "T-B04",
            "Boundary: Downtime 0, 60 (valid) and 61 (invalid)",
            "downtime=0, 60, 61",
            "0 & 60 accepted, 61 rejected",
            ok ? "0 & 60 accepted, 61 rejected" : "Boundary check failed",
            ok));
    }

    // T-B05: Exactly five production lines ranked by Selection Sort (achievement % desc)
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        auto rankings = mgr.computeLineRankings();
        bool ok = (rankings.size() == 5);
        for (std::size_t i = 1; i < rankings.size(); ++i) {
            if (rankings[i].achievementPct > rankings[i - 1].achievementPct) {
                ok = false;
            }
        }
        results.push_back(makeResult(
            "T-B05",
            "Boundary: Rank all 5 production lines (Selection Sort)",
            "Sample dataset across L01-L05",
            "5 lines ranked descending by Achievement %",
            "Count=" + std::to_string(rankings.size()) + ", Top=" + rankings.front().lineId,
            ok));
    }

    // T-B06: Tied production line rankings (1, 1, 3)
    {
        ProductionManager mgr;
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 100, 100, 100, 0, 0}, err);
        mgr.addRecord({"L02", "M201", "Morning", "2026-12-22", "06:00-07:00", 100, 100, 100, 0, 0}, err);
        mgr.addRecord({"L03", "M301", "Morning", "2026-12-22", "06:00-07:00", 100, 50, 50, 0, 0}, err);
        auto rankings = mgr.computeLineRankings();
        bool ok = (rankings.size() == 5 &&
                   rankings[0].rank == 1 &&
                   rankings[1].rank == 1 &&
                   rankings[2].rank == 3 &&
                   rankings[3].rank == 4 &&
                   rankings[4].rank == 4);
        results.push_back(makeResult(
            "T-B06",
            "Boundary: Tied production line rankings (1,1,3,4,4)",
            "L01=100, L02=100, L03=50, L04=0, L05=0",
            "Ranks: 1, 1, 3, 4, 4",
            "Ranks: " + std::to_string(rankings[0].rank) + "," +
                std::to_string(rankings[1].rank) + "," +
                std::to_string(rankings[2].rank) + "," +
                std::to_string(rankings[3].rank) + "," +
                std::to_string(rankings[4].rank),
            ok));
    }

    // T-B07: 64-bit totals prevent 32-bit int overflow
    {
        ProductionManager mgr;
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 1000000000, 1000000000, 1000000000, 0, 0}, err);
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "07:00-08:00", 1000000000, 1000000000, 1000000000, 0, 0}, err);
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "08:00-09:00", 1000000000, 1000000000, 1000000000, 0, 0}, err);
        ShiftSummary s = mgr.calculateShiftSummary("2026-12-22", "L01", "Morning");
        bool ok = (s.totalActual == 3000000000LL && s.totalTarget == 3000000000LL &&
                   approxEqual(s.achievementPct, 100.0));
        results.push_back(makeResult(
            "T-B07",
            "Boundary: 64-bit totals avoid 32-bit int overflow",
            "3 x 1,000,000,000 actual units",
            "totalActual=3000000000",
            "totalActual=" + std::to_string(s.totalActual),
            ok));
    }

    // T-B08: Zero target with actual production exports N/A achievement
    {
        ProductionManager mgr;
        mgr.addRecord({"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 0, 50, 50, 0, 0}, err);
        const std::string csvPath = "reports/test_zero_target_summary.csv";
        bool exported = exportShiftSummariesCsv(csvPath, mgr.getShiftSummaries(), err);
        std::ifstream in(csvPath);
        std::string header, row;
        std::getline(in, header);
        std::getline(in, row);
        bool ok = exported && row.find(",N/A,") != std::string::npos &&
                  row.find("Above Target") != std::string::npos;
        results.push_back(makeResult(
            "T-B08",
            "Boundary: Zero target with production shows N/A achievement",
            "Target=0, Actual=50",
            "AchievementPct=N/A, Above Target",
            ok ? "AchievementPct=N/A verified" : ("Row=" + row),
            ok));
        std::remove(csvPath.c_str());
    }

    // =========================================================================
    // D. STRESS TESTS (100, 1000, 10000, 100000 RECORDS)
    // =========================================================================

    const std::vector<std::size_t> stressSizes = {100, 1000, 10000, 100000};
    for (std::size_t i = 0; i < stressSizes.size(); ++i) {
        std::size_t sz = stressSizes[i];
        BenchmarkResult br = runSearchBenchmarkForSize(sz, 100);
        bool ok = (br.datasetSize == sz &&
                   br.resultsEquivalent &&
                   br.recordStructBytes == sizeof(ProductionRecord) &&
                   br.datasetMemoryBytes > 0 &&
                   br.sortedCopyMemoryBytes > 0);
        std::ostringstream actualOss;
        actualOss << "Lin=" << br.linearSearchAvgUs << "us, Bin=" << br.binarySearchAvgUs
                  << "us, Sort=" << br.sortTimeUs << "us, Mem=" << (br.datasetMemoryBytes / 1024)
                  << "KB, Equiv=" << (br.resultsEquivalent ? "true" : "false");
        results.push_back(makeResult(
            "T-S0" + std::to_string(i + 1),
            "Stress test & search equivalence (" + std::to_string(sz) + " records)",
            std::to_string(sz) + " synthetic records",
            "Equivalence=true, completes cleanly",
            actualOss.str(),
            ok));
    }

    // T-S05: Bulk addRecord of 100,000 synthetic rows (unique keys + O(1) duplicate check)
    {
        ProductionManager mgr;
        auto synthetic = generateSyntheticDataset(100000);
        std::size_t accepted = 0;
        for (const auto& rec : synthetic) {
            if (mgr.addRecord(rec, err)) {
                accepted++;
            }
        }
        bool ok = (accepted == 100000 && mgr.getRecordCount() == 100000);
        results.push_back(makeResult(
            "T-S05",
            "Bulk addRecord 100,000 unique synthetic rows (O(1) dedup)",
            "100,000 generated records",
            "Accepted=100000, no duplicate key wrap",
            "Accepted=" + std::to_string(accepted),
            ok));
    }

    return results;
}

} // namespace mpm::tests
