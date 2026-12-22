#pragma once

#include <array>
#include <cstddef>
#include <string>

namespace mpm {

constexpr std::size_t NUM_PRODUCTION_LINES = 5;
constexpr std::size_t NUM_SHIFTS = 3;
constexpr std::size_t HOURS_PER_SHIFT = 8;
constexpr double REJECTION_ALERT_THRESHOLD = 5.0;
constexpr int MAX_HOURLY_DOWNTIME_MINUTES = 60;

inline const std::array<std::string, NUM_PRODUCTION_LINES> VALID_LINES = {
    "L01", "L02", "L03", "L04", "L05"
};

inline const std::array<std::string, NUM_SHIFTS> VALID_SHIFTS = {
    "Morning", "Afternoon", "Night"
};

inline const std::array<std::string, HOURS_PER_SHIFT> MORNING_SLOTS = {
    "06:00-07:00", "07:00-08:00", "08:00-09:00", "09:00-10:00",
    "10:00-11:00", "11:00-12:00", "12:00-13:00", "13:00-14:00"
};

inline const std::array<std::string, HOURS_PER_SHIFT> AFTERNOON_SLOTS = {
    "14:00-15:00", "15:00-16:00", "16:00-17:00", "17:00-18:00",
    "18:00-19:00", "19:00-20:00", "20:00-21:00", "21:00-22:00"
};

inline const std::array<std::string, HOURS_PER_SHIFT> NIGHT_SLOTS = {
    "22:00-23:00", "23:00-00:00", "00:00-01:00", "01:00-02:00",
    "02:00-03:00", "03:00-04:00", "04:00-05:00", "05:00-06:00"
};

/**
 * @brief Represents one machine's production during a single hourly time slot.
 */
struct ProductionRecord {
    std::string lineId;
    std::string machineId;
    std::string shift;
    std::string date;
    std::string hour;
    int target = 0;
    int actual = 0;
    int accepted = 0;
    int rejected = 0;
    int downtimeMinutes = 0;
};

/**
 * @brief Aggregated production metrics for a specific date, line, and shift.
 */
struct ShiftSummary {
    std::string date;
    std::string lineId;
    std::string shift;
    int recordCount = 0;
    long long totalTarget = 0;
    long long totalActual = 0;
    long long totalAccepted = 0;
    long long totalRejected = 0;
    long long totalDowntime = 0;
    double achievementPct = 0.0;
    long long productionDiff = 0;
    double rejectionPct = 0.0;
    std::string targetStatus;
    bool alertTriggered = false;
};

/**
 * @brief Aggregated metrics for ranking a production line.
 */
struct LineRanking {
    int rank = 0;
    std::string lineId;
    long long totalTarget = 0;
    long long totalActual = 0;
    long long totalAccepted = 0;
    long long totalRejected = 0;
    long long totalDowntime = 0;
    double achievementPct = 0.0;
    double rejectionPct = 0.0;
};

/**
 * @brief Represents a quality rejection alert (either hourly record or shift-level).
 */
struct QualityAlert {
    std::string lineId;
    std::string machineId;
    std::string date;
    std::string shift;
    std::string hour;
    int rejected = 0;
    int actual = 0;
    double rejectionPct = 0.0;
    std::string alertStatus;
    bool isAggregated = false;
};

} // namespace mpm
