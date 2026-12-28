#!/bin/bash
# Checks the port against Generate. Reads Found OS's folder and writes nothing there. Touches no device.
set -eo pipefail
cd "$(dirname "$0")"
FOS="${1:?give the folder of a found-os clone}"
W="$(mktemp -d)"
CXX="${CXX:-c++}"; F="-O2 -std=c++17 -ffp-contract=off -w"
$CXX $F -I"$FOS/src" make_tables.cpp -o "$W/make_tables" && "$W/make_tables" > "$W/tables.h"
cmp "$W/tables.h" gen_int_tables.h && echo "tables: match Generate's statistics"
$CXX $F -I"$FOS/src" -I"$FOS/tests" -I. test_int.cpp -o "$W/test_int" && "$W/test_int"
