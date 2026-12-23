#pragma once

#include "ProductionRecord.h"

#include <string>
#include <vector>

namespace mpm {

std::string escapeCsvField(const std::string& field);
bool fileExists(const std::string& filePath);

bool exportProductionRecordsCsv(const std::string& filePath,
                                const std::vector<ProductionRecord>& records,
                                std::string& errorMessage);

bool exportShiftSummariesCsv(const std::string& filePath,
                             const std::vector<ShiftSummary>& summaries,
                             std::string& errorMessage);

bool exportLineRankingsCsv(const std::string& filePath,
                           const std::vector<LineRanking>& rankings,
                           std::string& errorMessage);

bool exportQualityAlertsCsv(const std::string& filePath,
                            const std::vector<QualityAlert>& recordAlerts,
                            const std::vector<QualityAlert>& shiftAlerts,
                            std::string& errorMessage);

} // namespace mpm
