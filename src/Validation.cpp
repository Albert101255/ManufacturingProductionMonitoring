#include "Validation.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>

namespace mpm {

std::string trim(const std::string& str) {
    auto first = std::find_if_not(str.begin(), str.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });
    if (first == str.end()) {
        return "";
    }
    auto last = std::find_if_not(str.rbegin(), str.rend(), [](unsigned char ch) {
        return std::isspace(ch);
    }).base();
    return std::string(first, last);
}

std::string normalizeId(const std::string& id) {
    std::string cleaned = trim(id);
    for (char& ch : cleaned) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return cleaned;
}

std::string normalizeShift(const std::string& shift) {
    std::string cleaned = trim(shift);
    std::string lower;
    lower.reserve(cleaned.size());
    for (unsigned char ch : cleaned) {
        lower.push_back(static_cast<char>(std::tolower(ch)));
    }
    if (lower == "morning") {
        return "Morning";
    }
    if (lower == "afternoon") {
        return "Afternoon";
    }
    if (lower == "night") {
        return "Night";
    }
    return cleaned;
}

std::string makeRecordKey(const ProductionRecord& record) {
    return record.machineId + '\x1F' + record.date + '\x1F' + record.shift + '\x1F' + record.hour;
}

bool isValidLineId(const std::string& lineId) {
    return std::find(VALID_LINES.begin(), VALID_LINES.end(), lineId) != VALID_LINES.end();
}

bool isValidMachineId(const std::string& machineId) {
    return !trim(machineId).empty();
}

bool isValidShift(const std::string& shift) {
    return std::find(VALID_SHIFTS.begin(), VALID_SHIFTS.end(), shift) != VALID_SHIFTS.end();
}

namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

} // namespace

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) {
            return false;
        }
    }

    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));

    if (year < 2000 || year > 2100) {
        return false;
    }
    if (month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    return true;
}

bool isValidHourSlot(const std::string& shift, const std::string& hour) {
    if (shift == "Morning") {
        return std::find(MORNING_SLOTS.begin(), MORNING_SLOTS.end(), hour) != MORNING_SLOTS.end();
    }
    if (shift == "Afternoon") {
        return std::find(AFTERNOON_SLOTS.begin(), AFTERNOON_SLOTS.end(), hour) != AFTERNOON_SLOTS.end();
    }
    if (shift == "Night") {
        return std::find(NIGHT_SLOTS.begin(), NIGHT_SLOTS.end(), hour) != NIGHT_SLOTS.end();
    }
    return false;
}

bool isDuplicateRecord(const ProductionRecord& candidate,
                       const std::vector<ProductionRecord>& existingRecords) {
    for (const auto& rec : existingRecords) {
        if (rec.machineId == candidate.machineId &&
            rec.date == candidate.date &&
            rec.shift == candidate.shift &&
            rec.hour == candidate.hour) {
            return true;
        }
    }
    return false;
}

bool isDuplicateRecord(const ProductionRecord& candidate,
                       const std::unordered_set<std::string>& existingKeys) {
    return existingKeys.find(makeRecordKey(candidate)) != existingKeys.end();
}

namespace {

ValidationResult validateRecordFields(const ProductionRecord& record) {
    if (!isValidLineId(record.lineId)) {
        return {false, "Invalid Line ID. Supported lines: L01, L02, L03, L04, L05."};
    }
    if (!isValidMachineId(record.machineId)) {
        return {false, "Machine ID cannot be empty."};
    }
    if (!isValidShift(record.shift)) {
        return {false, "Invalid Shift. Supported shifts: Morning, Afternoon, Night."};
    }
    if (!isValidDate(record.date)) {
        return {false, "Invalid Date. Expected valid calendar date in YYYY-MM-DD format."};
    }
    if (!isValidHourSlot(record.shift, record.hour)) {
        return {false, "Invalid hourly slot for the selected shift (must be one of the 8 shift slots)."};
    }
    if (record.target < 0) {
        return {false, "Target production cannot be negative."};
    }
    if (record.actual < 0) {
        return {false, "Actual production cannot be negative."};
    }
    if (record.accepted < 0 || record.rejected < 0) {
        return {false, "Accepted and rejected counts cannot be negative."};
    }
    if (static_cast<long long>(record.accepted) + static_cast<long long>(record.rejected) !=
        static_cast<long long>(record.actual)) {
        return {false, "Accepted + Rejected must equal Actual production."};
    }
    if (record.downtimeMinutes < 0 || record.downtimeMinutes > MAX_HOURLY_DOWNTIME_MINUTES) {
        return {false, "Downtime must be between 0 and 60 minutes per hourly record."};
    }
    return {true, ""};
}

} // namespace

ValidationResult validateProductionRecord(
    const ProductionRecord& record,
    const std::vector<ProductionRecord>& existingRecords) {

    ValidationResult fieldRes = validateRecordFields(record);
    if (!fieldRes.valid) {
        return fieldRes;
    }
    if (isDuplicateRecord(record, existingRecords)) {
        return {false, "Duplicate record: an entry already exists for this Machine, Date, Shift, and Hour."};
    }
    return {true, ""};
}

ValidationResult validateProductionRecord(
    const ProductionRecord& record,
    const std::unordered_set<std::string>& existingKeys) {

    ValidationResult fieldRes = validateRecordFields(record);
    if (!fieldRes.valid) {
        return fieldRes;
    }
    if (isDuplicateRecord(record, existingKeys)) {
        return {false, "Duplicate record: an entry already exists for this Machine, Date, Shift, and Hour."};
    }
    return {true, ""};
}

std::string promptLine(const std::string& prompt) {
    std::string input;
    std::cout << prompt;
    if (!std::getline(std::cin, input)) {
        if (std::cin.eof()) {
            throw InputEofException();
        }
        std::cin.clear();
        return "";
    }
    return trim(input);
}

std::string promptNonEmptyLine(const std::string& prompt) {
    while (true) {
        std::string value = promptLine(prompt);
        if (!value.empty()) {
            return value;
        }
        std::cout << "  [Error] Input cannot be empty. Please try again.\n";
    }
}

int promptInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::string line = promptLine(prompt);
        if (line.empty()) {
            std::cout << "  [Error] Please enter a valid integer.\n";
            continue;
        }
        std::stringstream ss(line);
        int value = 0;
        char extra = '\0';
        if (!(ss >> value) || (ss >> extra)) {
            std::cout << "  [Error] Invalid numeric input '" << line << "'. Please enter an integer.\n";
            continue;
        }
        if (value < minVal || value > maxVal) {
            std::cout << "  [Error] Value must be between " << minVal << " and " << maxVal << ".\n";
            continue;
        }
        return value;
    }
}

} // namespace mpm
