#pragma once

#include "ProductionRecord.h"

#include <string>
#include <vector>

namespace mpm {

/**
 * @brief Composite search key used by both Linear Search and Binary Search.
 */
struct SearchKey {
    std::string machineId;
    std::string date;
    std::string shift;
};

/**
 * @brief Compares two ProductionRecords by composite key (machineId, date, shift),
 *        with hour as tie-breaker for deterministic ordering.
 */
bool compareByCompositeKey(const ProductionRecord& a, const ProductionRecord& b);

/**
 * @brief Creates a sorted copy of the input records using the composite search key,
 *        preserving the original vector untouched.
 */
std::vector<ProductionRecord> prepareSortedCopyForBinarySearch(
    const std::vector<ProductionRecord>& records);

/**
 * @brief Linear Search over unsorted records. Time complexity: O(n).
 */
std::vector<ProductionRecord> linearSearchRecords(
    const std::vector<ProductionRecord>& records,
    const SearchKey& key);

/**
 * @brief Manual Binary Search over records sorted by (machineId, date, shift).
 *        Locates all matching hourly records in O(log n + k) time, where k is
 *        the number of matching records.
 */
std::vector<ProductionRecord> binarySearchRecords(
    const std::vector<ProductionRecord>& sortedRecords,
    const SearchKey& key);

/**
 * @brief Verifies that two search result sets contain equivalent records
 *        (ignoring order differences).
 */
bool areSearchResultsEquivalent(
    std::vector<ProductionRecord> a,
    std::vector<ProductionRecord> b);

} // namespace mpm
