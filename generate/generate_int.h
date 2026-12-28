// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Generate's grooves and punch-ins in whole numbers, for an open-field pack on the OP-1 Field. A port of Found OS's
// generate_groove.h (itself Generate for MPC 1.3), function for function, under what pack code allows: no floating
// point, no division by a variable, no 64-bit multiplication, no memcpy or memset, no heap, small stacks.
//
// Time is whole units, 98304 to the quarter note, so a sequencer pulse (96 to the quarter) is exactly 1024 units and a
// 32nd is 12288. rebuild() is the slow side (the display thread's frame function); Player is the clock's side.
#pragma once
#include <stdint.h>
#include "gen_int_tables.h"
namespace genfield {
typedef int32_t i32; typedef uint32_t u32; typedef uint8_t u8;
enum { NDRUM = 4, MAXPADS = 4, TAKES = 21, TAKE_SEARCH = 400, NDENS = 7, AS_PLAYED = 3, GROOVES = 100, NFEEL = 5, STEPS = 32,
       NSETS = 4, NSTYLES = 4, SLOTS = 64, MAX_EVENTS = 16 * STEPS, MAX_PEND = 512, MAX_SLOT_HITS = 80 };
enum { KICK = 4, SNARE = 5, GHOST_KICK = 0 };
enum : i32 { QUARTER = 98304, PULSE = 1024, STEP = QUARTER / 4, SLOT = QUARTER / 8, HALF = SLOT / 2, LOOP = QUARTER * 8, BAR = QUARTER * 4, NEVER = 0x7fffffff };
static const int8_t DRUM_PADS[NDRUM][MAXPADS] = {{4, -1, -1, -1}, {5, -1, -1, -1}, {6, 7, 11, 2}, {0, 8, -1, -1}};
enum { FX_ROLL_SNARE, FX_ROLL_SPEED, FX_ROLL_KICK, FX_FLAM, FX_FILL_ALL, FX_FILL_NOHATS, FX_FILL_HATS, FX_STRIP, FX_HALF, FX_REP4, FX_REP8,
       FX_DROP, FX_CUT, NFX, FX_FREE = -1, FX_HOLD = -2 };
static const int8_t PAD_FX[16] = {FX_HOLD, FX_DROP, FX_CUT, FX_FREE, FX_HALF, FX_REP4, FX_REP8, FX_FREE,
                                  FX_FILL_ALL, FX_FILL_NOHATS, FX_FILL_HATS, FX_STRIP, FX_ROLL_SNARE, FX_ROLL_SPEED, FX_ROLL_KICK, FX_FLAM};
enum { V_PLAIN, V_FILL_ALL, V_FILL_NOHATS, V_FILL_HATS, V_STRIP, V_HALF, NVAR };

struct grid_t { u8 vel[16][STEPS]; };                       // 0 = rest, else 1..100
struct event_t { i32 t; u8 pad, vel; };                     // vel 1..127 from here on
struct events_t { i32 n; event_t ev[MAX_EVENTS]; };
struct slotted_t { i32 first[SLOTS + 1]; event_t ev[MAX_EVENTS]; };   // t: off its 32nd
struct lists_t { slotted_t v[NVAR]; u8 silent[16]; };
struct hit_t { i32 t; u8 pad, vel; };
struct Settings { i32 groove, feel, take[NDRUM], dens[NDRUM], mute[NDRUM]; };
inline void defaults(Settings& s) { s.groove = s.feel = 0; for (int d = 0; d < NDRUM; d++) { s.take[d] = 0; s.dens[d] = AS_PLAYED; s.mute[d] = 0; } }

// ---- sums a pack has no library for ----
// The high word of a 32 by 32 bit product, from 16-bit halves.
inline u32 mulhi(u32 a, u32 b) {
    u32 al = a & 0xffff, ah = a >> 16, bl = b & 0xffff, bh = b >> 16;
    u32 m = ah * bl + ((al * bl) >> 16), k = al * bh + (m & 0xffff);
    return ah * bh + (m >> 16) + (k >> 16);
}
inline u32 third(u32 x) { return mulhi(x, 0xaaaaaaabu) >> 1; }                    // x / 3, exact for every x
inline i32 down(i32 t, int k) {                                                   // floor(t / (3 << k))
    return t >= 0 ? (i32)third((u32)t >> k) : -1 - (i32)third((u32)(-1 - t) >> k);
}
inline i32 wrap(i32 t, int k) { return t - down(t, k) * (3 << k); }                // t mod (3 << k), never negative
enum { K_SLOT = 12, K_STEP = 13, K_8TH = 14, K_QUARTER = 15, K_LOOP = 18 };       // 3 << k is that length
inline i32 up_step(i32 t) { return (down(t - 1, K_STEP) + 1) * STEP; }            // the 16th at or after t

// Every array and working list, so that nothing large is ever on a stack.
struct Groove {
    grid_t groove, taken, play, tmp, saved;
    i32 index, set, feel, take[NDRUM], dens[NDRUM], mute[NDRUM];
    u32 rng;
    u32 adj, noun;                                          // the groove's name, by its words' numbers
    u8 orig[MAXPADS][STEPS], cand[MAXPADS][STEPS], kept[TAKES][MAXPADS][STEPS];
    struct { u32 score; u8 pad, step; } c[MAXPADS * STEPS];
    events_t e, h;
    i32 count[SLOTS], at[SLOTS], slot[MAX_EVENTS];
};
inline void init(Groove& g) { g.index = -1; }

inline u32 next(Groove& g) { u32 x = g.rng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return g.rng = x; }
inline void copy(grid_t& to, const grid_t& from) { for (int p = 0; p < 16; p++) for (int s = 0; s < STEPS; s++) to.vel[p][s] = from.vel[p][s]; }
inline u32 mix32(u32 x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x ? x : 1; }
inline bool has_hits(const grid_t& g, int pad) { for (int s = 0; s < STEPS; s++) if (g.vel[pad][s]) return true; return false; }
inline u32 mod(u32 x, u32 m) { u32 r = 0; for (int i = 31; i >= 0; i--) { r = r << 1 | (x >> i & 1); if (r >= m) r -= m; } return r; }

// One pad's row, from the chance at each step times the lift of every pad already there. The chance is m * 2^-e with
// m's top bit set, so that a run of large and small lifts loses nothing on the way.
inline void write_row(Groove& g, grid_t& gr, int pad, u32 ctx) {
    u8 row[STEPS];
    for (int s = 0; s < STEPS; s++) {
        row[s] = 0;
        u32 m = BASE[g.set][pad][s];
        i32 e = 32;
        for (int b = 0; b < 16 && m; b++) {
            if (b == pad || !(ctx >> b & 1) || !gr.vel[b][s]) continue;
            while (!(m >> 31)) { m <<= 1; e++; }
            m = mulhi(m, LIFT_M[g.set][pad][b]);
            e += LIFT_E[g.set][pad][b] - 32;
        }
        while (m && !(m >> 31)) { m <<= 1; e++; }
        u32 r = next(g) >> 8, lim;                          // a draw is r of 2^24; a hit is r < chance * 2^24
        if (!m) lim = 0;
        else if (e < 32) lim = 1u << 24;                    // 1 or more: always
        else { i32 k = e - 24; lim = k > 31 ? 1 : (m >> k) + ((m & ((1u << k) - 1)) != 0); }
        if (r >= lim) continue;
        i32 v = VEL20[g.set][pad][s] + (i32)(next(g) >> 8) - (8 << 20);
        if (v < 10 << 20) v = 10 << 20;
        if (v > 100 << 20) v = 100 << 20;
        row[s] = (u8)((v + (1 << 19)) >> 20);
    }
    for (int s = 0; s < STEPS; s++) gr.vel[pad][s] = row[s];
}

inline void load_groove(Groove& g, i32 index) {
    g.rng = mix32((u32)(index + 1) * 0x9e3779b1u ^ 0x5346476eu);
    u32 style = (next(g) >> 8) >> 22, total = 0, sum = 0;
    for (int i = 0; i < NSETS; i++) if ((u32)SETS[i].style == style) total += SETS[i].n;
    u32 r = (next(g) >> 8) * total;                         // under 256 performances a style, so it fits
    g.set = 0;
    for (int i = 0; i < NSETS; i++) {
        if ((u32)SETS[i].style != style) continue;
        g.set = i; sum += SETS[i].n;
        if (r < sum << 24) break;
    }
    for (int p = 0; p < 16; p++) for (int s = 0; s < STEPS; s++) g.groove.vel[p][s] = 0;
    u32 ctx = 0;
    for (int k = 0; k < SETS[g.set].order_n; k++) { write_row(g, g.groove, SETS[g.set].order[k], ctx); ctx |= 1u << SETS[g.set].order[k]; }
    g.adj = next(g); g.noun = next(g);
    g.index = index;
}

inline int drum_pads(const Groove& g, int drum, int out[MAXPADS]) {
    int n = 0;
    for (int k = 0; k < SETS[g.set].order_n; k++) for (int j = 0; j < MAXPADS; j++)
        if (DRUM_PADS[drum][j] == SETS[g.set].order[k]) out[n++] = SETS[g.set].order[k];
    return n;
}
inline bool same(const u8 a[MAXPADS][STEPS], const u8 b[MAXPADS][STEPS]) {
    for (int k = 0; k < MAXPADS; k++) for (int s = 0; s < STEPS; s++) if (a[k][s] != b[k][s]) return false;
    return true;
}
inline void apply_take(Groove& g, int drum, int take) {
    int pads[MAXPADS], np = drum_pads(g, drum, pads), found = 0;
    for (int k = 0; k < MAXPADS; k++) for (int s = 0; s < STEPS; s++) g.orig[k][s] = k < np ? g.groove.vel[pads[k]][s] : 0;
    copy(g.tmp, g.groove);
    for (int seed = 1; seed <= TAKE_SEARCH && found < take; seed++) {
        for (int k = 0; k < np; k++) for (int s = 0; s < STEPS; s++) g.tmp.vel[pads[k]][s] = 0;
        u32 ctx = 0;
        for (int b = 0; b < 16; b++) if (has_hits(g.tmp, b)) ctx |= 1u << b;
        g.rng = mix32((u32)(g.index + 1) * 0x9e3779b1u ^ (u32)(drum + 1) * 0x85ebca6bu ^ (u32)seed * 0xc2b2ae35u ^ 0x5346476eu);
        for (int k = 0; k < np; k++) { write_row(g, g.tmp, pads[k], ctx); ctx |= 1u << pads[k]; }
        u32 any = 0;
        for (int k = 0; k < MAXPADS; k++) for (int s = 0; s < STEPS; s++) any |= g.cand[k][s] = k < np ? g.tmp.vel[pads[k]][s] : 0;
        if (!any || same(g.cand, g.orig)) continue;
        bool dup = false;
        for (int f = 0; f < found && !dup; f++) dup = same(g.cand, g.kept[f]);
        if (dup) continue;
        for (int k = 0; k < MAXPADS; k++) for (int s = 0; s < STEPS; s++) g.kept[found][k][s] = g.cand[k][s];
        found++;
    }
    if (!found) return;
    for (int k = 0; k < np; k++) for (int s = 0; s < STEPS; s++) g.play.vel[pads[k]][s] = g.kept[found - 1][k][s];
}
inline void apply_density(Groove& g, int drum, int zone) {
    int pads[MAXPADS], np = drum_pads(g, drum, pads), n = 0, hits = 0;
    for (int k = 0; k < np; k++) for (int s = 0; s < STEPS; s++) hits += g.play.vel[pads[k]][s] > 0;
    auto put = [&](int p, int s) { g.c[n].score = BASE[g.set][p][s]; g.c[n].pad = (u8)p; g.c[n].step = (u8)s; n++; };
    auto drop = [&](int i) { n--; g.c[i].score = g.c[n].score; g.c[i].pad = g.c[n].pad; g.c[i].step = g.c[n].step; };
    if (zone < AS_PLAYED) {
        int keep = (hits * (zone + 1) + 3) >> 2;            // a quarter, a half, three quarters, rounded up
        for (int k = 0; k < np; k++) for (int s = 0; s < STEPS; s++) if (g.play.vel[pads[k]][s]) put(pads[k], s);
        while (n > keep) {
            int w = 0;
            for (int i = 1; i < n; i++) if (g.c[i].score < g.c[w].score || (g.c[i].score == g.c[w].score && g.c[i].step > g.c[w].step)) w = i;
            g.play.vel[g.c[w].pad][g.c[w].step] = 0;
            drop(w);
        }
    } else if (zone > AS_PLAYED) {
        int add = ((hits > 2 ? hits : 2) * (1 << (zone - 4)) + 3) >> 2;    // a quarter, a half, all of them again
        for (int s = 0; s < STEPS; s++) {
            u32 there = 0;
            for (int k = 0; k < np; k++) there |= g.play.vel[pads[k]][s];
            if (there) continue;
            for (int k = 0; k < np; k++) if (BASE[g.set][pads[k]][s]) put(pads[k], s);
        }
        for (int a = 0; a < add && n > 0; a++) {
            int w = 0;
            for (int i = 1; i < n; i++) if (g.c[i].score > g.c[w].score || (g.c[i].score == g.c[w].score && g.c[i].step < g.c[w].step)) w = i;
            int p = g.c[w].pad, s = g.c[w].step;
            g.play.vel[p][s] = VEL100[g.set][p][s];
            for (int i = 0; i < n;) if (g.c[i].step == s) drop(i); else i++;
        }
    }
}
inline bool muted(const i32 mute[NDRUM], int pad) {
    for (int d = 0; d < NDRUM; d++) if (mute[d]) for (int j = 0; j < MAXPADS; j++) if (DRUM_PADS[d][j] == pad) return true;
    return false;
}
inline bool is_hat(int pad) { return pad == 6 || pad == 7 || pad == 11 || pad == 2; }

inline void build_play(Groove& g) {
    copy(g.play, g.groove);
    for (int d = 0; d < NDRUM; d++) if (g.take[d]) apply_take(g, d, g.take[d]);
    copy(g.taken, g.play);
    for (int d = 0; d < NDRUM; d++) if (g.dens[d] != AS_PLAYED) apply_density(g, d, g.dens[d]);
}
inline void build_events(const grid_t& gr, int set, int feel, const i32 mute[NDRUM], events_t& out) {
    out.n = 0;
    for (int pad = 0; pad < 16; pad++) {
        if (muted(mute, pad)) continue;
        for (int s = 0; s < STEPS; s++) {
            int v = gr.vel[pad][s];
            if (!v) continue;
            i32 t = s * STEP;
            if (feel) { t += SHIFT[feel - 1][set][pad][s]; if (t < 0) t = 0; }
            event_t& e = out.ev[out.n++];
            e.t = t; e.pad = (u8)pad; e.vel = MIDI_VEL[v];
        }
    }
}
inline void slot_list(Groove& g, const events_t& in, slotted_t& out) {
    for (int j = 0; j < SLOTS; j++) g.count[j] = 0;
    for (int k = 0; k < in.n; k++) { g.slot[k] = down(in.ev[k].t + HALF, K_SLOT); g.count[g.slot[k] & (SLOTS - 1)]++; }
    out.first[0] = 0;
    for (int j = 0; j < SLOTS; j++) { out.first[j + 1] = out.first[j] + g.count[j]; g.at[j] = out.first[j]; }
    for (int k = 0; k < in.n; k++) {
        event_t& e = out.ev[g.at[g.slot[k] & (SLOTS - 1)]++];
        e.t = in.ev[k].t - g.slot[k] * SLOT; e.pad = in.ev[k].pad; e.vel = in.ev[k].vel;
    }
}
inline void half_time(const events_t& in, events_t& out) {
    out.n = 0;
    for (int k = 0; k < in.n; k++) {
        i32 t = in.ev[k].t;
        if (!is_hat(in.ev[k].pad)) {
            i32 b = t + HALF >= 2 * BAR ? 2 * BAR : t + HALF >= BAR ? BAR : 0;   // a loop here would compile to a division
            i32 x = t - b;
            if (x >= BAR / 2 - HALF) continue;
            t = wrap(b + 2 * x, K_LOOP);
        }
        event_t& e = out.ev[out.n++];
        e.t = t; e.pad = in.ev[k].pad; e.vel = in.ev[k].vel;
    }
}
inline void publish(Groove& g, lists_t& out) {
    static const int8_t ZONE[4][NDRUM] = {{6, 6, 6, 6}, {6, 6, -1, 6}, {-1, -1, 6, -1}, {0, 0, 0, 0}};
    build_events(g.play, g.set, g.feel, g.mute, g.e);
    slot_list(g, g.e, out.v[V_PLAIN]);
    half_time(g.e, g.h);
    slot_list(g, g.h, out.v[V_HALF]);
    copy(g.saved, g.play);
    for (int k = 0; k < 4; k++) {
        copy(g.play, g.taken);
        for (int d = 0; d < NDRUM; d++) { int z = ZONE[k][d] < 0 ? g.dens[d] : ZONE[k][d]; if (z != AS_PLAYED) apply_density(g, d, z); }
        build_events(g.play, g.set, g.feel, g.mute, g.h);
        slot_list(g, g.h, out.v[V_FILL_ALL + k]);
    }
    copy(g.play, g.saved);
    for (int p = 0; p < 16; p++) out.silent[p] = muted(g.mute, p);
}
inline i32 hold(i32 v, i32 lo, i32 hi) { return v < lo ? lo : v > hi ? hi : v; }
// The slow side's one call: the groove for `s`, and the lists that play it.
inline void rebuild(Groove& g, const Settings& s, lists_t& out) {
    i32 index = hold(s.groove, 0, GROOVES - 1);
    if (index != g.index) load_groove(g, index);
    g.feel = hold(s.feel, 0, NFEEL - 1);
    for (int d = 0; d < NDRUM; d++) { g.take[d] = hold(s.take[d], 0, TAKES - 1); g.dens[d] = hold(s.dens[d], 0, NDENS - 1); g.mute[d] = s.mute[d] ? 1 : 0; }
    build_play(g);
    publish(g, out);
}

struct PadEvent { i32 t; i32 pad, down; };
struct fx_t { i32 start, end, src; u32 seq; u8 on, latched, consumed; };

// The clock's side. Zeroed memory plus use() is a ready Player. Positions are 0 or later.
struct Player {
    const lists_t* live;
    fx_t pfx[NFX];
    u8 hold_down, hold_used, playing, pressed[16];
    u32 seq;
    i32 clk_off, next_slot, next_pos, npend;
    struct pend_t { i32 t, slot; u8 pad, vel; } pend[MAX_PEND], due[MAX_PEND];
    hit_t hits[MAX_SLOT_HITS];

