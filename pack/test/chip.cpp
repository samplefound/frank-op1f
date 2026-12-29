// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The same scripted run of playing on two machines: a computer, and the Blackfin code the compiler wrote, in a
// simulator. Each prints sums of every note, every painted pixel and every saved text. They must agree, line for line.
static unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../frank.cpp"
typedef uint32_t w32;
extern "C" { extern const Op1fCard op1f_card_frank OP1F_NAMED("op1f_card_frank"); const Op1fCard op1f_card_frank = {}; }
static w32 notes_sum = 2166136261u, paint_sum = 2166136261u, text_sum = 2166136261u, ons, wrong; static u8 down_[128]; static char kept[256]; static int has;
inline void mixin(w32& h, w32 v) { h = (h ^ v) * 16777619u; }
#ifdef __bfin__
static w32 clock_() { w32 c; asm volatile("%0 = cycles;" : "=d"(c)); return c; }
static int sys(int f, w32 a, w32 b, w32 c) { static w32 v[6]; v[0] = a; v[1] = b; v[2] = c; register w32 r0 asm("R0") = (w32)v; register int p0 asm("P0") = f; asm volatile("excpt 0;" : "+d"(r0) : "a"(p0) : "memory"); return (int)r0; }
static void out(const char* s, int n) { sys(5, 1, (w32)s, (w32)n); }
#else
#include <unistd.h>
static w32 clock_() { return 0; }
static void out(const char* s, int n) { if (write(1, s, n)) {} }
#endif
static void say(const char* what, w32 v) { char b[64]; int n = 0; while (what[n]) { b[n] = what[n]; n++; } b[n++] = ' '; for (int i = 28; i >= 0; i -= 4) b[n++] = "0123456789abcdef"[v >> i & 15]; b[n++] = '\n'; out(b, n); }
extern "C" unsigned op1f_mask() { return 0; } extern "C" void op1f_unmask(unsigned) {} extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
extern "C" int op1f_note_on(const Op1fCard*, unsigned n, unsigned v, unsigned) { if (n > 127 || down_[n]) { wrong++; return 0; } down_[n] = 1; ons++; mixin(notes_sum, n * 256 + v); return 1; }
extern "C" int op1f_note_off(const Op1fCard*, unsigned n, unsigned) { if (n > 127 || !down_[n]) { wrong++; return 0; } down_[n] = 0; mixin(notes_sum, n); return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char*, char* o, unsigned) { if (!has) return OP1F_NO_FILE; int i = 0; do o[i] = kept[i]; while (kept[i++]); return i - 1; }
extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char*, const char* t) { int i = 0; do { kept[i] = t[i]; mixin(text_sum, (w32)t[i]); } while (t[i++]); has = 1; return 0; }
static unsigned rolled = 640; extern "C" int op1f_tape_now(Op1fTapeNow* t) { t->place = rolled / 64 * 64; t->blocks = rolled / 64; t->flags = OP1F_TAPE_MOVES | OP1F_TAPE_PLAYS | OP1F_TAPE_NORMAL; return 0; }
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int) { mixin(paint_sum, (w32)(x * 1000000 + y * 1000 + w * 100 + h)); for (int j = 0; j < h; j++) for (int i = j & 1; i < w; i += 3) mixin(paint_sum, p[j * stride + i]); }
static u32 fr, cnt; static void a_frame() { Op1fFrame f = {}; f.bytes = 40; f.frame = fr++; f.ms = fr * 16; f.page = &op1f_card_frank; f.canvas = &f; frank_frame(&f); }
static void a_pulse(unsigned tempo) { Op1fTick t = {}; t.bytes = 32; t.host = 1; t.count = cnt++; t.tempo = tempo; t.clock = OP1F_CLOCK_TAPE; t.pulse = genfield::mod(cnt, 48); frank_tick(&t); rolled += 230; }      // 229.7 frames a pulse at 120
static void away(unsigned pulses) { frank_run(1, OP1F_RUN_STOP); rolled += pulses * 230; cnt += pulses; frank_run(1, OP1F_RUN_ON); }
int body_() {
    frank_shown(1, OP1F_SHOWN_UP); a_frame(); frank_run(1, OP1F_RUN_ON);
    u32 r = 99; bool dn[24] = {}; w32 worst = 0, paint_most = 0, paint_all = 0, tick_most = 0, painted = 0;
    for (int i = 0; i < 400; i++) {
        r = genfield::mix32(r + 77); int k = (int)genfield::mod(r, 24);
        if (!(r >> 28 & 3)) { dn[k] = !dn[k]; Op1fKey e = {}; e.bytes = 32; e.host = 1; e.key = k; e.what = dn[k] ? OP1F_DOWN : OP1F_UP; frank_key(&e); }
        if (!(r >> 24 & 7)) { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = r >> 8 & 3; e.turn = (r & 1 ? 1 : -1) * 2048; e.shift = r >> 9 & 1; e.mine = 1; frank_input(&e); }
        if (genfield::mod(i, 37) == 36) away(r >> 20);                    // to the synth and back, the tape rolling on: where he comes in is a sum of its own
        for (int j = 0; j < 9; j++) { w32 a = clock_(); a_pulse(12000); a = clock_() - a; if (a > tick_most) tick_most = a; }
        mixin(notes_sum, (w32)song);
        w32 a = clock_(); a_frame(); a = clock_() - a; if (a > worst) worst = a;
        creature::Look look; look.set = &set; look.g = &groove; look.on = 1; look.nfx = 0; look.held = 0; look.pos = i * 9216; look.step = i * 7; int f = creature::life.f; a = clock_(); if (!(i & 7)) { creature::paint(&look, look); a = clock_() - a; paint_all += a >> 4; painted++; if (a > paint_most) paint_most = a; } creature::life.f = f;
    }
    say("notes  ", notes_sum); say("painted", paint_sum); say("saved  ", text_sum); say("hits   ", ons); say("refused", wrong);
#ifdef __bfin__
    say("cycles, a plain page, about", (w32)draw::udiv(paint_all, painted) << 4); say("cycles, a plain page, most ", paint_most); say("cycles, frame that also works out a groove, most", worst); say("cycles, a pulse, most", tick_most); sys(1, 0, 0, 0);
#endif
    return 0;
}
#ifdef __bfin__
extern "C" void go() __asm__("go"); extern "C" void go() { asm volatile("r0.l = 0; r0.h = 0; r0 = 6; syscfg = r0;"); body_(); }
#else
int main() { return body_(); }
#endif
