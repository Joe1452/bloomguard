#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "bloomguard/BloomFilter.hpp"
#include "bloomguard/Config.hpp"
#include "bloomguard/Jaccard.hpp"
#include "bloomguard/Preprocess.hpp"

using bloomguard::BloomFilter;
using bloomguard::calculateJaccard;
using bloomguard::isSimilar;
using bloomguard::kFilterSize;
using bloomguard::kNumHashes;

namespace {

using PasswordFilter = std::pair<std::string, std::string>;

const std::string kDatasetFiles[] = {"dataset1.txt", "dataset2.txt",
                                     "dataset3.txt"};
const std::string kBetaFiles[] = {"Beta1.txt", "Beta2.txt", "Beta3.txt"};

/// Compute the Bloom-filter fingerprint of a single password.
std::string fingerprint(const std::string& password) {
    BloomFilter filter(kFilterSize, kNumHashes);
    filter.add(password);
    return filter.getFilterState();
}

/// For each dataset file, write "<password> <bloom-filter>" lines to the
/// matching Beta file.
void generateBetaFiles() {
    for (int i = 0; i < 3; ++i) {
        std::ifstream in(kDatasetFiles[i]);
        std::ofstream out(kBetaFiles[i]);
        std::string password;
        while (std::getline(in, password)) {
            out << password << ' ' << fingerprint(password) << '\n';
        }
    }
}

/// Load "<password> <bloom-filter>" pairs from a Beta file.
std::vector<PasswordFilter> loadBeta(const std::string& filename) {
    std::vector<PasswordFilter> rows;
    std::ifstream file(filename);
    std::string line, password, filter;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        if (iss >> password >> filter) {
            rows.emplace_back(password, filter);
        }
    }
    return rows;
}

// ---- Menu actions --------------------------------------------------------

void actionComputeFingerprint() {
    std::cout << "Enter a password to fingerprint: ";
    std::string password;
    std::getline(std::cin, password);
    std::cout << "\nBloom filter for \"" << password << "\":\n"
              << fingerprint(password) << '\n';
}

void actionCompareTwoRandom() {
    const int a = std::rand() % 3;
    const int b = std::rand() % 3;
    auto rowsA = loadBeta(kBetaFiles[a]);
    auto rowsB = loadBeta(kBetaFiles[b]);

    if (rowsA.empty() || rowsB.empty()) {
        std::cout << "One or both Beta files have no data to compare.\n";
        return;
    }

    const auto& x = rowsA[std::rand() % rowsA.size()];
    const auto& y = rowsB[std::rand() % rowsB.size()];
    const double similarity = calculateJaccard(x.second, y.second);

    std::cout << "\nComparing two random passwords:\n";
    std::cout << "  From " << kBetaFiles[a] << ": " << x.first << '\n';
    std::cout << "  From " << kBetaFiles[b] << ": " << y.first << '\n';
    std::cout << "\nJaccard similarity: " << similarity << '\n';
    std::cout << "These passwords are "
              << (isSimilar(x.second, y.second) ? "similar" : "not similar")
              << ".\n";
}

void actionModifyAndCompare() {
    const int f = std::rand() % 3;
    auto rows = loadBeta(kBetaFiles[f]);
    if (rows.empty()) {
        std::cout << "The selected Beta file has no data.\n";
        return;
    }

    const auto& original = rows[std::rand() % rows.size()];
    std::cout << "\nOriginal password from " << kBetaFiles[f] << ": "
              << original.first << '\n';
    std::cout << "Enter a modified version of this password: ";
    std::string modified;
    std::getline(std::cin, modified);

    const std::string modifiedFilter = fingerprint(modified);
    const double similarity = calculateJaccard(original.second, modifiedFilter);

    std::cout << "\nOriginal Bloom filter: " << original.second << '\n';
    std::cout << "Modified Bloom filter: " << modifiedFilter << '\n';
    std::cout << "Jaccard similarity: " << similarity << '\n';
    std::cout << "These passwords are "
              << (isSimilar(original.second, modifiedFilter) ? "similar"
                                                             : "not similar")
              << ".\n";
}

} // namespace

int main(int argc, char** argv) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    // Optional first argument: path to a wordlist (defaults to rockyou.txt or
    // the bundled sample if that is absent).
    const std::string preferred = (argc > 1) ? argv[1] : "";
    const std::string wordlist = bloomguard::resolveWordlist(preferred);
    if (wordlist.empty()) {
        std::cerr << "No wordlist found. Pass a path as the first argument, or "
                     "place rockyou.txt / data/sample_wordlist.txt nearby.\n";
        return 1;
    }

    if (bloomguard::init(wordlist) != 0) {
        std::cerr << "Preprocessing failed. Exiting.\n";
        return 1;
    }
    generateBetaFiles();

    std::cout << "\nDatasets 1-3 and their Beta (Bloom-filter) files are ready.\n\n";

    int choice = 0;
    do {
        std::cout << "==== BloomGuard ====\n";
        std::cout << "1. Fingerprint a password (show its Bloom filter)\n";
        std::cout << "2. Compare two random passwords from the datasets\n";
        std::cout << "3. Modify a dataset password and compare it to the original\n";
        std::cout << "4. Exit\n";
        std::cout << "Enter your choice (1-4): ";

        if (!(std::cin >> choice)) {
            break; // EOF or bad input stream.
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 1: actionComputeFingerprint(); break;
            case 2: actionCompareTwoRandom(); break;
            case 3: actionModifyAndCompare(); break;
            case 4: std::cout << "Goodbye.\n"; break;
            default: std::cout << "Invalid option, please try again.\n";
        }
        std::cout << '\n';
    } while (choice != 4);

    return 0;
}
