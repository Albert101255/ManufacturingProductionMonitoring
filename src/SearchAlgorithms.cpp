#include "SearchAlgorithms.h"
#include "Validation.h"

#include <algorithm>
#include <tuple>

namespace mpm {

namespace {

int compareRecordToKey(const ProductionRecord& rec, const SearchKey& key) {
    if (rec.machineId != key.machineId) {
        return rec.machineId < key.machineId ? -1 : 1;
    }
    if (rec.date != key.date) {
        return rec.date < key.date ? -1 : 1;
    }
    if (rec.shift != key.shift) {
        return rec.shift < key.shift ? -1 : 1;
    }
    return 0;
}

} // namespace

bool compareByCompositeKey(const ProductionRecord& a, const ProductionRecord& b) {
    return std::tie(a.machineId, a.date, a.shift, a.hour) <
           std::tie(b.machineId, b.date, b.shift, b.hour);
}

std::vector<ProductionRecord> prepareSortedCopyForBinarySearch(
    const std::vector<ProductionRecord>& records) {
    std::vector<ProductionRecord> sorted = records;
    std::sort(sorted.begin(), sorted.end(), compareByCompositeKey);
    return sorted;
}

std::vector<ProductionRecord> linearSearchRecords(
    const std::vector<ProductionRecord>& records,
    const SearchKey& key) {
    SearchKey normKey{normalizeId(key.machineId), trim(key.date), normalizeShift(key.shift)};
    std::vector<ProductionRecord> matches;
    for (const auto& rec : records) {
        if (normalizeId(rec.machineId) == normKey.machineId &&
            rec.date == normKey.date &&
            rec.shift == normKey.shift) {
            matches.push_back(rec);
        }
    }
    return matches;
}

std::vector<ProductionRecord> binarySearchRecords(
    const std::vector<ProductionRecord>& sortedRecords,
    const SearchKey& key) {
    std::vector<ProductionRecord> matches;
    if (sortedRecords.empty()) {
        return matches;
    }

    SearchKey normKey{normalizeId(key.machineId), trim(key.date), normalizeShift(key.shift)};

    // Manual binary search to find the first index >= key (lower bound)
    std::size_t left = 0;
    std::size_t right = sortedRecords.size();
    while (left < right) {
        std::size_t mid = left + (right - left) / 2;
        if (compareRecordToKey(sortedRecords[mid], normKey) < 0) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }

    // Collect all consecutive records matching the composite key
    for (std::size_t idx = left; idx < sortedRecords.size(); ++idx) {
        if (compareRecordToKey(sortedRecords[idx], normKey) != 0) {
            break;
        }
        matches.push_back(sortedRecords[idx]);
    }

    return matches;
}

bool areSearchResultsEquivalent(
    std::vector<ProductionRecord> a,
    std::vector<ProductionRecord> b) {
    if (a.size() != b.size()) {
        return false;
    }
    std::sort(a.begin(), a.end(), compareByCompositeKey);
    std::sort(b.begin(), b.end(), compareByCompositeKey);
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].lineId != b[i].lineId ||
            a[i].machineId != b[i].machineId ||
            a[i].shift != b[i].shift ||
            a[i].date != b[i].date ||
            a[i].hour != b[i].hour ||
            a[i].target != b[i].target ||
            a[i].actual != b[i].actual ||
            a[i].accepted != b[i].accepted ||
            a[i].rejected != b[i].rejected ||
            a[i].downtimeMinutes != b[i].downtimeMinutes) {
            return false;
        }
    }
    return true;
}

} // namespace mpm
