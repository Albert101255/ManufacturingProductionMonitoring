#include "SortingAlgorithms.h"

#include <utility>

namespace mpm {

bool compareLineRankings(const LineRanking& a, const LineRanking& b) {
    if (a.achievementPct != b.achievementPct) {
        return a.achievementPct > b.achievementPct;
    }
    if (a.totalActual != b.totalActual) {
        return a.totalActual > b.totalActual;
    }
    return a.lineId < b.lineId;
}

void selectionSortLineRankings(std::vector<LineRanking>& rankings) {
    const std::size_t n = rankings.size();
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t bestIdx = i;
        for (std::size_t j = i + 1; j < n; ++j) {
            if (compareLineRankings(rankings[j], rankings[bestIdx])) {
                bestIdx = j;
            }
        }
        if (bestIdx != i) {
            std::swap(rankings[i], rankings[bestIdx]);
        }
    }

    // Assign ranks consistently, handling ties in both primary & secondary criteria
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0 &&
            rankings[i].totalActual == rankings[i - 1].totalActual &&
            rankings[i].achievementPct == rankings[i - 1].achievementPct) {
            rankings[i].rank = rankings[i - 1].rank;
        } else {
            rankings[i].rank = static_cast<int>(i) + 1;
        }
    }
}

} // namespace mpm
