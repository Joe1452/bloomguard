#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace bloomguard {

/// A fixed-size Bloom filter that ingests the character *bigrams* of a string.
///
/// The password is never stored. Instead, each overlapping 2-character
/// sequence is hashed several times and the corresponding bits are set. Half
/// of the hash functions are derived from MD5 and half from SHA-256, matching
/// the original System Security coursework design.
///
/// The resulting bit set is a compact, irreversible fingerprint that can be
/// compared against another fingerprint (see Jaccard.hpp) to estimate how
/// similar two passwords are.
class BloomFilter {
public:
    /// @param size       number of bits in the filter
    /// @param hashCount  number of hash functions applied per bigram
    BloomFilter(std::size_t size, std::size_t hashCount);

    /// Insert every bigram of @p input. The string is space-padded on both
    /// ends first, so leading/trailing characters also contribute a bigram.
    void add(const std::string& input);

    /// Serialise the bit set as a string of '0'/'1' characters.
    std::string getFilterState() const;

    /// Number of bits in the filter.
    std::size_t size() const { return bits_.size(); }

private:
    std::vector<bool> bits_;
    std::size_t hashCount_;
};

} // namespace bloomguard
