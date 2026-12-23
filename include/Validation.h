#pragma once

#include "ProductionRecord.h"

#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace mpm {

/**
 * @brief Thrown when standard input reaches EOF (e.g., Ctrl+D or closed pipe).
 */
class InputEofException : public std::runtime_error {
public:
    InputEofException() : std::runtime_error("End of input stream reached") {}
};

struct ValidationResult {
    bool valid = false;
    std::string errorMessage;
};

std::string trim(const std::string& str);
std::string normalizeId(const std::string& id);
std::string normalizeShift(const std::string& shift);
std::string makeRecordKey(const ProductionRecord& record);

bool isValidLineId(const std::string& lineId);
bool isValidMachineId(const std::string& machineId);
bool isValidShift(const std::string& shift);
bool isValidDate(const std::string& date);
bool isValidHourSlot(const std::string& shift, const std::string& hour);

bool isDuplicateRecord(const ProductionRecord& candidate,
                       const std::vector<ProductionRecord>& existingRecords);
bool isDuplicateRecord(const ProductionRecord& candidate,
                       const std::unordered_set<std::string>& existingKeys);

ValidationResult validateProductionRecord(
    const ProductionRecord& record,
    const std::vector<ProductionRecord>& existingRecords);

ValidationResult validateProductionRecord(
    const ProductionRecord& record,
    const std::unordered_set<std::string>& existingKeys);

std::string promptNonEmptyLine(const std::string& prompt);
std::string promptLine(const std::string& prompt);
int promptInt(const std::string& prompt, int minVal, int maxVal);

} // namespace mpm
