#!/usr/bin/env bash
set -euo pipefail

sdk="$(cd "${1:?pass the Open-Field SDK path}" && pwd)"
stage=$(mktemp -d "${TMPDIR:-/tmp}/dynamix321.XXXXXX")
trap 'rm -rf "$stage"' EXIT
destination=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$stage"/{tools,open-xy/local,output,binghi}
cp "$sdk"/tools/*.py "$stage/tools/"
# The shared DSP uses C++14-style constexpr loops.
sed -i "s/-std=gnu++11/-std=gnu++17/" "$stage/tools/module_build.py"
sed -i "s/-O2/-O3/" "$stage/tools/module_build.py"
for item in module profiles linker build.json; do
    ln -s "$sdk/$item" "$stage/$item"
done
ln -s "$sdk/open-xy/tooling" "$stage/open-xy/tooling"
ln -s "$sdk/open-xy/local/toolchain" "$stage/open-xy/local/toolchain"
cp "$destination"/{field.cpp,dsp.hpp,nord-panel-bank.hpp,models.inc,cal.inc,env.inc,runtime.cpp,recipe.json} "$stage/binghi/"
gzip -dc "$destination/b321.inc.gz" >"$stage/binghi/b321.inc"
cd "$stage"
python -I tools/pack_build.py card --recipe binghi/recipe.json --out binghi/card.s
python -I tools/pack_build.py build3 --recipe binghi/recipe.json --profile profiles/op1f-1.7.3.json --out output/dynamix.pack
python -I tools/pack_build.py check --pack output/dynamix.pack
sha256sum output/dynamix.pack
cp output/dynamix.pack "$destination/DYNAMIX-321.pack"
