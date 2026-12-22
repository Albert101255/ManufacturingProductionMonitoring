#pragma once

#include "ProductionRecord.h"

#include <string>
#include <vector>

namespace mpm {

struct ValidationResult {
    bool valid = false;
    std::string errorMessage;
};

std::string trim(const std::string& str);

bool isValidLineId(const std::string& lineId);
bool isValidMachineId(const std::string& machineId);
bool isValidShift(const std::string& shift);
bool isValidDate(const std::string& date);
bool isValidHourSlot(const std::string& shift, const std::string& hour);

bool isDuplicateRecord(const ProductionRecord& candidate,
                       const std::vector<ProductionRecord>& existingRecords);

ValidationResult validateProductionRecord(
    const ProductionRecord& record,
    const std::vector<ProductionRecord>& existingRecords);

std::string promptNonEmptyLine(const std::string& prompt);
std::string promptLine(const std::string& prompt);
int promptInt(const std::string& prompt, int minVal, int maxVal);

} // namespace mpm
