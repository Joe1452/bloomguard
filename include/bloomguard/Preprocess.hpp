#pragma once

#include <string>
#include <vector>

namespace bloomguard {

/// Read one password per line from @p filename. Returns an empty vector (and
/// logs to stderr) if the file cannot be opened.
std::vector<std::string> readPasswords(const std::string& filename);

/// Write one password per line to @p filename.
void writePasswords(const std::vector<std::string>& passwords,
                    const std::string& filename);

/// Locate a usable wordlist. Tries, in order: an explicit @p preferred path
/// (when non-empty), "rockyou.txt" in the working directory, and the bundled
/// sample under data/. Returns the first path that exists, or an empty string.
std::string resolveWordlist(const std::string& preferred = "");

/// Build the three working datasets from @p wordlistPath:
///   dataset1.txt - first 100 eight-character passwords  (sorted)
///   dataset2.txt - first 100 ten-character passwords    (sorted)
///   dataset3.txt - next  100 eight-character passwords   (sorted)
/// Returns 0 on success, non-zero on failure.
int init(const std::string& wordlistPath);

} // namespace bloomguard
