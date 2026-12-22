#pragma once

#include "ProductionRecord.h"

#include <cstddef>
#include <vector>

namespace mpm {

struct BenchmarkResult {
    std::size_t datasetSize = 0;
    int iterations = 0;
    double linearSearchTotalUs = 0.0;
    double linearSearchAvgUs = 0.0;
    double sortTimeUs = 0.0;
    double binarySearchTotalUs = 0.0;
    double binarySearchAvgUs = 0.0;
    bool resultsEquivalent = false;
};

/**
 * @brief Generates a deterministic synthetic dataset of the requested size
 *        across all 5 lines, 3 shifts, and 8 hourly slots.
 */
std::vector<ProductionRecord> generateSyntheticDataset(std::size_t count);

/**
 * @brief Benchmarks Linear Search vs Binary Search (with separate sort timing)
 *        for a given dataset size and iteration count.
 */
BenchmarkResult runSearchBenchmarkForSize(std::size_t datasetSize, int iterations = 500);

/**
 * @brief Runs the full benchmark suite for sizes {100, 1000, 10000, 100000}.
 */
std::vector<BenchmarkResult> runFullSearchBenchmarkSuite();

} // namespace mpm
