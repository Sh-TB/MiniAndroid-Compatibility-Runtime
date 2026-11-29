#!/usr/bin/env python3
"""Reassemble w21_cumulative_src.diff from issue #575 part comments.
Law (comment 6859288397): extract each part k/17 comment's ```diff fence
content, plain-concatenate in comment order, verify sha256 + byte size.
Part 17 has NO trailing newline — preserve fence bytes exactly."""
import hashlib
import json
import re
import sys

RAW = "/home/z/my-project/t282_work/landing_waves/raw"
OUT = "/home/z/my-project/t282_work/landing_waves/w21_cumulative_src.diff"

PART_IDS = [
    6753496481, 6753497728, 6753499032, 6753500280, 6753501628,
    6753502865, 6753505553, 6753506755, 6753507922, 6753509177,
    6753510807, 6753512131, 6753515091, 6753516289, 6753517622,
    6753518934, 6859248433,
]
EXPECT_SHA = "cf2b1aa59c51ddaeb1f15afe5d10bb25d613530e51c0c2713c410a20150fc28c"
EXPECT_SIZE = 944346


def fence_exact(body):
    """Byte-exact content of the first ```diff fence (no normalization)."""
    start = body.index("```diff\n") + len("```diff\n")
    end = body.index("\n```", start)
    return body[start:end]


def main():
    cs = {c["id"]: c["body"] or "" for c in
          json.load(open(f"{RAW}/575_comments.json"))}
    parts = []
    for i, cid in enumerate(PART_IDS, 1):
        b = cs[cid]
        tag = f"part {i}/17" if i < 17 else "part 17/17"
        assert tag in b, f"comment {cid} is not labeled {tag}"
        parts.append(fence_exact(b))
        print(f"part {i:02d}: comment {cid} {len(parts[-1])} bytes")
    blob = "".join(parts)
    sha = hashlib.sha256(blob.encode("utf-8", "surrogateescape")).hexdigest()
    size = len(blob.encode("utf-8", "surrogateescape"))
    print(f"assembled: {size} bytes sha256={sha}")
    with open(OUT, "w", newline="") as f:
        f.write(blob)
    print(f"written -> {OUT}")
    if sha != EXPECT_SHA or size != EXPECT_SIZE:
        print("SHA/SIZE MISMATCH (semantic validation follows separately)")
        sys.exit(2)


if __name__ == "__main__":
    main()
