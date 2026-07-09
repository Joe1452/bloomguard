#pragma once

#include <string>

namespace bloomguard {

/// Jaccard index over two Bloom-filter bit strings (each a run of '0'/'1').
///
/// Returns |A ∩ B| / |A ∪ B| where A and B are the sets of bit positions set
/// to 1. The result lies in [0, 1]; 1.0 means the two filters are identical.
double calculateJaccard(const std::string& filterA, const std::string& filterB);

/// Convenience predicate: true when the Jaccard index meets the configured
/// similarity threshold (see Config.hpp).
bool isSimilar(const std::string& filterA, const std::string& filterB);

} // namespace bloomguard
