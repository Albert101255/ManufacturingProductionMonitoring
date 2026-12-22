#pragma once

#include "ProductionRecord.h"

#include <vector>

namespace mpm {

/**
 * @brief Manually implements Selection Sort to rank production lines.
 *        Primary criterion: totalActual descending.
 *        Secondary criterion: achievementPct descending.
 *        Tie-breaker: lineId ascending for deterministic ordering.
 */
void selectionSortLineRankings(std::vector<LineRanking>& rankings);

/**
 * @brief Returns true if ranking 'a' should be placed before ranking 'b'.
 */
bool compareLineRankings(const LineRanking& a, const LineRanking& b);

} // namespace mpm
