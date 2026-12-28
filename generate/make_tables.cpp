// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Writes gen_int_tables.h: Generate's statistics (gen_stats.h) as whole numbers, for the OP-1 Field, whose pack code
// has no floating point. Runs on the computer, never on the unit. Never edit its output: change gen_stats.h in
// Generate, copy it again, and run this again.
#include "melodee/generate/generate_groove.h"
#include <cstdio>
#include <cmath>
using namespace melodee::generate;
template <class F> void row(int n, F f) { std::printf("{"); for (int i = 0; i < n; i++) std::printf("%s%lld", i ? "," : "", (long long)f(i)); std::printf("}"); }
int main() {
    std::printf("// Written by make_tables.cpp from Generate's gen_stats.h: do not edit.\n"
                "// Statistics measured from the Groove MIDI Dataset (Google LLC, CC BY 4.0) and from a notebook of written\n"
                "// drum patterns. SPDX-License-Identifier: AGPL-3.0-only. Copyright (C) 2026 Sample Found\n#pragma once\n#include <stdint.h>\n"
                "namespace genfield {\nstruct set_t { int style, n, order_n; int8_t order[16]; };\n");
    std::printf("static const set_t SETS[%d] = {", GEN_SETS_N);
    for (int i = 0; i < GEN_SETS_N; i++) { auto& s = GEN_SETS[i]; std::printf("%s{%d,%d,%d,", i ? "," : "", s.style, s.n, s.order_n); row(16, [&](int k) { return s.order[k]; }); std::printf("}"); }
    std::printf("};\n// chance of a hit, 1.0 = 2^32\nstatic const uint32_t BASE[%d][16][32] = {\n", GEN_SETS_N);
    for (int i = 0; i < GEN_SETS_N; i++) { std::printf("{"); for (int p = 0; p < 16; p++) { row(32, [&](int s) { double v = GEN_SETS[i].base[p][s] * 4294967296.0; return v >= 4294967295.0 ? 4294967295LL : std::llround(v); }); std::printf(p < 15 ? ",\n" : ""); } std::printf("},\n"); }
    // lift: m * 2^-e, m with its top bit set
    std::printf("};\nstatic const uint32_t LIFT_M[%d][16][16] = {\n", GEN_SETS_N);
    auto split = [](double v, int& e) { e = 0; if (v <= 0) return 0LL; double m = v; e = 0; while (m < 2147483648.0) { m *= 2; e++; } long long r = std::llround(m); if (r > 4294967295LL) r = 4294967295LL; return r; };
    for (int i = 0; i < GEN_SETS_N; i++) { std::printf("{"); for (int p = 0; p < 16; p++) { row(16, [&](int b) { int e; return split(GEN_SETS[i].lift[p][b], e); }); std::printf(p < 15 ? ",\n" : ""); } std::printf("},\n"); }
    std::printf("};\nstatic const int8_t LIFT_E[%d][16][16] = {\n", GEN_SETS_N);
    for (int i = 0; i < GEN_SETS_N; i++) { std::printf("{"); for (int p = 0; p < 16; p++) { row(16, [&](int b) { int e; split(GEN_SETS[i].lift[p][b], e); return (long long)e; }); std::printf(p < 15 ? "," : ""); } std::printf("},\n"); }
    // a hit's velocity times 100, 1 = 2^20, rounded down (a draw's step is exactly one unit here)
    std::printf("};\nstatic const int32_t VEL20[%d][16][32] = {\n", GEN_SETS_N);
    for (int i = 0; i < GEN_SETS_N; i++) { std::printf("{"); for (int p = 0; p < 16; p++) { row(32, [&](int s) { double v = GEN_SETS[i].vel[p][s]; return v > 0 ? (long long)std::floor(v * 100 * 1048576.0) : 70LL << 20; }); std::printf(p < 15 ? ",\n" : ""); } std::printf("},\n"); }
    std::printf("};\nstatic const uint8_t VEL100[%d][16][32] = {\n", GEN_SETS_N);
    for (int i = 0; i < GEN_SETS_N; i++) { std::printf("{"); for (int p = 0; p < 16; p++) { row(32, [&](int s) { double v = GEN_SETS[i].vel[p][s] > 0 ? GEN_SETS[i].vel[p][s] : 0.7; return (long long)std::lround(v * 100); }); std::printf(p < 15 ? ",\n" : ""); } std::printf("},\n"); }
    // Feel's shift of each hit, in 98304ths of a quarter note, for Rigid, Loose, Sloppy and Drunk (Mechanical has none)
    std::printf("};\nstatic const int16_t SHIFT[4][%d][16][32] = {\n", GEN_SETS_N);
    long long most = 0;
    for (int f = 1; f < NFEEL; f++) { std::printf("{"); for (int i = 0; i < GEN_SETS_N; i++) { std::printf("{"); for (int p = 0; p < 16; p++) { row(32, [&](int s) { auto& S = GEN_SETS[i]; double a = FEEL_AMT[f] / 100.0; long long v = std::llround((gen_noise(p, s) * S.offstd[p] * a + (S.offmean[p] - S.offmean[KICK_PAD]) * a) * 98304.0 / 960.0); if (llabs(v) > most) most = llabs(v); return v; }); std::printf(p < 15 ? ",\n" : ""); } std::printf("},\n"); } std::printf("},\n"); }
    std::printf("};\nstatic const uint8_t MIDI_VEL[101] = "); row(101, [](int v) { return (long long)detail::vel_to_midi(v); });
    std::printf(";\nstatic const uint8_t FLAM_VEL[128] = "); row(128, [](int v) { long x = std::lround(v * 0.45); return (long long)(x < 1 ? 1 : x); });
    std::printf(";\n}\n");
    if (most > 32767) { std::fprintf(stderr, "a shift does not fit\n"); return 1; }
    std::fprintf(stderr, "largest shift %lld of 98304 a quarter\n", most);
}
