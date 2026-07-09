# Design Notes

This document explains how BloomGuard represents passwords, how it measures
similarity, the cost of each step, and where the current design falls short.

## Goal

Answer *“how similar are two passwords?”* while keeping only an irreversible
fingerprint of each password rather than the password itself. This supports
use cases such as blocking a new password that is a near-duplicate of a previous
one, or auditing a leaked corpus for reuse patterns — without holding onto the
sensitive plaintext.

## Representation: bigrams + Bloom filter

A **Bloom filter** is a space-efficient probabilistic set. BloomGuard uses one
1000-bit filter per password.

Each password is first space-padded (`"abc"` → `" abc "`) and decomposed into
overlapping **bigrams** (2-grams): `" a"`, `"ab"`, `"bc"`, `"c "`. Bigrams
capture *local character order*, so `abcd` and `abdc` produce different — but
overlapping — fingerprints. Padding ensures the first and last real characters
each contribute a boundary bigram.

Every bigram is hashed several times and the resulting bit positions are set:

- **Half** of the hashes are seeded from the bigram’s **MD5** digest.
- **Half** are seeded from its **SHA-256** digest.

Using two different digest families reduces correlation between hash functions.
Here MD5 is used purely as a fast mixing function to derive bit indices — **not**
for any integrity or security property.

### Why not store the password?

The filter is lossy and one-way: many inputs map to the same bits, and the bit
array cannot be inverted to recover the password. Two fingerprints can still be
compared, which is exactly what similarity checking needs.

## Similarity: the Jaccard index

Given two filters `A` and `B`, treat each as the set of bit positions equal to 1:

```
J(A, B) = |A ∩ B| / |A ∪ B|
```

`J = 1.0` means the filters are identical; `J = 0.0` means they share no set
bits. Passwords with many shared bigrams share many bits and therefore score
high.

## Pseudocode

```
function fingerprint(password, size = 1000, hashCount = 15):
    bits = array of `size` zeros
    padded = " " + password + " "
    for i in 0 .. len(padded) - 2:
        bigram = padded[i : i + 2]
        md5  = MD5(bigram)
        sha  = SHA256(bigram)
        for j in 0 .. hashCount/2 - 1:
            bits[(md5[j] + j * 997) mod size] = 1        # MD5-seeded half
        for j in hashCount/2 .. hashCount - 1:
            bits[(sha[j] + j * 997) mod size] = 1        # SHA-256-seeded half
    return bits

function jaccard(A, B):
    intersection = count of positions where A[i] == 1 and B[i] == 1
    union        = count of positions where A[i] == 1 or  B[i] == 1
    return intersection / union    if union > 0 else 0

function isSimilar(A, B, threshold = 0.70):
    return jaccard(A, B) >= threshold
```

## Complexity

Let `n` = password length, `k` = number of hash functions, `b` = filter size.

| Operation      | Time     | Notes                                             |
| -------------- | -------- | ------------------------------------------------- |
| `fingerprint`  | `O(n·k)` | `n−1` bigrams, each hashed a constant `k` times.  |
| `jaccard`      | `O(b)`   | One linear pass over the two `b`-bit filters.     |
| Space per filter | `O(b)` | Fixed 1000 bits regardless of password length.    |

## Threshold selection (0.70)

The `isSimilar` cut-off is `0.70`. It was chosen empirically to balance two
error types:

- **False positives** — flagging unrelated passwords as similar. A lower
  threshold increases these.
- **False negatives** — missing genuinely similar passwords. A higher threshold
  increases these.

In testing, near-duplicate pairs (a leet substitution or a trailing digit, such
as `sunshine`/`sunsh1ne` or `football`/`football1`) score roughly `0.73–0.80`,
while unrelated pairs score around `0.20–0.30`. `0.70` sits cleanly in the gap.
The threshold is a single constant in `include/bloomguard/Config.hpp`, so it is
easy to retune.

## Datasets

To exercise the tool at scale, the preprocessing step slices a large wordlist
into three fixed datasets:

- **Dataset 1** — first 100 eight-character passwords, sorted.
- **Dataset 2** — first 100 ten-character passwords, sorted.
- **Dataset 3** — the next 100 eight-character passwords, sorted.

Datasets 1 and 3 (both eight characters) let you compare behaviour on
same-length inputs; dataset 2 shows how longer passwords, which yield more
distinct bigrams, produce sparser overlaps and fewer false positives.

## Known limitations

- **Under-utilised filter.** Each bit index comes from a *single* digest byte:
  `(digest[j] + j·997) mod size`. Because one byte spans only 0–255 and `j` is
  small, set bits concentrate in low indices and most of the 1000-bit array
  stays empty. Deriving indices from the full 16-/32-byte digest — or generating
  `k` indices from two base hashes via **Kirsch–Mitzenmacher double hashing**
  (`h_i = h1 + i·h2`) — would spread bits across the whole filter and sharpen
  the similarity signal.
- **No labelled evaluation.** The `0.70` threshold rests on spot checks rather
  than a labelled dataset with measured precision/recall.
- **Fixed parameters.** Filter size, hash count, and threshold are compile-time
  constants. Exposing them as CLI flags would make tuning reproducible.
- **Bit-similarity ≠ edit distance.** Jaccard over bigram sets approximates
  similarity but is not a true edit distance; two passwords sharing many bigrams
  in a different order can still score highly.
