#include "ReportGenerator.h"

#include <fstream>
#include <iomanip>
#include <sstream>

namespace mpm {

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

bool exportLineRankingsCsv(const std::string& filePath,
                           const std::vector<LineRanking>& rankings,
                           std::string& errorMessage) {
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
            << lr.totalRejected << ','
            << lr.achievementPct << ','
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
