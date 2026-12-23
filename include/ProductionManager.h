#pragma once

#include "ProductionRecord.h"

#include <array>
#include <cstddef>
#include <string>
#include <unordered_set>
#include <vector>

namespace mpm {

/**
 * @brief Core manager for storing hourly production records and computing
 *        shift totals, quality alerts, and production line rankings.
 */
class ProductionManager {
public:
    ProductionManager();

    bool addRecord(const ProductionRecord& record, std::string& errorMessage);
    void clearRecords();

    const std::vector<ProductionRecord>& getAllRecords() const;
    std::vector<ProductionRecord> getRecordsByLine(const std::string& lineId) const;
    std::vector<ProductionRecord> getRecordsByShift(const std::string& shift) const;
    std::vector<ProductionRecord> getRecordsByDate(const std::string& date) const;
    std::size_t getRecordCount() const;

    const std::array<std::string, NUM_PRODUCTION_LINES>& getProductionLines() const;

    std::size_t loadSampleDataset();

    // Shift & Quality calculations
    static double calculateTargetAchievement(long long totalActual, long long totalTarget);
    static double calculateRejectionPercentage(long long totalRejected, long long totalActual);
    static std::string classifyTargetStatus(long long totalActual, long long totalTarget);
    static bool isRejectionAlert(double rejectionPct);

    ShiftSummary calculateShiftSummary(const std::string& date,
                                       const std::string& lineId,
                                       const std::string& shift) const;

    std::vector<ShiftSummary> getShiftSummaries(
        const std::string& filterDate = "",
        const std::string& filterLine = "",
        const std::string& filterShift = "") const;

    std::vector<QualityAlert> getRecordLevelAlerts() const;
    std::vector<QualityAlert> getShiftLevelAlerts() const;

    std::vector<LineRanking> computeLineRankings(const std::string& filterDate = "") const;

private:
    std::vector<ProductionRecord> records_;
    std::unordered_set<std::string> recordKeys_;
    std::array<std::string, NUM_PRODUCTION_LINES> productionLines_;
};

} // namespace mpm
