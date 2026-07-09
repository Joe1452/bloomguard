#!/usr/bin/env python3
"""Generate a synthetic sample wordlist for BloomGuard.

The real project is meant to be run against a large leaked-password corpus
such as ``rockyou.txt``. That file is 140 MB and contains real leaked
credentials, so it is intentionally *not* committed to this repository.

This script instead produces a fully synthetic list of weak-looking
passwords so the tool can be built, tested, and demoed out of the box.
It deliberately seeds several clusters of *similar* passwords (e.g.
``sunshine`` / ``sunsh1ne``) so the Jaccard similarity output is
interesting rather than uniformly zero.

Nothing here is a real credential; every entry is generated from common
weak-password patterns.
"""
from __future__ import annotations

import random

random.seed(262)  # deterministic output

# Common weak base words (public "worst passwords" style, not tied to anyone).
BASES = [
    "password", "sunshine", "princess", "football", "baseball", "iloveyou",
    "superman", "michael", "jennifer", "computer", "dragon", "monkey",
    "shadow", "master", "letmein", "welcome", "flower", "hunter", "purple",
    "orange", "summer", "winter", "hockey", "soccer", "guitar", "coffee",
    "rainbow", "butterfly", "chocolate", "diamond", "freedom", "liberty",
    "cheese", "banana", "pepper", "cookie", "ginger", "jasmine", "olivia",
    "charlie", "andrew", "joshua", "daniel", "matthew", "thomas", "george",
]

LEET = str.maketrans({"a": "4", "e": "3", "i": "1", "o": "0", "s": "5"})
SUFFIXES = ["1", "12", "123", "!", "01", "99", "00", "07", "88", "22", "77"]


def pad_to(word: str, length: int) -> str:
    """Return `word` adjusted to exactly `length` chars via suffixes/trim."""
    if len(word) == length:
        return word
    if len(word) > length:
        return word[:length]
    # Need to grow: append digits/symbols until we hit the length.
    filler = "1234567890"
    i = 0
    while len(word) < length:
        word += filler[i % len(filler)]
        i += 1
    return word


def variants(base: str) -> list[str]:
    """A base word plus a few 'similar' mutations (leet, suffixes)."""
    out = {base}
    out.add(base.translate(LEET))
    out.add(base.capitalize())
    for s in random.sample(SUFFIXES, k=3):
        out.add(base + s)
        out.add(base.translate(LEET) + s)
    return list(out)


def build(length: int, target: int) -> list[str]:
    """Collect `target` unique passwords of exactly `length` characters."""
    bucket: list[str] = []
    seen: set[str] = set()
    pool = list(BASES)
    random.shuffle(pool)
    i = 0
    while len(bucket) < target:
        base = pool[i % len(pool)]
        i += 1
        for cand in variants(base):
            fixed = pad_to(cand, length)
            if fixed not in seen and len(fixed) == length:
                seen.add(fixed)
                bucket.append(fixed)
                if len(bucket) >= target:
                    break
    return bucket


def main() -> None:
    eight = build(8, 260)   # init() needs >= 200 eight-char passwords
    ten = build(10, 160)    # init() needs >= 100 ten-char passwords
    other = [pad_to(random.choice(BASES), n) for n in (6, 7, 9, 11, 12)] * 8

    # Interleave so the file resembles a real, unsorted dump.
    combined = eight + ten + other
    random.shuffle(combined)

    with open("sample_wordlist.txt", "w", encoding="utf-8") as fh:
        fh.write("\n".join(combined) + "\n")

    print(f"Wrote {len(combined)} passwords "
          f"({len(eight)} of length 8, {len(ten)} of length 10) "
          f"to sample_wordlist.txt")


if __name__ == "__main__":
    main()
