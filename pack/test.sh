#!/bin/bash
# Checks the pack on a computer. Give it a clone of open-field:   pack/test.sh ~/open-field
# With a Blackfin compiler and simulator too:                      pack/test.sh ~/open-field TOOLCHAIN SIMULATOR
set -eo pipefail
cd "$(dirname "$0")"; OF="${1:?give the folder of an open-field clone}"; TC="$2"; SIM="$3"; OUT="$(mktemp -d)"
CXX="g++ -w -Dstatic_assert(...)= -I$OF/module"
echo "== played for ten minutes, under the memory checks"
"${CXX%% *}" ${CXX#* } -std=gnu++17 -g -O1 -fsanitize=address,undefined test/host.cpp -o "$OUT/host" && ASAN_OPTIONS=detect_leaks=0 "$OUT/host" | tail -2
echo "== 6,000 pictures"
"${CXX%% *}" ${CXX#* } -std=gnu++17 -O2 test/pictures.cpp -o "$OUT/pictures" && "$OUT/pictures" | diff - test/pictures.txt && echo "the same as before"
[ -z "$TC" ] && exit 0
echo "== the Blackfin code against the computer's"
"${CXX%% *}" ${CXX#* } -std=gnu++11 -O2 test/chip.cpp -o "$OUT/pc" && "$OUT/pc" > "$OUT/pc.txt"
printf '.global start_\nstart_:\n sp.l=0xfff0; sp.h=0x00ff; sp += -12; p0.l=go; p0.h=go; call (p0);\n' > "$OUT/s.s"; "$TC/bin/bfin-elf-as" -mcpu=bf537 "$OUT/s.s" -o "$OUT/s.o"
for t in chip speed; do
    "$TC/bin/bfin-elf-g++" -mcpu=bf537 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -w -I"$OF/module" -c test/$t.cpp -o "$OUT/$t.o"
    "$TC/bin/bfin-elf-ld" -Ttext 0x10000 -e start_ "$OUT/s.o" "$OUT/$t.o" -o "$OUT/$t.elf"
    "$SIM" --memory-region 0,0x1000000 "$OUT/$t.elf" > "$OUT/$t.txt" &
done; wait
head -5 "$OUT/chip.txt" | diff - "$OUT/pc.txt" && echo "the same notes, pictures and saved text"
{ tail -1 "$OUT/chip.txt"; cat "$OUT/speed.txt"; } | while read -r l; do echo "$((16#${l##* })) ${l% *}"; done
