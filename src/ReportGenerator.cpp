#include "ReportGenerator.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace mpm {

namespace {

bool ensureParentDirectoryExists(const std::string& filePath, std::string& errorMessage) {
    std::filesystem::path parent = std::filesystem::path(filePath).parent_path();
    if (parent.empty()) {
        return true;
    }
    std::error_code ec;
    std::filesystem::create_directories(parent, ec);
    if (ec) {
        errorMessage = "Failed to create directory '" + parent.string() + "': " + ec.message();
        return false;
    }
    return true;
}

} // namespace

std::string escapeCsvField(const std::string& field) {
    bool needsQuotes = false;
    for (char ch : field) {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return field;
    }

    std::string escaped = "\"";
    for (char ch : field) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += "\"";
    return escaped;
}

bool fileExists(const std::string& filePath) {
    std::ifstream in(filePath);
    return in.good();
}

bool exportProductionRecordsCsv(const std::string& filePath,
                                const std::vector<ProductionRecord>& records,
                                std::string& errorMessage) {
    if (!ensureParentDirectoryExists(filePath, errorMessage)) {
        return false;
    }
    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Failed to open file for writing: " + filePath;
        return false;
    }

    out << "LineID,MachineID,Shift,Date,Hour,Target,Actual,Accepted,Rejected,Downtime\n";
    for (const auto& rec : records) {
        out << escapeCsvField(rec.lineId) << ','
            << escapeCsvField(rec.machineId) << ','
            << escapeCsvField(rec.shift) << ','
            << escapeCsvField(rec.date) << ','
            << escapeCsvField(rec.hour) << ','
            << rec.target << ','
            << rec.actual << ','
            << rec.accepted << ','
            << rec.rejected << ','
            << rec.downtimeMinutes << '\n';
    }

    if (!out.good()) {
        errorMessage = "Write error occurred while exporting to: " + filePath;
        return false;
    }
    return true;
}

bool exportShiftSummariesCsv(const std::string& filePath,
                             const std::vector<ShiftSummary>& summaries,
                             std::string& errorMessage) {
    if (!ensureParentDirectoryExists(filePath, errorMessage)) {
        return false;
    }
    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Failed to open file for writing: " + filePath;
        return false;
    }

    out << "Date,LineID,Shift,Slots,TotalTarget,TotalActual,TotalAccepted,TotalRejected,"
           "ProductionDiff,AchievementPct,RejectionPct,TotalDowntimeMin,TargetStatus,QualityAlert\n";
    out << std::fixed << std::setprecision(2);
    for (const auto& s : summaries) {
        out << escapeCsvField(s.date) << ','
            << escapeCsvField(s.lineId) << ','
            << escapeCsvField(s.shift) << ','
            << s.recordCount << ','
            << s.totalTarget << ','
            << s.totalActual << ','
            << s.totalAccepted << ','
            << s.totalRejected << ','
            << s.productionDiff << ',';
        if (s.totalTarget > 0) {
            out << s.achievementPct;
        } else {
            out << "N/A";
        }
        out << ','
            << s.rejectionPct << ','
            << s.totalDowntime << ','
            << escapeCsvField(s.targetStatus) << ','
            << (s.alertTriggered ? "ALERT (>5%)" : "Normal") << '\n';
    }

    if (!out.good()) {
        errorMessage = "Write error occurred while exporting to: " + filePath;
        return false;
    }
    return true;
}

bool exportLineRankingsCsv(const std::string& filePath,
                           const std::vector<LineRanking>& rankings,
                           std::string& errorMessage) {
    if (!ensureParentDirectoryExists(filePath, errorMessage)) {
        return false;
    }
    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Failed to open file for writing: " + filePath;
        return false;
    }

    out << "Rank,LineID,TotalTarget,TotalActual,TotalAccepted,TotalRejected,"
           "AchievementPct,RejectionPct,TotalDowntimeMin\n";
    out << std::fixed << std::setprecision(2);
    for (const auto& lr : rankings) {
        out << lr.rank << ','
            << escapeCsvField(lr.lineId) << ','
            << lr.totalTarget << ','
            << lr.totalActual << ','
            << lr.totalAccepted << ','
            << lr.totalRejected << ',';
        if (lr.totalTarget > 0) {
            out << lr.achievementPct;
        } else {
            out << "N/A";
        }
        out << ','
            << lr.rejectionPct << ','
            << lr.totalDowntime << '\n';
    }

    if (!out.good()) {
        errorMessage = "Write error occurred while exporting to: " + filePath;
        return false;
    }
    return true;
}

bool exportQualityAlertsCsv(const std::string& filePath,
                            const std::vector<QualityAlert>& recordAlerts,
                            const std::vector<QualityAlert>& shiftAlerts,
                            std::string& errorMessage) {
    if (!ensureParentDirectoryExists(filePath, errorMessage)) {
        return false;
    }
    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Failed to open file for writing: " + filePath;
        return false;
    }

    out << "AlertScope,LineID,MachineID,Date,Shift,Hour,Rejected,Actual,RejectionPct,AlertStatus\n";
    out << std::fixed << std::setprecision(2);

    auto writeAlertRow = [&out](const QualityAlert& a) {
        out << (a.isAggregated ? "Shift-Level" : "Hourly-Record") << ','
            << escapeCsvField(a.lineId) << ','
            << escapeCsvField(a.machineId) << ','
            << escapeCsvField(a.date) << ','
            << escapeCsvField(a.shift) << ','
            << escapeCsvField(a.hour) << ','
            << a.rejected << ','
            << a.actual << ','
            << a.rejectionPct << ','
            << escapeCsvField(a.alertStatus) << '\n';
    };

    for (const auto& a : recordAlerts) {
        writeAlertRow(a);
    }
    for (const auto& a : shiftAlerts) {
        writeAlertRow(a);
    }

    if (!out.good()) {
        errorMessage = "Write error occurred while exporting to: " + filePath;
        return false;
    }
    return true;
}

} // namespace mpm
