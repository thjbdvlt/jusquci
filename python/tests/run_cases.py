#!/usr/bin/env python3
"""Declarative test runner: reads cases.json and verifies the Python bindings."""

import json
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from jusqucy import tokenize  # noqa: E402


def main():
    cases_path = os.path.join(os.path.dirname(__file__), "..", "..", "tests", "cases.json")
    with open(cases_path) as f:
        cases = json.load(f)

    failures = 0
    total = 0

    for case in cases:
        total += 1
        inp = case["input"]
        expected_tokens = case["tokens"]
        expected_types = case.get("types", [])

        words, types, *_ = tokenize(inp)

        if words != expected_tokens:
            failures += 1
            print(f"FAIL: input={inp!r}: expected {expected_tokens}, got {words}")
            continue

        if expected_types and types != expected_types:
            failures += 1
            print(f"FAIL: input={inp!r}: expected types {expected_types}, got {types}")

    print(f"{total - failures}/{total} cases passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
