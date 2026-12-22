#include "Benchmark.h"
#include "SearchAlgorithms.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace mpm {

namespace {

std::size_t estimateStringHeapBytes(const std::string& s) {
    const char* ptr = s.data();
    const char* objBegin = reinterpret_cast<const char*>(&s);
    const char* objEnd = reinterpret_cast<const char*>(&s + 1);
    if (ptr >= objBegin && ptr < objEnd) {
        return 0; // Short String Optimization (SSO): stored inline in std::string
    }
    return s.capacity() + 1;
}

} // namespace

std::size_t estimateRecordsMemoryBytes(const std::vector<ProductionRecord>& records) {
    std::size_t total = records.capacity() * sizeof(ProductionRecord);
    for (const auto& rec : records) {
        total += estimateStringHeapBytes(rec.lineId);
        total += estimateStringHeapBytes(rec.machineId);
        total += estimateStringHeapBytes(rec.shift);
        total += estimateStringHeapBytes(rec.date);
        total += estimateStringHeapBytes(rec.hour);
    }
    return total;
}

std::vector<ProductionRecord> generateSyntheticDataset(std::size_t count) {
    std::vector<ProductionRecord> dataset;
    dataset.reserve(count);

    // Deterministic generation across multiple machines, dates, shifts, and hours
    for (std::size_t i = 0; i < count; ++i) {
        std::size_t lineIdx = i % NUM_PRODUCTION_LINES;
        std::size_t shiftIdx = (i / NUM_PRODUCTION_LINES) % NUM_SHIFTS;
        std::size_t hourIdx = (i / (NUM_PRODUCTION_LINES * NUM_SHIFTS)) % HOURS_PER_SHIFT;
        std::size_t machineNum = 101 + (lineIdx * 100) + ((i / 120) % 10);
        std::size_t dayOffset = (i / 1200) % 28;

        char dateBuf[16];
        std::snprintf(dateBuf, sizeof(dateBuf), "2026-12-%02zu", 1 + dayOffset);

        const std::string& shift = VALID_SHIFTS[shiftIdx];
        const std::string& hour = (shiftIdx == 0)
                                      ? MORNING_SLOTS[hourIdx]
                                      : (shiftIdx == 1 ? AFTERNOON_SLOTS[hourIdx]
                                                       : NIGHT_SLOTS[hourIdx]);

        int target = 100;
        int actual = 90 + static_cast<int>(i % 15);
        int rejected = static_cast<int>(i % 7);
        int accepted = actual - rejected;
        int downtime = static_cast<int>((i * 3) % 25);

        ProductionRecord rec;
        rec.lineId = VALID_LINES[lineIdx];
        rec.machineId = "M" + std::to_string(machineNum);
        rec.shift = shift;
        rec.date = dateBuf;
        rec.hour = hour;
        rec.target = target;
        rec.actual = actual;
        rec.accepted = accepted;
        rec.rejected = rejected;
        rec.downtimeMinutes = downtime;
        dataset.push_back(rec);
    }

    return dataset;
}

BenchmarkResult runSearchBenchmarkForSize(std::size_t datasetSize, int iterations) {
    BenchmarkResult result;
    result.datasetSize = datasetSize;
    result.iterations = iterations;

    std::vector<ProductionRecord> dataset = generateSyntheticDataset(datasetSize);

    // Build search keys: mix of existing records (first, middle, last) and non-existent
    std::vector<SearchKey> keys;
    keys.reserve(4);
    if (!dataset.empty()) {
        const auto& first = dataset.front();
        const auto& mid = dataset[dataset.size() / 2];
        const auto& last = dataset.back();
        keys.push_back({first.machineId, first.date, first.shift});
        keys.push_back({mid.machineId, mid.date, mid.shift});
        keys.push_back({last.machineId, last.date, last.shift});
    }
    keys.push_back({"M999", "2026-12-31", "Night"}); // Non-existent key

    // Verify equivalence once outside timed loop
    std::vector<ProductionRecord> sortedForCheck = prepareSortedCopyForBinarySearch(dataset);
    bool allEquivalent = true;
    for (const auto& k : keys) {
        auto linRes = linearSearchRecords(dataset, k);
        auto binRes = binarySearchRecords(sortedForCheck, k);
        if (!areSearchResultsEquivalent(linRes, binRes)) {
            allEquivalent = false;
            break;
        }
    }
    result.resultsEquivalent = allEquivalent;

    // Prevent compiler from optimizing away search results
    volatile std::size_t sink = 0;

    // 1. Measure Linear Search
    auto linStart = std::chrono::steady_clock::now();
    for (int iter = 0; iter < iterations; ++iter) {
        const SearchKey& key = keys[static_cast<std::size_t>(iter) % keys.size()];
        std::vector<ProductionRecord> found = linearSearchRecords(dataset, key);
        sink += found.size();
    }
    auto linEnd = std::chrono::steady_clock::now();
    result.linearSearchTotalUs =
        std::chrono::duration<double, std::micro>(linEnd - linStart).count();
    result.linearSearchAvgUs = result.linearSearchTotalUs / static_cast<double>(iterations);

    // 2. Measure Sorting Time separately (prerequisite for Binary Search)
    auto sortStart = std::chrono::steady_clock::now();
    std::vector<ProductionRecord> sortedDataset = prepareSortedCopyForBinarySearch(dataset);
    auto sortEnd = std::chrono::steady_clock::now();
    result.sortTimeUs =
        std::chrono::duration<double, std::micro>(sortEnd - sortStart).count();

    // 3. Measure Binary Search
    auto binStart = std::chrono::steady_clock::now();
    for (int iter = 0; iter < iterations; ++iter) {
        const SearchKey& key = keys[static_cast<std::size_t>(iter) % keys.size()];
        std::vector<ProductionRecord> found = binarySearchRecords(sortedDataset, key);
        sink += found.size();
    }
    auto binEnd = std::chrono::steady_clock::now();
    result.binarySearchTotalUs =
        std::chrono::duration<double, std::micro>(binEnd - binStart).count();
    result.binarySearchAvgUs = result.binarySearchTotalUs / static_cast<double>(iterations);

    result.recordStructBytes = sizeof(ProductionRecord);
    result.datasetMemoryBytes = estimateRecordsMemoryBytes(dataset);
    result.sortedCopyMemoryBytes = estimateRecordsMemoryBytes(sortedDataset);

    (void)sink;
    return result;
}

std::vector<BenchmarkResult> runFullSearchBenchmarkSuite() {
    const std::vector<std::size_t> sizes = {100, 1000, 10000, 100000};
    std::vector<BenchmarkResult> results;
    results.reserve(sizes.size());
    for (std::size_t sz : sizes) {
        results.push_back(runSearchBenchmarkForSize(sz, 500));
    }
    return results;
}

} // namespace mpm
