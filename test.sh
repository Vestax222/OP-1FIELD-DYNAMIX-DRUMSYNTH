#!/usr/bin/env bash
set -euo pipefail
sdk="$(cd "${1:?pass Open-Field SDK path}" && pwd)"
cd "$(dirname "$0")"
stage=$(mktemp -d "${TMPDIR:-/tmp}/dynamix-test.XXXXXX")
bin=$(mktemp -d "$PWD/.dxtest.XXXXXX")
trap 'rm -rf "$stage" "$bin"' EXIT
gzip -dc b320.inc.gz >"$stage/b320.inc"
for suite in controls host;do
 g++ -fpermissive -std=c++17 -O2 -fwrapv -ffunction-sections -fdata-sections -Wl,--gc-sections -I"$stage" -I"$sdk/module" "$suite.cpp" -o "$bin/$suite"
 for run in 1 2 3;do "$bin/$suite";done
done