    void use(const lists_t* l) {
        live = l; npend = 0;
        if (playing) next_slot = (down(next_pos - HALF, K_SLOT) + 1) * SLOT;
    }
    // One stretch of time, [start, end): a pulse is start = pulses * PULSE, end = start + PULSE. tempo is hundredths of
    // a BPM, as the base hands it. emit(t, pad, vel) in time order. True where the caller must end sounding notes.
    template <class Emit> bool run(bool play, i32 start, i32 end, i32 tempo, const PadEvent* in, int nin, Emit&& emit) {
        if (!play) { bool cut = playing; playing = 0; fx_clear(); return cut; }
        bool cut = false;
        if (!playing) start_at(start);
        else if (start != next_pos) { jump(next_pos, start); cut = true; }
        playing = 1; next_pos = end;
        for (int k = 0; k < nin; k++) {
            int pad = in[k].pad;
            if (pad < 0 || pad > 15) continue;
            if (in[k].down) { pressed[pad] = 1; fx_down(PAD_FX[pad], in[k].t); }
            else { bool was = pressed[pad]; pressed[pad] = 0; if (was) fx_up(PAD_FX[pad], in[k].t); }
        }
        while (next_slot - STEP < end) {
            int n = slot_hits(next_slot, tempo);
            for (int i = 0; i < n && npend < MAX_PEND; i++) { pend_t& p = pend[npend++]; p.t = hits[i].t; p.slot = next_slot; p.pad = hits[i].pad; p.vel = hits[i].vel; }
            next_slot += SLOT;
        }
        int nd = 0;
        for (int k = 0; k < npend;)
            if (pend[k].t < end) { if (pend[k].t >= start && pend[k].t >= 0) set(due[nd++], pend[k]); set(pend[k], pend[--npend]); }
            else k++;
        for (int a = 1; a < nd; a++) for (int b = a; b > 0 && due[b].t < due[b - 1].t; b--) { pend_t x; set(x, due[b]); set(due[b], due[b - 1]); set(due[b - 1], x); }
        for (int k = 0; k < nd; k++) emit(due[k].t, due[k].pad, due[k].vel);
        for (int k = 0; k < NFX; k++) if (pfx[k].on && start + clk_off >= pfx[k].end) pfx[k].on = 0;
        return cut;
    }
    void start_at(i32 pos) { fx_clear(); clk_off = 0; restart(pos); }
    void jump(i32 from, i32 to) {
        clk_off += from - to;
        if (clk_off > 1 << 29) {                            // hours of looping: bring the clock and what it times back
            i32 by = down(clk_off, K_LOOP) * LOOP;
            clk_off -= by;
            for (int k = 0; k < NFX; k++) if (pfx[k].on) { pfx[k].start -= by; if (pfx[k].end != NEVER) pfx[k].end -= by; }
        }
        restart(to);
    }
    // The hits the 32nd at T plays, into hits[].
    int slot_hits(i32 T, i32 tempo) {
        i32 c = T + clk_off;
        u32 act = 0; int base = -1, n = 0;
        for (int k = 0; k < NFX; k++) {
            if (!(pfx[k].on && c >= pfx[k].start && c < pfx[k].end)) continue;
            act |= 1u << k;
            if (k >= FX_FILL_ALL && k <= FX_REP8 && (base < 0 || pfx[k].seq > pfx[base].seq)) base = k;
        }
        if (act >> FX_CUT & 1) return 0;
        const slotted_t* L = &live->v[V_PLAIN];
        i32 q = wrap(T, K_LOOP);
        if (base == FX_REP4 || base == FX_REP8) q = wrap(pfx[base].src + wrap(c - pfx[base].start, base == FX_REP4 ? K_QUARTER : K_8TH), K_LOOP);
        else if (base >= 0) L = &live->v[base == FX_HALF ? V_HALF : V_FILL_ALL + (base - FX_FILL_ALL)];
        int j = down(q + HALF, K_SLOT) & (SLOTS - 1);
        for (int i = L->first[j]; i < L->first[j + 1] && n < MAX_SLOT_HITS; i++) add(n, T + L->ev[i].t, L->ev[i].pad, L->ev[i].vel);
        for (int k = FX_ROLL_SNARE; k <= FX_ROLL_KICK; k++) {
            if (!(act >> k & 1)) continue;
            int pad = k == FX_ROLL_KICK ? KICK : SNARE, v = roll_vel(k, T, c - pfx[k].start);
            bool has = false;
            if (live->silent[pad] || !v) continue;
            for (int i = 0; i < n;) if (hits[i].pad == pad && hits[i].vel <= v) take_out(i, n); else has |= hits[i++].pad == pad;
            if (!has && n < MAX_SLOT_HITS) add(n, T, pad, v);
        }
        if (act >> FX_FLAM & 1) {
            i32 lead = (tempo * 26844 + 32768) >> 16;       // 25 ms, in units
            for (int i = 0, m = n; i < m && n < MAX_SLOT_HITS; i++) if (hits[i].pad == SNARE) add(n, hits[i].t - lead, SNARE, FLAM_VEL[hits[i].vel]);
        }
        if (act >> FX_DROP & 1)
            for (int i = 0; i < n;) { if (hits[i].pad == KICK || hits[i].pad == GHOST_KICK) take_out(i, n); else i++; }
        return n;
    }
    void fx_down(int k, i32 t) {
        if (k == FX_FREE) return;
        if (k == FX_HOLD) { hold_down = 1; hold_used = 0; return; }
        fx_t& f = pfx[k];
        i32 b = up_step(t);
        if (f.on && f.latched && f.end == NEVER) { fx_end(f, t); f.consumed = 1; return; }
        f.start = b + clk_off; f.end = NEVER; f.src = wrap(b, K_LOOP); f.seq = ++seq; f.on = 1; f.latched = hold_down; f.consumed = 0;
        if (hold_down) hold_used = 1;
        reopen(b);
    }
    void fx_up(int k, i32 t) {
        if (k == FX_FREE) return;
        if (k == FX_HOLD) {
            hold_down = 0;
            if (!hold_used) for (int j = 0; j < NFX; j++) if (pfx[j].on && pfx[j].latched && pfx[j].end == NEVER) fx_end(pfx[j], t);
            return;
        }
        fx_t& f = pfx[k];
        if (!f.on) return;
        if (f.consumed) { f.consumed = 0; return; }
        if (hold_down) { f.latched = 1; hold_used = 1; }
        if (!f.latched) fx_end(f, t);
    }
private:
    static void set(pend_t& a, const pend_t& b) { a.t = b.t; a.slot = b.slot; a.pad = b.pad; a.vel = b.vel; }
    void add(int& n, i32 t, int pad, int vel) { hits[n].t = t; hits[n].pad = (u8)pad; hits[n].vel = (u8)vel; n++; }
    void take_out(int i, int& n) { n--; hits[i].t = hits[n].t; hits[i].pad = hits[n].pad; hits[i].vel = hits[n].vel; }
    static int roll_vel(int k, i32 T, i32 e) {              // e: since the effect began, whole 32nds
        if (e < 0) return 0;
        i32 j = down(T, K_SLOT), m = down(e, K_SLOT);
        if (k == FX_ROLL_SPEED) {
            if (j & (e < QUARTER * 2 ? 3 : e < QUARTER * 3 ? 1 : 0)) return 0;
            return 50 + ((77 * (m < 32 ? m : 32) + 16) >> 5);
        }
        if (j & 1) return 0;
        m >>= 1;
        return 50 + ((77 * (m < 16 ? m : 16) + 8) >> 4);
    }
    void fx_clear() {
        for (int k = 0; k < NFX; k++) { pfx[k].start = pfx[k].end = pfx[k].src = 0; pfx[k].seq = 0; pfx[k].on = pfx[k].latched = pfx[k].consumed = 0; }
        hold_down = hold_used = 0;
        for (int p = 0; p < 16; p++) pressed[p] = 0;
    }
    void reopen(i32 b) { for (int k = 0; k < npend;) if (pend[k].slot >= b) set(pend[k], pend[--npend]); else k++; if (next_slot > b) next_slot = b; }
    void restart(i32 start) { npend = 0; next_slot = (down(start - HALF, K_SLOT) + 1) * SLOT; }
    void fx_end(fx_t& f, i32 t) { i32 b = up_step(t), least = f.start - clk_off + STEP; if (b < least) b = least; f.end = b + clk_off; reopen(b); }
};
} // namespace genfield
