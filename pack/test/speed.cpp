// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// How long a page takes on a simulated Blackfin, sending it to the display included: the average of 32 frames, in cycles.
// The unit runs at about 400 MHz, and its sound takes a fifth of that when idle and two fifths or more while playing.
static unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../frank.cpp"
typedef uint32_t w32;
extern "C" { extern const Op1fCard op1f_card_frank OP1F_NAMED("op1f_card_frank"); const Op1fCard op1f_card_frank = {}; }
static w32 clock_() { w32 c; asm volatile("%0 = cycles;" : "=d"(c)); return c; }
static int sys(int f, w32 a, w32 b, w32 c) { static w32 v[6]; v[0] = a; v[1] = b; v[2] = c; register w32 r0 asm("R0") = (w32)v; register int p0 asm("P0") = f; asm volatile("excpt 0;" : "+d"(r0) : "a"(p0) : "memory"); return (int)r0; }
static void say(const char* what, w32 v) { char b[64]; int n = 0; while (what[n]) { b[n] = what[n]; n++; } b[n++] = ' '; for (int i = 28; i >= 0; i -= 4) b[n++] = "0123456789abcdef"[v >> i & 15]; b[n++] = '\n'; sys(5, 1, (w32)b, (w32)n); }
extern "C" unsigned op1f_mask() { return 0; } extern "C" void op1f_unmask(unsigned) {} extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
extern "C" int op1f_note_on(const Op1fCard*, unsigned, unsigned, unsigned) { return 1; } extern "C" int op1f_note_off(const Op1fCard*, unsigned, unsigned) { return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; } extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char*, char*, unsigned) { return OP1F_NO_FILE; } extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char*, const char*) { return 0; }
static volatile unsigned short picture[480 * 256];              // columns from the right, 256 apart, as the base writes them
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int key) {
    for (int c = 0; c < w; c++) { volatile unsigned short* to = picture + ((u32)(479 - (x + c)) << 8) + y; const unsigned short* from = p + c; for (int r = 0; r < h; r++) { unsigned short v = from[r * stride]; if ((int)v != key) to[r] = v; } }
}
static void one(const char* name, bool on, int fx) {
    creature::Look k; k.set = &set; k.g = &groove; k.on = on; k.held = k.nfx = 0; if (fx >= 0) k.fx[k.nfx++] = fx;
    w32 all = 0;
    for (int i = 0; i < 40; i++) {
        k.pos = i * 9216; k.step = i * 100; creature::life.wake = on ? 16384 : 0; if (on && !genfield::mod((u32)i, 10)) creature::hit(i & 2 ? 5 : 4, 100, false);
        w32 a = clock_(); creature::paint(&k, k, i > 1, (unsigned)i & 1); a = clock_() - a; if (i > 7) all += a;
    }
    say(name, all >> 5);
}
extern "C" void go() __asm__("go");
extern "C" void go() {
    asm volatile("r0.l = 0; r0.h = 0; r0 = 6; syscfg = r0;");
    Op1fFrame f = {}; f.bytes = 40; frank_frame(&f);
    one("cycles, a page playing", true, -1); one("cycles, a page asleep", false, -1); one("cycles, a page with a Repeat", true, 9); sys(1, 0, 0, 0);
}
