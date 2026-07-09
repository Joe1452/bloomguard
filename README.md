<!--
  Replace USERNAME below with your GitHub username after you create the repo,
  so the CI badge points at your Actions runs.
-->

# BloomGuard

**Privacy-preserving password similarity detection using Bloom filters and the Jaccard index.**

BloomGuard decides whether two passwords are *near-duplicates* — e.g. `password`
vs `passw0rd` — **without ever storing the passwords themselves**. Each password
is reduced to a compact, irreversible bit-fingerprint, and two fingerprints are
compared with the Jaccard index. It is the core building block behind features
like *“your new password is too similar to your old one”* and behind auditing a
credential dump for near-duplicate reuse.

[![CI](https://github.com/USERNAME/bloomguard/actions/workflows/ci.yml/badge.svg)](https://github.com/USERNAME/bloomguard/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Build: CMake](https://img.shields.io/badge/build-CMake-064F8C.svg)

---

## Why this is interesting

Storing passwords — even hashed — to answer *“is this new password similar to a
previous one?”* is risky. BloomGuard sidesteps that: it keeps only a lossy,
one-way **bit fingerprint** of each password. You can measure similarity between
fingerprints, but you cannot recover the original password from one. That makes
similarity checks possible while keeping the sensitive data out of reach.

## How it works

The pipeline turns a password into a fixed-size Bloom filter, then compares
filters set-theoretically.

```mermaid
flowchart LR
    A[password: sunshine] --> B[space-pad the string]
    B --> C[split into character bigrams]
    C --> D[hash each bigram<br/>MD5 x7 + SHA-256 x8]
    D --> E[set bits in a<br/>1000-bit filter]
    E --> F[fingerprint: 0110100...1]
    F --> G[Jaccard index vs<br/>another fingerprint]
    G --> H{score >= 0.70?}
    H -->|yes| I[similar]
    H -->|no| J[not similar]
```

1. **Bigrams.** The password is space-padded and split into overlapping
   two-character sequences, capturing local character order.
2. **Dual-hash Bloom filter.** Each bigram is hashed several times — half of the
   hashes are seeded from **MD5**, half from **SHA-256** — and the corresponding
   bits are set in a 1000-bit array. The password itself is never kept.
3. **Jaccard index.** Two filters are compared as bit sets:
   `|A ∩ B| / |A ∪ B|`. A score of `1.0` means identical; `0.0` means no shared
   bits. Scores at or above **0.70** are reported as *similar*.

See [`docs/DESIGN.md`](docs/DESIGN.md) for the pseudocode, complexity analysis,
threshold justification, and known limitations.

## Example

Similar passwords land above the threshold; unrelated ones fall well below it:

```
password     vs passw0rd      J = 0.738  -> SIMILAR
sunshine     vs sunsh1ne      J = 0.730  -> SIMILAR
football     vs football1     J = 0.798  -> SIMILAR
iloveyou     vs iloveyou2     J = 0.770  -> SIMILAR
sunshine     vs football      J = 0.270  -> not similar
password     vs qwertyui      J = 0.243  -> not similar
```

## Build

BloomGuard builds on Linux, macOS, and Windows with CMake and OpenSSL.

```bash
# Prerequisites: a C++17 compiler, CMake >= 3.16, OpenSSL
#   Debian/Ubuntu : sudo apt install build-essential cmake libssl-dev
#   macOS         : brew install cmake openssl@3
#   Windows       : vcpkg install openssl:x64-windows   (or use the VS CMake support)

git clone https://github.com/USERNAME/bloomguard.git
cd bloomguard
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Run

```bash
# Uses the bundled synthetic sample wordlist automatically:
./build/bloomguard

# Or point it at your own wordlist (e.g. the real rockyou.txt):
./build/bloomguard path/to/rockyou.txt
```

You get an interactive menu:

```
==== BloomGuard ====
1. Fingerprint a password (show its Bloom filter)
2. Compare two random passwords from the datasets
3. Modify a dataset password and compare it to the original
4. Exit
```

On start-up BloomGuard reads the wordlist and builds three working datasets
(`dataset1/2/3.txt`) plus their fingerprint files (`Beta1/2/3.txt`):

| Dataset | Contents                                   |
| ------- | ------------------------------------------ |
| 1       | First 100 eight-character passwords        |
| 2       | First 100 ten-character passwords          |
| 3       | Next 100 eight-character passwords         |

### About the wordlist

The tool is designed to run against a large real-world corpus such as the
well-known `rockyou.txt` leak (~14 million entries). That file is large and
contains real leaked credentials, so it is **not** committed here. A fully
**synthetic** sample (`data/sample_wordlist.txt`) is bundled so the project
builds, tests, and runs out of the box. To use the real corpus, download
`rockyou.txt` and pass its path as the first argument.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

The suite covers fingerprint length and determinism, and checks that the
Jaccard index ranks a leet-speak variant above an unrelated password.

## Project layout

```
bloomguard/
├── include/bloomguard/     Public headers (BloomFilter, Jaccard, Preprocess, Config)
├── src/                    Implementation + interactive CLI (main.cpp)
├── tests/                  Dependency-free unit tests
├── data/                   Synthetic sample wordlist + its generator
├── docs/                   Design notes, complexity analysis, limitations
├── .github/workflows/      CI: build + test on Linux, macOS, Windows
└── CMakeLists.txt
```

## Limitations & next steps

This started as a coursework prototype; the design notes are candid about where
it could go further:

- **The bit-index hash is weak.** Each hash uses a single digest byte
  (`(digest[j] + j*997) % size`), which under-uses the filter and concentrates
  bits in low indices. Deriving indices from the full digest (or using two
  independent hashes via Kirsch–Mitzenmacher double hashing) would spread bits
  evenly and sharpen the similarity signal.
- **MD5 is used only as a non-security mixing function**, not for integrity —
  see the design notes.
- **Fixed parameters.** Filter size, hash count, and threshold are constants;
  exposing them as CLI flags and tuning them against labelled data would make
  the false-positive/false-negative trade-off measurable rather than assumed.

## Acknowledgements

BloomGuard began as a **System Security** university assignment on analysing
password similarity with Jaccard coefficients and Bloom filters, and has since
been reworked into a cross-platform, tested, CI-backed project.

## License

Released under the [MIT License](LICENSE).
