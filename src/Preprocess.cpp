#include "bloomguard/Preprocess.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>

namespace bloomguard {

namespace {
// Candidate locations for the bundled sample, relative to wherever the binary
// happens to be launched from (repo root, build/, build/tests/, ...).
const char* kSampleCandidates[] = {
    "data/sample_wordlist.txt",
    "../data/sample_wordlist.txt",
    "../../data/sample_wordlist.txt",
    "../../../data/sample_wordlist.txt",
};

bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}
} // namespace

std::vector<std::string> readPasswords(const std::string& filename) {
    std::vector<std::string> passwords;
    std::ifstream file(filename);
    if (!file) {
        std::cerr << "Failed to open file: " << filename << '\n';
        return passwords;
    }
    std::string password;
    while (std::getline(file, password)) {
        passwords.push_back(password);
    }
    std::cout << "Read " << passwords.size() << " passwords from " << filename
              << '\n';
    return passwords;
}

void writePasswords(const std::vector<std::string>& passwords,
                    const std::string& filename) {
    std::ofstream file(filename);
    if (!file) {
        std::cerr << "Failed to open file for writing: " << filename << '\n';
        return;
    }
    for (const auto& password : passwords) {
        file << password << '\n';
    }
    std::cout << "Wrote " << passwords.size() << " passwords to " << filename
              << '\n';
}

std::string resolveWordlist(const std::string& preferred) {
    if (!preferred.empty() && fileExists(preferred)) {
        return preferred;
    }
    if (fileExists("rockyou.txt")) {
        return "rockyou.txt";
    }
    for (const char* candidate : kSampleCandidates) {
        if (fileExists(candidate)) {
            return candidate;
        }
    }
    return "";
}

int init(const std::string& wordlistPath) {
    std::ifstream inputFile(wordlistPath);
    if (!inputFile) {
        std::cerr << "Unable to open wordlist: " << wordlistPath << '\n';
        return 1;
    }
    std::cout << "Using wordlist: " << wordlistPath << '\n';

    // First pass: collect up to 200 eight-char and 100 ten-char passwords.
    std::vector<std::string> eight;
    std::vector<std::string> ten;
    std::string line;
    while (std::getline(inputFile, line) &&
           (eight.size() < 200 || ten.size() < 100)) {
        if (line.length() == 8 && eight.size() < 200) {
            eight.push_back(line);
            if (eight.size() % 50 == 0) {
                std::cout << "Collected " << eight.size()
                          << " eight-character passwords.\n";
            }
        } else if (line.length() == 10 && ten.size() < 100) {
            ten.push_back(line);
            if (ten.size() % 50 == 0) {
                std::cout << "Collected " << ten.size()
                          << " ten-character passwords.\n";
            }
        }
    }

    if (eight.size() < 200) {
        std::cerr << "Error: only found " << eight.size()
                  << " eight-character passwords (need 200).\n";
        return 1;
    }
    if (ten.size() < 100) {
        std::cerr << "Error: only found " << ten.size()
                  << " ten-character passwords (need 100).\n";
        return 1;
    }

    // Split the 200 eight-char passwords into two disjoint datasets of 100.
    std::vector<std::string> dataset1(eight.begin(), eight.begin() + 100);
    std::vector<std::string> dataset3(eight.begin() + 100, eight.begin() + 200);
    std::vector<std::string> dataset2(ten.begin(), ten.begin() + 100);

    std::sort(dataset1.begin(), dataset1.end());
    std::sort(dataset2.begin(), dataset2.end());
    std::sort(dataset3.begin(), dataset3.end());

    writePasswords(dataset1, "dataset1.txt");
    writePasswords(dataset2, "dataset2.txt");
    writePasswords(dataset3, "dataset3.txt");

    std::cout << "\nDatasets have been processed and stored successfully.\n";
    return 0;
}

} // namespace bloomguard
