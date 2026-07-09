#include "bloomguard/BloomFilter.hpp"

// MD5 and the one-shot SHA256() convenience function are marked deprecated in
// OpenSSL 3. They are used here deliberately (the coursework specified MD5 +
// SHA-256) and the low-level digests are perfectly fine for a non-security
// fingerprint, so we suppress the deprecation notice rather than pull in the
// heavier EVP streaming API.
#define OPENSSL_SUPPRESS_DEPRECATED
#include <openssl/md5.h>
#include <openssl/sha.h>

#include <sstream>

// Silence the equivalent MSVC "deprecated function" warning (C4996).
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif

namespace bloomguard {

BloomFilter::BloomFilter(std::size_t size, std::size_t hashCount)
    : bits_(size), hashCount_(hashCount) {}

void BloomFilter::add(const std::string& input) {
    // Pad so the first and last real characters each form a bigram with a
    // boundary space, e.g. "abc" -> " abc " -> {" a", "ab", "bc", "c "}.
    const std::string padded = " " + input + " ";

    for (std::size_t i = 0; i + 1 < padded.size(); ++i) {
        const std::string bigram = padded.substr(i, 2);

        // First half of the hash functions are seeded from the MD5 digest.
        unsigned char md5Digest[MD5_DIGEST_LENGTH];
        MD5(reinterpret_cast<const unsigned char*>(bigram.c_str()),
            bigram.size(), md5Digest);
        for (std::size_t j = 0; j < hashCount_ / 2; ++j) {
            const std::size_t hash =
                (md5Digest[j % MD5_DIGEST_LENGTH] + j * 997) % bits_.size();
            bits_[hash] = true;
        }

        // Remaining hash functions are seeded from the SHA-256 digest.
        unsigned char shaDigest[SHA256_DIGEST_LENGTH];
        SHA256(reinterpret_cast<const unsigned char*>(bigram.c_str()),
               bigram.size(), shaDigest);
        for (std::size_t j = hashCount_ / 2; j < hashCount_; ++j) {
            const std::size_t hash =
                (shaDigest[j % SHA256_DIGEST_LENGTH] + j * 997) % bits_.size();
            bits_[hash] = true;
        }
    }
}

std::string BloomFilter::getFilterState() const {
    std::ostringstream ss;
    for (bool bit : bits_) {
        ss << (bit ? '1' : '0');
    }
    return ss.str();
}

} // namespace bloomguard

#if defined(_MSC_VER)
#pragma warning(pop)
#endif
