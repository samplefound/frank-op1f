#!/bin/bash
# Builds build/frank.pack. Give it a clone of open-field that has open-xy/ and its compiler set up inside it.
# It writes a file here and nothing else: no unit is looked for or touched.
set -eo pipefail
cd "$(dirname "$0")/.."; HERE="$PWD"; OF="${1:?give the folder of an open-field clone}"
mkdir -p build; rm -f build/frank.pack
# The clone builds whatever this link names, so it is pointed here every time: another copy of this repo may have used it.
[ -L "$OF/frank_op1f" ] || [ ! -e "$OF/frank_op1f" ] || { echo "$OF/frank_op1f is not a link: move it away first" >&2; exit 1; }
ln -sfn "$HERE" "$OF/frank_op1f"
cd "$OF"; mkdir -p out
python3 -I tools/pack_build.py card --recipe frank_op1f/pack/recipe.json --out frank_op1f/pack/frank_card.s
python3 -I tools/pack_build.py build3 --recipe frank_op1f/pack/recipe.json --profile profiles/op1f-1.7.3.json --out "$HERE/build/frank.pack" | tail -1
python3 -I tools/pack_build.py check --pack "$HERE/build/frank.pack" | tail -8
