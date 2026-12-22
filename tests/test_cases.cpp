#include "test_cases.h"

#include "Benchmark.h"
#include "ProductionManager.h"
#include "ReportGenerator.h"
#include "SearchAlgorithms.h"
#include "SortingAlgorithms.h"
#include "Validation.h"

#include <cmath>
#include <cstdio>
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

    // T-N04: CSV export and escaping
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        std::filesystem::create_directories("reports");
        const std::string csvPath = "reports/test_export_records.csv";
        bool exported = exportProductionRecordsCsv(csvPath, mgr.getAllRecords(), err);
        std::ifstream in(csvPath);
        std::string header;
        std::getline(in, header);
        std::string escaped = escapeCsvField("A,B\"C");
        bool ok = exported &&
                  header == "LineID,MachineID,Shift,Date,Hour,Target,Actual,Accepted,Rejected,Downtime" &&
                  escaped == "\"A,B\"\"C\"";
        results.push_back(makeResult(
            "T-N04",
            "Export CSV with header & RFC-4180 escaping",
            "20 sample records -> reports/test_export_records.csv",
            "Exported=true, valid header & escaping",
            exported ? "Exported=true, header verified" : ("Failed: " + err),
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

    // T-B05: Exactly five production lines ranked by Selection Sort (including ties)
    {
        ProductionManager mgr;
        mgr.loadSampleDataset();
        auto rankings = mgr.computeLineRankings();
        bool ok = (rankings.size() == 5);
        for (std::size_t i = 1; i < rankings.size(); ++i) {
            if (rankings[i].totalActual > rankings[i - 1].totalActual) {
                ok = false;
            }
        }
        results.push_back(makeResult(
            "T-B05",
            "Boundary: Rank all 5 production lines (Selection Sort)",
            "Sample dataset across L01-L05",
            "5 lines ranked descending by Actual",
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

    // =========================================================================
    // D. STRESS TESTS (100, 1000, 10000, 100000 RECORDS)
    // =========================================================================

    const std::vector<std::size_t> stressSizes = {100, 1000, 10000, 100000};
    for (std::size_t i = 0; i < stressSizes.size(); ++i) {
        std::size_t sz = stressSizes[i];
        BenchmarkResult br = runSearchBenchmarkForSize(sz, 100);
        bool ok = (br.datasetSize == sz && br.resultsEquivalent);
        std::ostringstream actualOss;
        actualOss << "Lin=" << br.linearSearchAvgUs << "us, Bin=" << br.binarySearchAvgUs
                  << "us, Sort=" << br.sortTimeUs << "us, Equiv=" << (br.resultsEquivalent ? "true" : "false");
        results.push_back(makeResult(
            "T-S0" + std::to_string(i + 1),
            "Stress test & search equivalence (" + std::to_string(sz) + " records)",
            std::to_string(sz) + " synthetic records",
            "Equivalence=true, completes cleanly",
            actualOss.str(),
            ok));
    }

    return results;
}

} // namespace mpm::tests
