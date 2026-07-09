#pragma once

#include <cstddef>

namespace bloomguard {

/// Number of bits in every Bloom filter.
inline constexpr std::size_t kFilterSize = 1000;

/// Total number of hash functions used per bigram. Half are derived from
/// MD5 and half from SHA-256 (integer division, so with 15 this is 7 + 8).
inline constexpr std::size_t kNumHashes = 15;

/// Two passwords are reported as "similar" when their Jaccard index over the
/// Bloom-filter bit sets is at least this value. Chosen empirically in the
/// original coursework to balance false positives against false negatives.
inline constexpr double kSimilarityThreshold = 0.7;

} // namespace bloomguard
