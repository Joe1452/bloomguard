// Minimal, dependency-free test harness for BloomGuard.
// Exits with a non-zero status if any check fails (so CI catches regressions).

#include <cmath>
#include <iostream>
#include <string>

#include "bloomguard/BloomFilter.hpp"
#include "bloomguard/Config.hpp"
#include "bloomguard/Jaccard.hpp"

namespace {

int failures = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "  [PASS] " << name << '\n';
    } else {
        std::cout << "  [FAIL] " << name << '\n';
        ++failures;
    }
}

void checkNear(double got, double want, const std::string& name) {
    check(std::fabs(got - want) < 1e-9, name);
}

std::string fingerprintOf(const std::string& password) {
    bloomguard::BloomFilter filter(bloomguard::kFilterSize,
                                   bloomguard::kNumHashes);
    filter.add(password);
    return filter.getFilterState();
}

} // namespace

int main() {
    using namespace bloomguard;

    std::cout << "Running BloomGuard tests\n";

    // The serialised filter is exactly kFilterSize characters long.
    check(fingerprintOf("password").size() == kFilterSize,
          "filter state has kFilterSize bits");

    // A password is perfectly similar to itself.
    const std::string pw = fingerprintOf("sunshine");
    checkNear(calculateJaccard(pw, pw), 1.0, "identical filters -> Jaccard 1.0");
    check(isSimilar(pw, pw), "identical filters are similar");

    // Similar passwords should score higher than clearly different ones.
    const std::string a = fingerprintOf("sunshine");
    const std::string b = fingerprintOf("sunsh1ne"); // one-char leet variant
    const std::string c = fingerprintOf("xq7#Zk!9"); // unrelated
    check(calculateJaccard(a, b) > calculateJaccard(a, c),
          "leet variant scores higher than unrelated password");

    // Two empty (all-zero) filters have an undefined ratio -> defined as 0.
    const std::string zeros(kFilterSize, '0');
    checkNear(calculateJaccard(zeros, zeros), 0.0,
              "two empty filters -> Jaccard 0.0");

    // Determinism: the same input always yields the same fingerprint.
    check(fingerprintOf("football") == fingerprintOf("football"),
          "fingerprint is deterministic");

    if (failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cout << failures << " test(s) failed.\n";
    return 1;
}
