#include "ProductionManager.h"
#include "SortingAlgorithms.h"
#include "Validation.h"

#include <fstream>
#include <map>
#include <sstream>
#include <tuple>

namespace mpm {

ProductionManager::ProductionManager() : productionLines_(VALID_LINES) {}

bool ProductionManager::addRecord(const ProductionRecord& record, std::string& errorMessage) {
    ProductionRecord normalized = record;
    normalized.lineId = normalizeId(normalized.lineId);
    normalized.machineId = normalizeId(normalized.machineId);
    normalized.shift = normalizeShift(normalized.shift);

    ValidationResult res = validateProductionRecord(normalized, recordKeys_);
    if (!res.valid) {
        errorMessage = res.errorMessage;
        return false;
    }
    recordKeys_.insert(makeRecordKey(normalized));
    records_.push_back(normalized);
    errorMessage.clear();
    return true;
}

void ProductionManager::clearRecords() {
    records_.clear();
    recordKeys_.clear();
}

const std::vector<ProductionRecord>& ProductionManager::getAllRecords() const {
    return records_;
}

std::vector<ProductionRecord> ProductionManager::getRecordsByLine(const std::string& lineId) const {
    std::vector<ProductionRecord> result;
    for (const auto& rec : records_) {
        if (rec.lineId == lineId) {
            result.push_back(rec);
        }
    }
    return result;
}

std::vector<ProductionRecord> ProductionManager::getRecordsByShift(const std::string& shift) const {
    std::vector<ProductionRecord> result;
    for (const auto& rec : records_) {
        if (rec.shift == shift) {
            result.push_back(rec);
        }
    }
    return result;
}

std::vector<ProductionRecord> ProductionManager::getRecordsByDate(const std::string& date) const {
    std::vector<ProductionRecord> result;
    for (const auto& rec : records_) {
        if (rec.date == date) {
            result.push_back(rec);
        }
    }
    return result;
}

std::size_t ProductionManager::getRecordCount() const {
    return records_.size();
}

const std::array<std::string, NUM_PRODUCTION_LINES>& ProductionManager::getProductionLines() const {
    return productionLines_;
}

double ProductionManager::calculateTargetAchievement(long long totalActual, long long totalTarget) {
    if (totalTarget <= 0) {
        return 0.0;
    }
    return (static_cast<double>(totalActual) / static_cast<double>(totalTarget)) * 100.0;
}

double ProductionManager::calculateRejectionPercentage(long long totalRejected, long long totalActual) {
    if (totalActual <= 0) {
        return 0.0;
    }
    return (static_cast<double>(totalRejected) / static_cast<double>(totalActual)) * 100.0;
}

std::string ProductionManager::classifyTargetStatus(long long totalActual, long long totalTarget) {
    if (totalActual > totalTarget) {
        return "Above Target";
    }
    if (totalActual == totalTarget) {
        return "On Target";
    }
    return "Below Target";
}

bool ProductionManager::isRejectionAlert(double rejectionPct) {
    return rejectionPct > REJECTION_ALERT_THRESHOLD;
}

ShiftSummary ProductionManager::calculateShiftSummary(const std::string& date,
                                                      const std::string& lineId,
                                                      const std::string& shift) const {
    ShiftSummary summary;
    summary.date = date;
    summary.lineId = lineId;
    summary.shift = shift;

    for (const auto& rec : records_) {
        if (rec.date == date && rec.lineId == lineId && rec.shift == shift) {
            summary.recordCount++;
            summary.totalTarget += rec.target;
            summary.totalActual += rec.actual;
            summary.totalAccepted += rec.accepted;
            summary.totalRejected += rec.rejected;
            summary.totalDowntime += rec.downtimeMinutes;
        }
    }

    summary.achievementPct = calculateTargetAchievement(summary.totalActual, summary.totalTarget);
    summary.productionDiff = summary.totalActual - summary.totalTarget;
    summary.rejectionPct = calculateRejectionPercentage(summary.totalRejected, summary.totalActual);
    summary.targetStatus = classifyTargetStatus(summary.totalActual, summary.totalTarget);
    summary.alertTriggered = isRejectionAlert(summary.rejectionPct);

    return summary;
}

std::vector<ShiftSummary> ProductionManager::getShiftSummaries(
    const std::string& filterDate,
    const std::string& filterLine,
    const std::string& filterShift) const {

    std::map<std::tuple<std::string, std::string, std::string>, ShiftSummary> grouped;

    for (const auto& rec : records_) {
        if (!filterDate.empty() && rec.date != filterDate) {
            continue;
        }
        if (!filterLine.empty() && rec.lineId != filterLine) {
            continue;
        }
        if (!filterShift.empty() && rec.shift != filterShift) {
            continue;
        }

        auto key = std::make_tuple(rec.date, rec.lineId, rec.shift);
        auto& summary = grouped[key];
        if (summary.recordCount == 0) {
            summary.date = rec.date;
            summary.lineId = rec.lineId;
            summary.shift = rec.shift;
        }
        summary.recordCount++;
        summary.totalTarget += rec.target;
        summary.totalActual += rec.actual;
        summary.totalAccepted += rec.accepted;
        summary.totalRejected += rec.rejected;
        summary.totalDowntime += rec.downtimeMinutes;
    }

    std::vector<ShiftSummary> results;
    results.reserve(grouped.size());
    for (auto& entry : grouped) {
        ShiftSummary& s = entry.second;
        s.achievementPct = calculateTargetAchievement(s.totalActual, s.totalTarget);
        s.productionDiff = s.totalActual - s.totalTarget;
        s.rejectionPct = calculateRejectionPercentage(s.totalRejected, s.totalActual);
        s.targetStatus = classifyTargetStatus(s.totalActual, s.totalTarget);
        s.alertTriggered = isRejectionAlert(s.rejectionPct);
        results.push_back(s);
    }

    return results;
}

std::vector<QualityAlert> ProductionManager::getRecordLevelAlerts() const {
    std::vector<QualityAlert> alerts;
    for (const auto& rec : records_) {
        double pct = calculateRejectionPercentage(rec.rejected, rec.actual);
        if (isRejectionAlert(pct)) {
            QualityAlert alert;
            alert.lineId = rec.lineId;
            alert.machineId = rec.machineId;
            alert.date = rec.date;
            alert.shift = rec.shift;
            alert.hour = rec.hour;
            alert.rejected = rec.rejected;
            alert.actual = rec.actual;
            alert.rejectionPct = pct;
            alert.alertStatus = "ALERT (>5%)";
            alert.isAggregated = false;
            alerts.push_back(alert);
        }
    }
    return alerts;
}

std::vector<QualityAlert> ProductionManager::getShiftLevelAlerts() const {
    std::vector<QualityAlert> alerts;
    std::vector<ShiftSummary> summaries = getShiftSummaries();
    for (const auto& s : summaries) {
        if (s.alertTriggered) {
            QualityAlert alert;
            alert.lineId = s.lineId;
            alert.machineId = "ALL (Shift)";
            alert.date = s.date;
            alert.shift = s.shift;
            alert.hour = "Full Shift";
            alert.rejected = s.totalRejected;
            alert.actual = s.totalActual;
            alert.rejectionPct = s.rejectionPct;
            alert.alertStatus = "SHIFT ALERT (>5%)";
            alert.isAggregated = true;
            alerts.push_back(alert);
        }
    }
    return alerts;
}

std::vector<LineRanking> ProductionManager::computeLineRankings(const std::string& filterDate) const {
    std::vector<LineRanking> rankings;
    rankings.reserve(NUM_PRODUCTION_LINES);

    for (const auto& lineId : productionLines_) {
        LineRanking lr;
        lr.lineId = lineId;

        for (const auto& rec : records_) {
            if (rec.lineId != lineId) {
                continue;
            }
            if (!filterDate.empty() && rec.date != filterDate) {
                continue;
            }
            lr.totalTarget += rec.target;
            lr.totalActual += rec.actual;
            lr.totalAccepted += rec.accepted;
            lr.totalRejected += rec.rejected;
            lr.totalDowntime += rec.downtimeMinutes;
        }

        lr.achievementPct = calculateTargetAchievement(lr.totalActual, lr.totalTarget);
        lr.rejectionPct = calculateRejectionPercentage(lr.totalRejected, lr.totalActual);
        rankings.push_back(lr);
    }

    selectionSortLineRankings(rankings);
    return rankings;
}

std::size_t ProductionManager::loadSampleDataset() {
    std::vector<ProductionRecord> samples;
    std::ifstream csv("data/sample_data.csv");
    if (!csv.is_open()) {
        csv.open("../data/sample_data.csv");
    }
    if (csv.is_open()) {
        std::string line;
        std::getline(csv, line); // skip header
        while (std::getline(csv, line)) {
            line = trim(line);
            if (line.empty()) {
                continue;
            }
            std::stringstream ss(line);
            std::string lineId, machineId, shift, date, hour;
            std::string targetStr, actualStr, acceptedStr, rejectedStr, downtimeStr;
            if (std::getline(ss, lineId, ',') &&
                std::getline(ss, machineId, ',') &&
                std::getline(ss, shift, ',') &&
                std::getline(ss, date, ',') &&
                std::getline(ss, hour, ',') &&
                std::getline(ss, targetStr, ',') &&
                std::getline(ss, actualStr, ',') &&
                std::getline(ss, acceptedStr, ',') &&
                std::getline(ss, rejectedStr, ',') &&
                std::getline(ss, downtimeStr)) {
                try {
                    ProductionRecord rec;
                    rec.lineId = trim(lineId);
                    rec.machineId = trim(machineId);
                    rec.shift = normalizeShift(shift);
                    rec.date = trim(date);
                    rec.hour = trim(hour);
                    rec.target = std::stoi(trim(targetStr));
                    rec.actual = std::stoi(trim(actualStr));
                    rec.accepted = std::stoi(trim(acceptedStr));
                    rec.rejected = std::stoi(trim(rejectedStr));
                    rec.downtimeMinutes = std::stoi(trim(downtimeStr));
                    samples.push_back(rec);
                } catch (...) {
                    continue;
                }
            }
        }
    }

    if (samples.empty()) {
        samples = {
            {"L01", "M101", "Morning", "2026-12-22", "06:00-07:00", 100, 98, 95, 3, 5},
            {"L01", "M101", "Morning", "2026-12-22", "07:00-08:00", 100, 102, 99, 3, 0},
            {"L01", "M101", "Morning", "2026-12-22", "08:00-09:00", 100, 100, 96, 4, 5},
            {"L01", "M101", "Morning", "2026-12-22", "09:00-10:00", 100, 95, 90, 5, 15},
            {"L01", "M101", "Morning", "2026-12-22", "10:00-11:00", 100, 100, 95, 5, 0},
            {"L01", "M101", "Morning", "2026-12-22", "11:00-12:00", 100, 96, 94, 2, 10},
            {"L01", "M101", "Morning", "2026-12-22", "12:00-13:00", 100, 99, 96, 3, 5},
            {"L01", "M101", "Morning", "2026-12-22", "13:00-14:00", 100, 90, 88, 2, 15},
            {"L02", "M201", "Morning", "2026-12-22", "06:00-07:00", 120, 125, 122, 3, 0},
            {"L02", "M201", "Morning", "2026-12-22", "07:00-08:00", 120, 118, 114, 4, 5},
            {"L02", "M202", "Afternoon", "2026-12-22", "14:00-15:00", 110, 112, 109, 3, 5},
            {"L02", "M202", "Afternoon", "2026-12-22", "15:00-16:00", 110, 105, 101, 4, 10},
            {"L03", "M301", "Afternoon", "2026-12-22", "16:00-17:00", 90, 80, 72, 8, 20},
            {"L03", "M301", "Afternoon", "2026-12-22", "17:00-18:00", 90, 85, 78, 7, 15},
            {"L03", "M302", "Night", "2026-12-22", "22:00-23:00", 90, 88, 85, 3, 10},
            {"L04", "M401", "Night", "2026-12-22", "23:00-00:00", 80, 0, 0, 0, 60},
            {"L04", "M401", "Night", "2026-12-22", "00:00-01:00", 80, 75, 73, 2, 10},
            {"L04", "M402", "Morning", "2026-12-23", "08:00-09:00", 85, 86, 84, 2, 0},
            {"L05", "M501", "Morning", "2026-12-22", "09:00-10:00", 110, 110, 107, 3, 0},
            {"L05", "M501", "Night", "2026-12-23", "01:00-02:00", 110, 104, 96, 8, 12}
        };
    }

    std::size_t addedCount = 0;
    std::string err;
    for (const auto& rec : samples) {
        if (addRecord(rec, err)) {
            addedCount++;
        }
    }
    return addedCount;
}

} // namespace mpm
