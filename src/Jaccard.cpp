#include "bloomguard/Jaccard.hpp"

#include <algorithm>

#include "bloomguard/Config.hpp"

namespace bloomguard {

double calculateJaccard(const std::string& filterA, const std::string& filterB) {
    // Filters are expected to be the same length; comparing over the shorter
    // one keeps this safe if a malformed line is ever passed in.
    const std::size_t n = std::min(filterA.length(), filterB.length());

    std::size_t intersection = 0;
    std::size_t unionCount = 0;

    for (std::size_t i = 0; i < n; ++i) {
        const bool a = filterA[i] == '1';
        const bool b = filterB[i] == '1';
        if (a && b) ++intersection;
        if (a || b) ++unionCount;
    }

    return unionCount > 0
               ? static_cast<double>(intersection) / static_cast<double>(unionCount)
               : 0.0;
}

bool isSimilar(const std::string& filterA, const std::string& filterB) {
    return calculateJaccard(filterA, filterB) >= kSimilarityThreshold;
}

} // namespace bloomguard
