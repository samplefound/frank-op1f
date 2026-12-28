// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The whole-number port against Generate: every grid is held to Generate's own fixture digests exactly, and every time
// to Found OS's floating-point engine run beside it. The same 65,060 cases as Found OS's test, and long random play.
#include "melodee/generate/generate_groove.h"
#include "generate_fixture.h"
#include "generate_int.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>
using namespace melodee::generate;
namespace gf = genfield;
using u64 = unsigned long long;
namespace {
constexpr u64 basis = 1469598103934665603ULL;
void fnv(u64& h, const void* p, size_t n) { auto b = static_cast<const unsigned char*>(p); for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ULL; } }
void fnv1(u64& h, int v) { unsigned char b = (unsigned char)v; fnv(h, &b, 1); }
void fnvd(u64& h, double d) { fnv(h, &d, sizeof d); }
u64 hb = basis;
void fnvt(u64& h, double t) { long long u = std::llround(t * 1e6); fnv(h, &u, sizeof u); fnvd(hb, t); }
#include "cases.h"
int failed = 0, cases = 0; long hits = 0, swaps = 0; double worst = 0;
void bad(const char* what, int a, int b = 0) { if (failed++ < 25) std::printf("%s differs (%d, %d)\n", what, a, b); }
double q(int32_t t) { return t / 98304.0; }
// Half a unit for each of the two roundings a time can carry (Feel's shift, then Half-time's doubling or Flam's lead),
// and Half-time doubles the first. A unit is about 7 microseconds at 90 BPM, a thousandth of a sequencer pulse.
constexpr double NEAR = 1.51 / 98304;
gf::Settings conv(const Settings& s) { gf::Settings o; o.groove = s.groove; o.feel = s.stop; for (int d = 0; d < NDRUM; d++) { o.take[d] = s.take[d]; o.dens[d] = s.dens[d]; o.mute[d] = s.mute[d]; } return o; }
struct H { double t; int pad, vel; };
bool same_hits(std::vector<H>& a, std::vector<H>& b) {   // in order; two hits closer than a unit may trade places
    if (a.size() != b.size()) return false;
    bool moved = false;
    for (size_t i = 0; i < a.size(); i++) if (a[i].pad != b[i].pad || a[i].vel != b[i].vel) moved = true;
    if (moved) { auto k = [](const H& x, const H& y) { return x.pad != y.pad ? x.pad < y.pad : x.vel != y.vel ? x.vel < y.vel : x.t < y.t; }; std::sort(a.begin(), a.end(), k); std::sort(b.begin(), b.end(), k); swaps++; }
    for (size_t i = 0; i < a.size(); i++) { double e = std::fabs(a[i].t - b[i].t); if (a[i].pad != b[i].pad || a[i].vel != b[i].vel || e > NEAR) return false; worst = std::max(worst, e); }
    hits += (long)a.size();
    return true;
}
bool same_lists(const lists_t& a, const gf::lists_t& b) {
    for (int v = 0; v < NVAR; v++) for (int j = 0; j < SLOTS; j++) {
        std::vector<H> x, y;
        for (int i = a.v[v].first[j]; i < a.v[v].first[j + 1]; i++) x.push_back({a.v[v].ev[i].d, a.v[v].ev[i].pad, a.v[v].ev[i].vel});
        for (int i = b.v[v].first[j]; i < b.v[v].first[j + 1]; i++) y.push_back({q(b.v[v].ev[i].t), b.v[v].ev[i].pad, b.v[v].ev[i].vel});
        if (!same_hits(x, y)) return false;
    }
    return !std::memcmp(a.silent, b.silent, 16);
}
// Both players through the same pulses and pads; positions given in units, exact in both.
struct Both {
    std::unique_ptr<Player> a = std::make_unique<Player>(); std::unique_ptr<gf::Player> b = std::make_unique<gf::Player>();
    std::vector<H> x, y;   // gathered over a stretch: a hit within a unit of a pulse may fall either side of it
    bool step(bool play, int32_t pos, double tempo, const std::vector<gf::PadEvent>& in) {
        PadEvent d[32]; int n = 0; for (auto& e : in) d[n++] = PadEvent{q(e.t), e.pad, e.down != 0};
        bool ca = a->run(play, q(pos), q(pos + gf::PULSE), tempo, d, n, [&](double t, uint8_t p, uint8_t, uint8_t v) { x.push_back({t, p, v}); });
        bool cb = b->run(play, pos, pos + gf::PULSE, (int32_t)std::lround(tempo * 100), in.data(), n, [&](int32_t t, int p, int v) { y.push_back({q(t), p, v}); });
        return ca == cb;
    }
    bool settle() { bool ok = same_hits(x, y); x.clear(); y.clear(); return ok; }
};
}
int main() {
    auto g = std::make_unique<Groove>(); auto l = std::make_unique<lists_t[]>(2); auto ev = std::make_unique<events_t>();
    auto G = std::make_unique<gf::Groove>(); auto L = std::make_unique<gf::lists_t[]>(2);
    static const int nomute[NDRUM] = {0, 0, 0, 0}; static const int32_t nomute32[NDRUM] = {0, 0, 0, 0};
    gf::init(*G);
    for (int n = 0; n < GROOVES; n++) {
        gf::load_groove(*G, n); load_groove(*g, n);
        for (int d = 0; d < NDRUM; d++) { G->mute[d] = 0; g->take[d] = 0; g->dens[d] = DENS_PLAYED; g->mute[d] = 0; }
        char name[64]; std::snprintf(name, sizeof name, "%s_%s", NAME_ADJ[gf::mod(G->adj, NAME_ADJ_N)], NAME_NOUN[gf::mod(G->noun, NAME_NOUN_N)]);
        u64 h = basis; fnv1(h, G->set); fnv(h, name, std::strlen(name) + 1); fnv(h, G->groove.vel, 512); cases++;
        if (h != gen_groove_digest[n]) bad("groove", n + 1);
        for (int d = 0; d < NDRUM; d++) {
            h = basis;
            for (int t = 0; t < TAKES; t++) for (int z = 0; z < NDENS; z++) {
                for (int e = 0; e < NDRUM; e++) { G->take[e] = 0; G->dens[e] = DENS_PLAYED; }
                G->take[d] = t; G->dens[d] = z; gf::build_play(*G);
                fnv(h, G->play.vel, 512); fnv(h, G->taken.vel, 512); cases++;
            }
            if (h != gen_play_digest[n * NDRUM + d]) bad("a drum's takes and densities", n + 1, d);
        }
        h = basis;
        for (int t = 0; t < TAKES; t++) {
            static const int tm[NDRUM] = {1, 4, 8, 13}, ta[NDRUM] = {0, 1, 2, 5};
            for (int d = 0; d < NDRUM; d++) { G->take[d] = (t * tm[d] + ta[d]) % TAKES; G->dens[d] = (t + 2 * d) % NDENS; }
            gf::build_play(*G); fnv(h, G->play.vel, 512); fnv(h, G->taken.vel, 512); cases++;
        }
        if (h != gen_mix_digest[n]) bad("every drum moved at once", n + 1);
        for (int d = 0; d < NDRUM; d++) { G->take[d] = 0; G->dens[d] = DENS_PLAYED; }
        gf::build_play(*G); build_play(*g);
        for (int f = 0; f < NFEEL; f++) {
            build_events(g->play, &GEN_SETS[g->set], FEEL_AMT[f], nomute, *ev);
            gf::build_events(G->play, G->set, f, nomute32, G->e); cases++;
            std::vector<H> x, y;
            for (int i = 0; i < ev->n; i++) x.push_back({ev->ev[i].ppq, ev->ev[i].pad, ev->ev[i].vel});
            for (int i = 0; i < G->e.n; i++) y.push_back({q(G->e.ev[i].t), G->e.ev[i].pad, G->e.ev[i].vel});
            if (!same_hits(x, y)) bad("events at a Feel", n + 1, f);
        }
        for (int k = 0; k < 2; k++) { rebuild(*g, lists_case(n, k), l[0]); gf::rebuild(*G, conv(lists_case(n, k)), L[0]); cases++; if (!same_lists(l[0], L[0])) bad("the punch-ins' lists", n + 1, k); }
    }
    for (int sc = 0; sc < NSCRIPT; sc++) for (int i = 0; i < 72; i++) {   // 32nd by 32nd
        rebuild(*g, punch_case(i), l[0]); gf::rebuild(*G, conv(punch_case(i)), L[0]); cases++;
        Player a; auto b = std::make_unique<gf::Player>(); a.use(&l[0]); b->use(&L[0]); a.start_at(0); b->start_at(0);
        int at = 0; double tempo = punch_tempo(i);
        for (int j = 0; j < 2 * SLOTS; j++) {
            for (; SCRIPTS[sc].a[at].pad != ACT_END && SCRIPTS[sc].a[at].c < j * SLOT; at++) {
                auto& x = SCRIPTS[sc].a[at]; if (x.pad < 0) continue;
                int32_t c = (int32_t)std::lround(x.c * 98304);
                if (x.down) { a.fx_down(PAD_FX[x.pad], q(c) - a.clock_offset()); b->fx_down(gf::PAD_FX[x.pad], c - b->clk_off); }
                else { a.fx_up(PAD_FX[x.pad], q(c) - a.clock_offset()); b->fx_up(gf::PAD_FX[x.pad], c - b->clk_off); }
            }
            if (j == SLOTS) { a.jump(8.0, 0.0); b->jump(gf::LOOP, 0); }
            hit_t o[MAX_SLOT_HITS]; int n = a.slot_hits(j * SLOT - a.clock_offset(), tempo, o), m = b->slot_hits(j * gf::SLOT - b->clk_off, (int32_t)std::lround(tempo * 100));
            std::vector<H> x, y; for (int k = 0; k < n; k++) x.push_back({o[k].t, o[k].pad, o[k].vel}); for (int k = 0; k < m; k++) y.push_back({q(b->hits[k].t), b->hits[k].pad, b->hits[k].vel});
            if (!same_hits(x, y)) { bad(SCRIPTS[sc].name, i, j); break; }
        }
    }
    for (int sc = 0; sc < NSCRIPT; sc++) for (int i = 0; i < 72; i += 3) {   // through run(), a pulse at a time
        Settings s = punch_case(i); rebuild(*g, s, l[0]); gf::rebuild(*G, conv(s), L[0]); cases++;
        Both p; p.a->use(&l[0]); p.b->use(&L[0]); int at = 0, alt = 0; int32_t pos = 0; bool ok = true;
        for (int32_t c = 0; c < 2 * gf::LOOP; c += gf::PULSE) {
            std::vector<gf::PadEvent> in; bool play = true;
            for (; SCRIPTS[sc].a[at].pad != ACT_END && SCRIPTS[sc].a[at].c * 98304 < c + gf::PULSE; at++) {
                auto& x = SCRIPTS[sc].a[at];
                if (x.pad == ACT_STOP) play = false; else if (x.pad == ACT_JUMP) pos = (int32_t)(x.to * 98304);
                else if (x.pad == ACT_LISTS) { alt = !alt; Settings z = alt ? alt_lists(s) : s; rebuild(*g, z, l[alt]); gf::rebuild(*G, conv(z), L[alt]); p.a->use(&l[alt]); p.b->use(&L[alt]); }
                else in.push_back({pos, x.pad, x.down});
            }
            ok &= p.step(play, pos, punch_tempo(i), in);
            pos = play ? pos + gf::PULSE : 0; if (pos >= gf::LOOP) pos -= gf::LOOP;
        }
        if (!p.settle() || !ok) bad(SCRIPTS[sc].name, i, -1);
    }
    if (cases != gen_fixture_cases) bad("the number of cases", cases, gen_fixture_cases);
    int fixture = cases;
    uint32_t r = 12345; auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (int)(r % (unsigned)n); };
    for (int run = 0; run < 400; run++) {   // random knobs, pads, tempos and lengths of loop
        Settings s; s.groove = rnd(100); s.stop = rnd(5); for (int d = 0; d < NDRUM; d++) { s.take[d] = rnd(21); s.dens[d] = rnd(7); s.mute[d] = !rnd(5); }
        rebuild(*g, s, l[0]); gf::rebuild(*G, conv(s), L[0]);
        Both p; p.a->use(&l[0]); p.b->use(&L[0]); double tempo = 40 + rnd(16000) / 100.0; bool ok = true, dn[16] {}; int32_t pos = 0, loop = gf::BAR * (1 + rnd(4));
        for (int i = 0; i < 96 * 32; i++) {
            std::vector<gf::PadEvent> in; if (!rnd(40)) { int pad = rnd(16); dn[pad] = !dn[pad]; in.push_back({pos + rnd(1024), pad, dn[pad]}); }
            ok &= p.step(rnd(3000) != 0, pos, tempo, in); pos += gf::PULSE; if (pos >= loop) pos = 0;
        }
        auto X = p.x, Y = p.y;
        if (!p.settle() || !ok) {
            bad("random play", run);
            std::printf("  cut agrees %d, %zu hits against %zu, tempo %.2f, loop %d\n", ok, X.size(), Y.size(), tempo, loop / gf::BAR);
            for (auto& a : X) { bool f = false; for (auto& b : Y) f |= a.pad == b.pad && a.vel == b.vel && std::fabs(a.t - b.t) <= NEAR; if (!f) std::printf("  only the original: pulse %.4f pad %d vel %d\n", a.t * 96, a.pad, a.vel); }
            for (auto& a : Y) { bool f = false; for (auto& b : X) f |= a.pad == b.pad && a.vel == b.vel && std::fabs(a.t - b.t) <= NEAR; if (!f) std::printf("  only the port: pulse %.4f pad %d vel %d\n", a.t * 96, a.pad, a.vel); }
        }
    }
    std::printf("%s: %d of Generate's cases, 400 random runs of 8 bars, %ld hits compared; largest time difference %.2f of a unit (%.4f ms at 90 BPM); %ld lists where two hits at the same instant traded order\n",
                failed ? "FAILED" : "ok", fixture, hits, worst * 98304, worst * 60000 / 90, swaps);
    return failed != 0;
}
