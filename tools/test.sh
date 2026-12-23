#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for src in tests/test_*.cpp; do
  echo "Testing $src"
  "${CXX:-g++}" -std=c++20 -Wall -Wextra -Werror -iquote firmware "$src" -o "$tmp/test"
  "$tmp/test"
done
python3 tools/generate.py
git diff --exit-code HEAD -- firmware/expanded.yaml firmware/keys.h
