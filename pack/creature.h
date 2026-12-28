// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// The creature: mockups/creature/screen.js, the locked screen, function for function. Its numbers
// are that file's. Change nothing here that isn't changed there first.
#pragma once
#include "draw.h"
#include "../generate/generate_int.h"
namespace creature {
using namespace draw;
enum : unsigned { BLUE = rgb(0x5f94cf), OCHRE = rgb(0xc8954f), GREY = rgb(0xb9bbbd), RED = rgb(0xee3a26), WHITE = rgb(0xe9ebe8), DIM = rgb(0x4a4d50), OUT = rgb(0x26282a), OUT2 = rgb(0x1b1c1d) };
static const uint16_t INK[4] = {BLUE, OCHRE, GREY, RED}, DARK[4] = {rgb(0x22364d), rgb(0x4a361d), rgb(0x45474a), rgb(0x561a13)};
static const char DRUM[4][6] = {"kick", "snare", "hats", "ghost"}, FEEL[5][11] = {"mechanical", "rigid", "loose", "sloppy", "drunk"};
static const char DENS[7][10] = {"sparsest", "sparser", "sparse", "as played", "busy", "busier", "busiest"};
static const char FXW[13][13] = {"roll", "speed roll", "kick roll", "flam", "fill", "fill no hats", "fill hats", "strip", "half-time", "repeat 1/4", "repeat 1/8", "drop", "cut"};
// What the page shows. pos: the song position with the clock's offset, in the engine's units; step: 0 to 31, in 256ths.
struct Look { const genfield::Settings* set; const genfield::Groove* g; i32 on, pos, step, fx[13], nfx, held; };
struct Life { i32 env[4], open, flam, wake, jolt, f, needle, lift, tell_t; unsigned tell_c; char big[12], small[8]; };
static Life life;

static int put(char* to, int at_, const char* s) { while (*s) to[at_++] = *s++; to[at_] = 0; return at_; }
static int number(char* to, int at_, i32 n) { char d[4]; int k = 0; do { i32 t = 0; while (n >= 10) { n -= 10; t++; } d[k++] = (char)('0' + n); n = t; } while (n && k < 4); while (k) to[at_++] = d[--k]; to[at_] = 0; return at_; }
static void hit(int pad, i32 vel, bool grace) {
    int d = pad == 4 ? 0 : pad == 5 ? 1 : pad == 0 || pad == 8 ? 3 : 2; i32 e = part(.45) + vel * 71;
    life.env[d] = most(life.env[d], e); if (pad == 7) life.open = ONE; if (grace) life.flam = ONE;
}
static void tell(int drum, const char* big) { life.tell_t = 80; life.tell_c = INK[drum]; put(life.small, 0, DRUM[drum]); put(life.big, 0, big); }
struct Chance { u32 x; i32 next() { x = genfield::mix32(x + 0x6d2b79f5u); return (i32)(x >> 18); } };   // 0 to 16383
inline Chance chance(u32 n) { Chance c; c.x = genfield::mix32(n * 2654435761u); return c; }

static void bolt(i32 x0, i32 y0, i32 x1, i32 y1, i32 amp, unsigned colour, i32 wide) {
    Chance r = chance((u32)(life.f >> 1) * 97 + (u32)((x0 >> 6) * 13 + (x1 >> 6)));
    i32 dx = x1 - x0, dy = y1 - y0, len = most(1, (i32)root((u32)(dx * dx + dy * dy))), n = most(5, (i32)udiv((u32)len, 9 * 64)); if (n > 40) n = 40;
    i32 nx = (away(dy) << 6) , ny = away(dx) << 6; nx = (i32)udiv((u32)nx, (u32)len) * (dy > 0 ? -1 : 1); ny = (i32)udiv((u32)ny, (u32)len) * (dx < 0 ? -1 : 1);   // across it, 64 = 1
    i32 per = (i32)udiv(65536, (u32)n), bx = 0, by = 0, branch = -1;
    static i32 X[42], Y[42]; X[0] = x0; Y[0] = y0; X[n] = x1; Y[n] = y1;
    for (int i = 1; i < n; i++) { i32 t = i * per, o = (((r.next() - 8192) >> 3) * amp) >> 10; o = (o * art::STRAY[t >> 10]) >> 8; X[i] = x0 + ((dx * (t >> 4)) >> 12) + ((nx * o) >> 6); Y[i] = y0 + ((dy * (t >> 4)) >> 12) + ((ny * o) >> 6); }
    for (int i = 0; i <= n; i++) set(i, X[i], Y[i]);
    stroke(n + 1, wide, colour);
    if (amp > q(6)) { branch = 1 + ((r.next() * (n - 2)) >> 14); bx = X[branch]; by = Y[branch]; i32 a = r.next() - 8192, b = r.next(), c = r.next() - 8192, d = r.next(); set(0, bx, by); set(1, bx + mul(a, 22 * 64), by + q(6) + mul(b, 9 * 64)); set(2, bx + mul(c, 34 * 64), by + q(14) + mul(d, 12 * 64)); stroke(3, q(1), colour); }
}
static void stripes(int n, i32 x, i32 y, unsigned colour) { for (int i = 0; i < n; i++) line(x + i * q(4), y - q(3), x + i * q(4), y + q(3), colour, q(1.5)); }
static void boot(int k, int n, unsigned c) { shape(art::BOOT[k], c, k == 3 ? HOLLOW : EMPTY); stripes(n, q(-1), k == 3 ? q(-9) : q(-1), c); }
static void tool(int k, int n, unsigned c) { shape(art::TOOL[k], c); stripes(n, q(2), 0, c); }
static void hat(int k, int n, unsigned c, i32 up) {
    i32 h = q(-3) - mul(q(7), up);
    if (k == 0) { shape(art::BRIM, c); { Move m(0, h - q(2), -mul(up, turn(.12))); shape(art::HAT[0], c); } line(0, h - q(6), 0, h - q(11), c); return; }
    Move m(0, h + q(3), mul(up, turn(.16))); shape(art::HAT[k], c);
    if (k == 4) { i32 w = mul(q(15), cosine(life.f * turn(.35))); line(-w, q(-14), w, q(-14), c); }
    stripes(n, q(-2), q(-3), c);
}
static void ghost(int k, int n, unsigned c, i32 e) {
    static const u8 GW[7] = {13, 11, 15, 12, 16, 10, 13}, GH[7] = {30, 34, 24, 28, 20, 26, 32}, GM[7] = {3, 2, 4, 3, 5, 2, 4}; static const int16_t WAVE[7] = {555, 704, 480, 512, 410, 640, 416};
    i32 w = GW[k] * 64, h = GH[k] * 32, m = GM[k]; int p = 0; e = least(ONE, e);
    set(p++, -w, h);
    if (k == 3) { set(p++, -w, -h); set(p++, -((w * 77) >> 8), -h + q(5)); set(p++, (w * 77) >> 8, -h + q(5)); set(p++, w, -h); }
    else for (int i = 0; i <= 12; i++) set(p++, -mul(w, cosine(i * 2731)), -h + w - mul(w, sine(i * 2731)));
    set(p++, w, h);
    for (int i = 0; i < m; i++) { i32 a = w - WAVE[k] * i, b = i + 1 < m ? a - WAVE[k] : -w, cx = (a + b) >> 1, cy = h + (i & 1 ? q(5) : q(-7)) + mul(q(2), sine(life.f * turn(.12) + i * turn(1))); for (int j = 1; j <= 6; j++) { i32 s = j * 2731, r = ONE - s; set(p++, mul(mul(a, r), r) + 2 * mul(mul(cx, s), r) + mul(mul(b, s), s), mul(mul(h, r), r) + 2 * mul(mul(cy, s), r) + mul(mul(h, s), s)); } }
    fill(p, 0); stroke(p, q(2), c);
    i32 ey = -h + ((w * 218) >> 8), r = k == 4 ? q(1.6) : q(2.2);
    if (k == 5) dot(0, ey, r, c); else { dot(-((w * 97) >> 8), ey, r, c); dot((w * 97) >> 8, ey, r, c); }
    i32 rx = q(2) + mul(q(2), e), ry = q(.8) + mul(q(3.4), e); for (int i = 0; i <= 14; i++) set(i, mul(rx, cosine(i * 4681)), ey + q(8) + mul(ry, sine(i * 4681))); stroke(15, q(2), c);
    stripes(n, q(-3), h - q(7), c);
}

struct Now { const Look* st; bool cut, xray, half, surge, spin, drop, flam; unsigned W; unsigned tone[4]; i32 lean, beat; };
// The page's still part: the sutures, the dial's marks and the coils. Each is drawn only when something it shows has changed.
// lanes() draws the hits `from` to `to`, whole or, with `part_only`, only what lies near them.
static int lit_step(const Now& o) { return o.st->on && !o.cut ? (o.st->step >> 8) & 31 : -1; }
static i32 step_x(i32 i) { return q(92) + ((i * 40550) >> 6); }
static void lanes(const Now& o, int from, int to, bool part_only) {
    const Look& st = *o.st; const genfield::Settings& s = *st.set; char w[6]; const int now = lit_step(o);
    for (int d = 0; d < 4; d++) {
        i32 y = q(180) + d * 730; bool off = s.mute[d]; unsigned col = o.cut ? OUT : off ? DIM : INK[d], dk = o.cut ? OUT2 : off ? OUT : DARK[d];
        if (!part_only) { text(DRUM[d], q(10), y + q(3), part(1.45), col, q(1.5)); if (s.take[d]) number(w, 0, s.take[d]); else put(w, 0, "-"); text(w, q(76), y + q(3), part(1.45), col, q(1.5), RIGHT); }
        if (off) { for (i32 x = q(88); x < q(403); x += q(7)) if (x + q(4) > clip.x0 * 64 && x - q(2) < clip.x1 * 64) line(x, y, x + q(2), y, dk, q(1)); } else line(q(88), y, q(403.9), y, dk, q(1));
        for (int i = from; i <= to; i++) {
            i32 v = 0; bool op = false; for (int j = 0; j < 4; j++) { int p = genfield::DRUM_PADS[d][j]; if (p < 0) continue; i32 z = st.g->play.vel[p][i]; v = most(v, z); if (z && p == 7) op = true; }
            if (!v) continue;
            i32 h = q(1.6) + ((v * 492) >> 8), x = step_x(i); bool lit = i == now && !off; unsigned c = lit ? (unsigned)WHITE : col; i32 wide = lit ? q(2.2) : q(1.6), hw = (h * 179) >> 8;
            if (op) { i32 r = (h * 205) >> 8; for (int k = 0; k <= 10; k++) set(k, x + mul(r, cosine(k * 6554)), y + mul(r, sine(k * 6554))); stroke(11, q(1.5), c); }
            else { line(x - hw, y - h, x + hw, y + h, c, wide); if (v > 45) line(x + hw, y - h, x - hw, y + h, c, wide); }
        }
        if (!part_only) for (int i = 0; i < 7; i++) solid(418 + i * 8, (y >> 6) - 3, 5, 6, i <= s.dens[d] ? col : dk);
    }
    for (int b = 0; b < 8; b++) { i32 x = q(92) + b * 2534; line(x, q(173), x, b & 3 ? q(174.5) : q(176), DIM, q(1)); }
}
static void marks_of_dial(const Now& o) {
    const i32 feel = o.st->set->feel, cx = q(418), cy = q(66);
    for (int i = 0; i < 5; i++) { i32 a = (i - 2) * turn(.42) - 16384, r = i == feel ? q(37) : q(41); line(cx + mul(r, cosine(a)), cy + mul(r, sine(a)), cx + mul(q(46), cosine(a)), cy + mul(q(46), sine(a)), i == feel ? o.W : o.cut ? (unsigned)OUT : (unsigned)DIM); }
    text(FEEL[feel], cx, q(86), part(1.6), o.W, q(1.6), MIDDLE);
}
static void coils(const Now& o) {
    const unsigned back = o.cut ? OUT2 : DIM;
    for (int s = -1; s < 2; s += 2) { i32 x = q(240) + s * q(100); line(x, q(166), x, q(34), back, q(1.5)); for (i32 y = 60; y < 128; y += 5) line(x - q(6), y * 64, x + q(6), y * 64 + q(2.5), back, q(1.5)); Move m(x, q(30)); shape(art::COIL, o.W); }
    line(q(128), q(168), q(352), q(168), back, q(1.5));
}
static struct { bool drawn; i32 set[14], lit; u8 vel[16][32]; } shown;     // what the still part was last drawn from
static void keep_still(const Now& o) {
    const genfield::Settings& s = *o.st->set; const int now = lit_step(o); bool all = !shown.drawn, dials = all;
    i32 want[14]; for (int d = 0; d < 4; d++) { want[d] = s.take[d]; want[4 + d] = s.dens[d]; want[8 + d] = s.mute[d]; } want[12] = o.cut; want[13] = s.feel;
    const bool cut = all || shown.set[12] != want[12]; if (cut || shown.set[13] != want[13]) dials = true;
    for (int i = 0; i < 13; i++) all |= shown.set[i] != want[i];
    for (int i = 0; i < 14; i++) shown.set[i] = want[i];
    for (int p = 0; p < 16; p++) for (int i = 0; i < 32; i++) if (shown.vel[p][i] != o.st->g->play.vel[p][i]) { shown.vel[p][i] = o.st->g->play.vel[p][i]; all = true; }
    shown.drawn = true;
    if (cut) { begin_still(112, 0, 368, 171); coils(o); }
    if (dials) { begin_still(368, 0, WIDE, 104); marks_of_dial(o); }
    if (all) { begin_still(0, 171, WIDE, TALL); lanes(o, 0, 31, false); }
    else if (now != shown.lit) {                            // the lit hit moves on: the strips round it and round the last one
        const int a = shown.lit, b = now, near_ = a >= 0 && b == a + 1;
        for (int k = near_; k < 2; k++) { const int i = k ? b : a, f = near_ ? a : i; if (i < 0) continue; begin_still((step_x(f) >> 6) - 8, 171, (step_x(i) >> 6) + 9, TALL); lanes(o, (int)most(0, f - 1), (int)least(31, i + 1), true); }
    }
    shown.lit = now;
}
static void playhead(const Now& o) { if (o.st->on && !o.cut) { i32 x = q(92) + ((o.st->step * 2534) >> 10); bolt(x, q(172), x, q(222), q(3), WHITE, q(1.5)); } }
static void tag(const Now& o) {
    const Look& st = *o.st; char w[6];
    { Move m(q(62), q(6), mul(sine(life.f * turn(.025)), turn(.03))); line(0, q(-8), 0, q(10), o.cut ? (unsigned)OUT : (unsigned)DIM, q(1)); shape(art::TAG, o.W);
      { Move c(0, q(15), 0, part(3.0 / 16)); shape(art::CIRCLE, o.W, HOLLOW, q(8)); }
      number(w, 0, st.set->groove + 1); text(w, 0, q(49), part(3.5), o.W, q(2.5), MIDDLE); text(art::ADJ[genfield::mod(st.g->adj, art::ADJ_N)], 0, q(62), part(1.3), o.W, q(1.3), MIDDLE); text(art::NOUN[genfield::mod(st.g->noun, art::NOUN_N)], 0, q(73), part(1.3), o.W, q(1.3), MIDDLE); }
    if (life.tell_t > 0) { life.tell_t--; text(life.small, q(12), q(116), part(1.5), life.tell_c, q(1.5)); int n = 0; while (life.big[n]) n++; text(life.big, q(12), q(137), n > 8 ? part(2) : part(2.7), life.tell_c, q(2.2)); }
    else if (!st.on) text("asleep", q(12), q(137), part(2), DIM, q(2));
}
static void dial(const Now& o) {
    const Look& st = *o.st; i32 feel = st.set->feel, cx = q(418), cy = q(66); life.needle += ((((feel - 2) * turn(.42)) - life.needle) * 38) >> 8;
    static const int16_t WOB[5] = {0, 125, 379, 726, 1150}; i32 a = life.needle - 16384 + (st.on ? mul(WOB[feel], sine(life.f * turn(.4))) + mul(turn(.05), life.env[1]) : 0);
    line(cx, cy, cx + mul(q(36), cosine(a)), cy + mul(q(36), sine(a)), o.cut ? (unsigned)OUT : (unsigned)RED); dot(cx, cy, q(3), o.W);
    if (st.nfx) { const char* t = FXW[st.fx[st.nfx - 1]]; int n = 0; while (t[n]) n++; text(t, q(470), q(137), n > 9 ? part(1.6) : part(2.4), WHITE, q(2.2), RIGHT); if (st.nfx > 1) text(FXW[st.fx[st.nfx - 2]], q(470), q(116), part(1.4), GREY, q(1.4), RIGHT); }
    if (st.held) text("hold", q(470), st.nfx ? q(155) : q(137), part(1.6), RED, q(1.8), RIGHT);
}
static void face(const Now& o) {
    const i32 x = q(-5), y = q(-34);
    if (o.cut) { dot(x, q(-31), q(1.6), WHITE); return; }
    if (life.wake < ONE / 2) { line(x - q(13), y, x - q(6), y, WHITE); line(x + q(6), y, x + q(13), y, WHITE); line(x - q(14), q(-23), x + q(14), q(-23), DIM, q(1.5)); return; }
    for (int s = -1; s < 2; s += 2) {
        i32 ex = x + s * q(9);
        if (o.spin) { Move m(ex, y, o.beat); shape(art::SPIN, WHITE, HOLLOW); }
        else if (o.half) { Move m(ex, y); const art::sub_t& u = art::SUB[art::SHAPE[art::HALFEYE].first]; for (int i = 0; i < u.n; i++) set(i, art::PT[(u.first + i) * 2], art::PT[(u.first + i) * 2 + 1]); fill(u.n, WHITE); line(q(-6), 0, q(6), 0, WHITE); }
        else if (o.st->set->feel == 4) { line(ex - q(3.5), y - q(3.5), ex + q(3.5), y + q(3.5), WHITE); line(ex + q(3.5), y - q(3.5), ex - q(3.5), y + q(3.5), WHITE); }
        else { i32 h = life.env[1] > ONE / 2 ? 0 : o.surge ? q(3.5) : q(2); if (h) line(ex, y - h, ex, y + h, WHITE, q(4)); else line(ex - q(1.2), y, ex + q(1.2), y, WHITE, q(1.5)); }
    }
    i32 amp = q(1) + mul(q(5), life.env[0]) + mul(q(4), life.env[1]); for (int i = 0; i <= 28; i++) set(i, x + q(-14) + i * 64, q(-22) + mul(mul(amp, sine(i * 1170)), sine(i * turn(.9) + life.f * turn(.5)))); stroke(29, q(1.5), WHITE);
}
static void body(const Now& o) {
    const genfield::Settings& s = *o.st->set; const unsigned W = o.W; const i32 n = s.groove, wake = life.wake, ek = life.env[0], es = life.env[1], eh = life.env[2], eg = life.env[3], sleep = ONE - wake;
    static const u8 MULT[4] = {1, 3, 5, 2}; i32 kind[4], bar[4]; for (int d = 0; d < 4; d++) { kind[d] = (i32)genfield::mod((u32)(s.take[d] + n * MULT[d]), 7); bar[d] = s.take[d] >= 14 ? 2 : s.take[d] >= 7; }
    const i32 pop = life.jolt > 0 ? life.jolt * 745 : 0;
    { Move m(q(302) + mul(q(3), ek), q(150)); { Move c(0, 0, 0, part(17.0 / 16) + mul(part(2.5 / 16), ek)); shape(art::CIRCLE, o.tone[0], HOLLOW); } { Move c(0, 0, 0, part(12.0 / 16) + mul(part(2.0 / 16), ek)); shape(art::CIRCLE, o.tone[0], HOLLOW, q(1.9)); } line(q(-13), q(13), q(-17), q(18), o.tone[0]); line(q(13), q(13), q(17), q(18), o.tone[0]); }
    { i32 dip = mul(q(2), es); Move m(q(160), q(134) + dip); shape(art::SNAREDRUM, o.tone[1]); line(q(-17), q(-2), q(17), q(-2), o.tone[1], q(1)); line(q(-9), q(6), q(-14), q(34) - dip, o.tone[1], q(1.5)); line(q(9), q(6), q(14), q(34) - dip, o.tone[1], q(1.5)); line(0, q(6), 0, q(34) - dip, o.tone[1], q(1.5)); }
    Move foot(q(240), q(168), o.lean); Move back(q(-240), q(-168));
    const i32 slump = mul(q(10), sleep), bob = mul(q(2.5), ek) + mul(slump, part(.6)), hy = q(128) + (bob >> 1);
    set(0, q(230), hy); set(1, q(226), q(150)); set(2, q(227), q(160)); stroke(3, q(2.5), W); shape(art::SHOE, W);
    { Move m(q(250) + mul(q(60), pop), hy, -mul(mul(ek, wake), turn(1)) - turn(.1)); line(0, 0, q(2), q(27), W, q(2.5)); Move b(q(2), q(29)); boot(kind[0], bar[0], o.tone[0]); }
    const i32 gx = q(318) + mul(q(4), sine(life.f * turn(.03))) + mul(q(50), pop), gy = q(66) - mul(q(16), eg) + mul(q(3), sine(life.f * turn(.05))) + mul(q(34), sleep), hx = q(286), hz = q(108) + bob + mul(q(14), sleep);
    for (int i = 0; i <= 10; i++) { i32 t = part(.1) * i, r = ONE - t; set(i, mul(mul(hx, r), r) + 2 * mul(mul(gx - q(16), t), r) + mul(mul(gx, t), t), mul(mul(hz, r), r) + 2 * mul(mul(gy + q(38), t), r) + mul(mul(gy + q(15), t), t)); } stroke(11, q(1), o.tone[3]);
    { Move m(gx, gy, mul(sine(life.f * turn(.04)), turn(.08)), ONE + mul(part(.18), eg)); ghost(kind[3], bar[3], o.tone[3], eg); }
    const i32 tk = (i32)genfield::mod((u32)n, 5);
    {
        const i32 ty = mul(bob, part(.7)); Move t(0, ty); static const u8 SH[5] = {27, 23, 17, 29, 25}; const i32 sh = o.xray ? q(20) : SH[tk] * 64;
        if (o.xray) line(q(240) - sh, q(90), q(240) + sh, q(90), W, q(2.5));
        line(q(240) - sh, q(90), q(190), q(104), W, q(2.5)); set(0, q(240) + sh, q(90)); set(1, q(280), q(104)); set(2, q(286), hz - ty); stroke(3, q(2.5), W);
        if (o.xray) { line(q(240), q(80), q(240), q(128), W, q(2.5)); for (i32 y = 86; y < 122; y += 9) for (int d = -1; d < 2; d += 2) { for (int i = 0; i <= 7; i++) { i32 u = i * 2341, r = ONE - u; if (i == 7) { u = ONE; r = 0; } set(i, q(240) + d * (2 * mul(mul(q(18), u), r) + mul(mul(q(22), u), u)), y * 64 - 2 * mul(mul(q(3), u), r) + mul(mul(q(6), u), u)); } stroke(8, q(2), W); } shape(art::HIP, W); }
        else {
            shape(art::TRUNK[tk], W, EMPTY, q(2.5)); Chance r = chance((u32)n + 5); const i32 sx = q(224) + ((r.next() * 32) >> 8), dir = r.next() > 8192 ? 1 : -1; const i32 SX[4] = {sx, sx + dir * q(5), sx - dir * q(3), sx + dir * q(2)}, SY[4] = {q(83), q(98), q(112), q(127)};
            for (int i = 0; i < 4; i++) set(i, SX[i], SY[i]);
            stroke(4, q(1.5), W);
            for (i32 y = 88; y < 126; y += 7) { i32 t3 = ((y - 83) * 17873) >> 4, i = most(0, least(2, t3 >> 14)); i32 x = SX[i]; i32 fr = (y - 83) * 1117 - i * ONE; x += mul(SX[i + 1] - SX[i], fr); line(x - q(4), (y - 1) * 64, x + q(4), (y + 1) * 64, W, q(1.5)); }
            const i32 p = sx > q(240) ? q(221) : q(247); unsigned c = o.tone[n & 3]; { Move m(p, 0); shape(art::PATCH, c, HOLLOW, q(1.5)); } line(p + q(3), q(102), p + q(3), q(106), c, q(1.5)); line(p + q(8), q(113), p + q(8), q(117), c, q(1.5));
        }
        const i32 swing = mul(least(ONE, es + (es >> 2)), wake), an = turn(-2.15) - (wake < ONE / 2 ? mul(turn(1.6), sleep) : 0) - mul(turn(1.72), swing), keep = alpha;
        for (int pass = (life.flam > part(.1) || o.flam) ? 0 : 1; pass < 2; pass++) { if (!pass) alpha = (alpha * 115) >> 8; { Move m(q(190) - mul(q(60), pop), q(104), pass ? an : an + turn(.38)); line(0, 0, q(19), 0, W, q(2.5)); Move w(q(19), 0); tool(kind[1], bar[1], o.tone[1]); } alpha = keep; }
    }
    Move head(q(240), q(78) + bob + mul(slump, part(.9)), mul(o.lean, part(1.1)) + mul(turn(.3), sleep));
    set(0, q(-5), 0); set(1, q(5), q(-2)); set(2, q(-5), q(-4)); set(3, q(5), q(-6)); stroke(4, q(1.5), W);
    shape(art::HEAD, W, EMPTY, q(2.5)); shape(art::TUBE, W, HOLLOW, q(1.5));
    for (int i = 0; i < 2; i++) { Move c(q(26), i ? q(-34) : q(-43), 0, part(2.6 / 16)); shape(art::CIRCLE, W, HOLLOW, q(9.2)); } for (int i = 0; i < 3; i++) line(q(23), q(-24) + i * q(4), q(29), q(-24) + i * q(4), W, q(1.5));
    face(o); const i32 up = mul(most(mul(eh, part(.7)), life.open), wake); life.lift = mul(q(6), up); { Move m(-mul(q(30), pop), q(-57) - mul(q(26), pop)); hat(kind[2], bar[2], o.tone[2], up); }
}
static void sparks(const Now& o) {
    const Look& st = *o.st;
    const i32 lx = mul(o.lean, part(.9204)), tx = q(240) + lx, ty = q(20) - life.lift, bx = mul(o.lean, part(.7363));   // the lean's angle to pixels at the head's height
    if (life.jolt > 0) { bolt(q(240), 0, tx, ty - q(4), q(9), WHITE, q(2.5)); bolt(q(140), q(30), tx - q(26), q(46), q(14), WHITE, q(2)); bolt(q(340), q(30), tx + q(26), q(46), q(14), WHITE, q(2)); }
    else if (o.surge) { bolt(q(149), q(30), q(206) + bx, q(42), q(11), WHITE, q(1.5)); bolt(q(331), q(30), q(274) + bx, q(42), q(11), WHITE, q(1.5)); }
    else if (st.on && life.env[1] > part(.62)) bolt(q(149), q(30), q(206) + bx, q(42), q(8), GREY, q(1.5));
    else if (st.on && life.env[0] > part(.8)) bolt(q(331), q(30), q(274) + bx, q(42), q(8), GREY, q(1.5));
    else if (!st.on && genfield::mod((u32)life.f, 150) < 7) bolt(q(149), q(30), q(331), q(30), q(10), DIM, q(1.5));
}
// `held`: the base kept what this picture showed two frames ago. Otherwise it is black. `picture`: which of the two it is.
static void paint(void* canvas, const Look& st, unsigned held = 0, unsigned picture = 0) {
    static const int16_t FADE[4] = {part(.8), part(.74), part(.72), part(.9)}; drawn = 0; life.f++;
    for (int i = 0; i < 4; i++) life.env[i] = mul(life.env[i], FADE[i]);
    life.open = mul(life.open, part(.9)); life.flam = mul(life.flam, part(.8)); { i32 to = st.on ? ONE : 0, by = ((to - life.wake) * 31) >> 8; life.wake = by ? life.wake + by : to; } if (life.jolt > 0) life.jolt--;
    Now o; u32 on = 0; for (int i = 0; i < st.nfx; i++) on |= 1u << st.fx[i];
    o.st = &st; o.cut = on >> 12 & 1; o.drop = on >> 11 & 1; o.spin = (on >> 9 & 3) != 0; o.half = on >> 8 & 1; o.xray = on >> 7 & 1; o.flam = on >> 3 & 1; o.surge = (on & 0x77) != 0; o.W = o.cut ? OUT : WHITE;
    for (int i = 0; i < 4; i++) o.tone[i] = o.cut ? (unsigned)OUT : st.set->mute[i] || (i == 0 && o.drop) ? (unsigned)DIM : INK[i];
    const i32 pos = st.pos, sixth = (i32)(genfield::third((u32)pos) >> 1); o.beat = (sixth * (on >> 10 & 1 ? 2 : 1)) << 1;    // the Repeats' eyes go round once a beat, or twice
    static const int16_t SWAY[5] = {0, turn(.02), turn(.045), turn(.085), turn(.15)}; const i32 feel = st.set->feel;
    o.lean = !st.on ? 0 : feel == 0 ? (genfield::down(pos, genfield::K_QUARTER) & 1 ? turn(.035) : turn(-.035)) : mul(sine(sixth), SWAY[feel]) + (mul(sine((sixth >> 1) + turn(1)), SWAY[feel]) >> 1);
    keep_still(o); home(); playhead(o); tag(o); dial(o);
    bool stamped = false;
    if (o.spin) { keep(true); body(o); stamped = keep(false); }
    if (stamped) { stamp(-26, 56); stamp(26, 56); stamp(0, 256); cover = (u8*)ink; }
    else {
        cover = (u8*)ink;
        if (o.spin) for (int s = -1; s < 2; s += 2) { alpha = 56; Move m(s * q(26), 0); body(o); }
        alpha = 256; body(o);
    }
    if (!o.cut) sparks(o);
    send(canvas, held, picture);
}
} // namespace creature
