// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The pack on a computer: a stand-in for the base's functions, the locked screen's stills, and the pack driven as the
// unit drives it (96 pulses a quarter, 60 frames a second, keys and knobs between them).
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>
#include <map>
static unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../frank.cpp"
static uint16_t screen[224][480]; static int fails; static long painted; static bool in_tick, in_frame; static long frame_pixels, most_pixels;
static void check(bool ok, const char* what, long got = 0) { if (!ok) fails++; std::printf("%s %s (%ld)\n", ok ? "pass" : "FAIL", what, got); }
extern "C" { extern const Op1fCard op1f_card_frank OP1F_NAMED("op1f_card_frank"); const Op1fCard op1f_card_frank = {}; }
static std::set<int> on_notes; static long ons, offs, wrong; struct N { u32 count; int note, vel; }; static std::vector<N> heard; static u32 count_now; static std::string kept; static int not_now, saves;
extern "C" unsigned op1f_mask() { return 0; } extern "C" void op1f_unmask(unsigned) {} extern "C" void op1f_log(int, const char*, int, const char*, ...) {}
extern "C" int op1f_note_on(const Op1fCard*, unsigned n, unsigned v, unsigned) { if (!in_tick || n < 53 || n > 76 || !v || v > 127 || on_notes.count((int)n)) { wrong++; return 0; } on_notes.insert((int)n); ons++; heard.push_back({count_now, (int)n, (int)v}); return 1; }
extern "C" int op1f_note_off(const Op1fCard*, unsigned n, unsigned) { if (!on_notes.erase((int)n)) { wrong++; return 0; } offs++; return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
static long other_key; static void key_is(const char* k) { if (std::strcmp(k, "generate_op1f")) other_key++; }     // tapes from before the name Frank hold their groove under this
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char* k, char* out, unsigned room) { key_is(k); if (not_now) return OP1F_NOT_NOW; if (kept.empty()) return OP1F_NO_FILE; if (kept.size() >= room) return OP1F_TOO_LARGE; std::strcpy(out, kept.c_str()); return (int)kept.size(); }
extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char* k, const char* t) { key_is(k); if (not_now) return OP1F_NOT_NOW; kept = t; saves++; return 0; }
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int s, int key) { if (!in_frame || x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > 480 || y + h > 224) { wrong++; return; } for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (p[j * s + i] != key) { screen[y + j][x + i] = p[j * s + i]; painted++; } frame_pixels += w * h; }
static void save(const std::string& p) { FILE* f = std::fopen(p.c_str(), "wb"); std::fprintf(f, "P6 480 224 255\n"); for (auto& r : screen) for (uint16_t v : r) { unsigned char b[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; std::fwrite(b, 1, 3, f); } std::fclose(f); }
static u32 ms, fr; static bool visible = true; static unsigned how_shown = OP1F_SHOWN_UP | OP1F_SHOWN_OFF;
static void frame() { std::memset(screen, 0, sizeof screen); Op1fFrame f = {}; f.bytes = 40; f.frame = fr++; f.ms = ms; f.mode = 7; f.page = visible ? &op1f_card_frank : 0; f.canvas = screen; in_frame = true; frame_pixels = 0; frank_frame(&f); in_frame = false; if (frame_pixels > most_pixels) most_pixels = frame_pixels; ms += 16; }
static unsigned clock_is = OP1F_CLOCK_TAPE, at_place; static bool stands, coasts, plays_midi;     // plays_midi: the tape runs while another machine's clock leads
static bool no_tape; static double frames_in; static unsigned blocks_are;
static void tape_on(unsigned tempo) { const unsigned was = (unsigned)frames_in / 64; frames_in += 2756250.0 / tempo; blocks_are += (unsigned)frames_in / 64 - was; at_place = (unsigned)frames_in / 64 * 64; }      // as far as the tape rolls in a pulse, in its blocks of 64 frames
static bool rolling() { return !stands && (clock_is == OP1F_CLOCK_TAPE || (clock_is == OP1F_CLOCK_MIDI && plays_midi)); } extern "C" int op1f_tape_now(Op1fTapeNow* t) { if (t->bytes != 32) { wrong++; return 1; } if (no_tape) return 1; t->place = at_place; t->blocks = blocks_are; t->flags = (coasts || rolling() ? OP1F_TAPE_MOVES : 0) | (clock_is == OP1F_CLOCK_TAPE || (clock_is == OP1F_CLOCK_MIDI && plays_midi) ? OP1F_TAPE_PLAYS : 0); return 0; }
static double due; static u32 cnt, pulse_is;
static void pulses(double seconds, unsigned tempo, bool jump = false) { due += seconds * tempo / 100 / 60 * 96; while (due >= 1) { Op1fTick t = {}; t.bytes = 32; t.host = 1; t.count = count_now = cnt++; t.tempo = tempo; t.clock = clock_is; t.jumped = jump; pulse_is = jump ? 0 : (pulse_is + 1) % 48; t.pulse = pulse_is; jump = false; if (rolling() || coasts) tape_on(tempo); in_tick = true; frank_tick(&t); in_tick = false; due -= 1; } }
static void play(int frames, unsigned tempo = 9000) { for (int i = 0; i < frames; i++) { pulses(1 / 60., tempo); frame(); } }
static void key(int k, bool d) { Op1fKey e = {}; e.bytes = 32; e.host = 1; e.key = k; e.what = d ? OP1F_DOWN : OP1F_UP; e.note = 53 + k; e.velocity = d ? 100 : 0; frank_key(&e); }
static int input(unsigned what, unsigned k, int turn = 0, unsigned shift = 0, unsigned mine = 1) { Op1fInput e = {}; e.bytes = 40; e.what = what; e.key = k; e.turn = turn; e.shift = shift; e.mine = mine; return frank_input(&e); }
static void run(bool o) { in_tick = true; frank_run(1, o ? OP1F_RUN_ON : OP1F_RUN_STOP); in_tick = false; on_notes.clear(); how_shown = OP1F_SHOWN_UP | (o ? 0 : OP1F_SHOWN_OFF); frank_shown(1, how_shown); if (o) cnt = 0; }

static void still(const char* dir, const char* name, int g, int feel, int a, int b, int c, int d, double ek, double es, double eh, double eg, double open, int jolt, std::vector<int> fx, double beat, bool on = true) {
    Settings s; genfield::defaults(s); s.groove = g; s.feel = feel; int t[4] = {a, b, c, d}; for (int i = 0; i < 4; i++) s.take[i] = t[i]; static lists_t l; genfield::rebuild(groove, s, l);
    auto& L = creature::life; std::memset(&L, 0, sizeof L); double e[4] = {ek, es, eh, eg}; for (int i = 0; i < 4; i++) L.env[i] = (i32)(e[i] / .8 * 16384); L.open = (i32)(open * 16384); L.wake = on ? 16384 : 0; L.jolt = jolt; L.f = 100; L.needle = (feel - 2) * draw::turn(.42);
    creature::Look k; std::memset(&k, 0, sizeof k); k.set = &s; k.g = &groove; k.on = on; k.pos = (i32)(beat * 98304); k.step = (i32)(beat * 4 * 256) % (32 * 256); for (int f : fx) k.fx[k.nfx++] = f; k.held = fx.size() > 1; std::memset(screen, 0, sizeof screen); creature::paint(screen, k); save(std::string(dir) + "/p_" + name + ".ppm");
}
int main(int argc, char** argv) {
    if (argc > 1) { const char* D = argv[1]; in_frame = true;
        still(D, "kick", 28, 2, 0, 0, 0, 0, 1, 0, .3, 0, 0, 0, {}, 0); still(D, "snare", 28, 2, 0, 0, 0, 0, 0, 1, .4, 0, 0, 0, {}, 1); still(D, "open", 41, 3, 2, 12, 8, 17, 0, 0, 1, 1, 1, 0, {}, 2.5); still(D, "jolt", 63, 1, 0, 0, 0, 0, .5, .5, .5, 0, 0, 14, {}, 0);
        still(D, "bell", 12, 4, 5, 6, 2, 3, 1, .2, 0, 0, 0, 0, {}, 3); still(D, "flam", 87, 0, 6, 4, 3, 5, 0, .9, .5, 0, 0, 0, {3, 0}, 1); still(D, "half", 99, 2, 1, 2, 5, 4, .2, .1, .5, 0, 0, 0, {8}, 1.5); still(D, "drop", 51, 2, 3, 1, 6, 6, 0, .3, .5, 0, 0, 0, {11}, 1);
        still(D, "strip", 41, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {7}, 2.2); still(D, "repeat", 41, 4, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, {9}, 5.3); still(D, "cut", 41, 4, 0, 9, 0, 0, 0, 0, 0, 0, 0, 0, {12}, 6.1); still(D, "asleep", 28, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {}, 0, false);
        std::memset(&creature::life, 0, sizeof creature::life); std::memset(&groove, 0, sizeof groove); std::memset(&player, 0, sizeof player);
        for (int g = 0; g < 100; g++) for (int t = 0; t < 21; t++) { Settings s; genfield::defaults(s); s.groove = g; s.feel = t % 5; for (int i = 0; i < 4; i++) s.take[i] = t; groove.index = g; creature::Look k; std::memset(&k, 0, sizeof k); k.set = &s; k.g = &groove; k.on = 1; k.pos = g * 9999; k.nfx = 1; k.fx[0] = t % 13; creature::life.jolt = t; creature::paint(screen, k); }
        std::memset(&creature::life, 0, sizeof creature::life); std::memset(&groove, 0, sizeof groove); in_frame = false; }
    frank_shown(1, how_shown); frame(); check(set.groove == 28 && set.feel == 2, "opens on groove 29, Loose", set.groove + 1);
    play(0); for (int i = 0; i < 30; i++) frame(); check(ons == 0, "silent while the sequencer is off", ons);
    { const struct { int pad, note; } stock[8] = {{4, 53}, {0, 57}, {5, 55}, {8, 59}, {6, 54}, {2, 54}, {7, 56}, {11, 62}}; int said = 0, right = 0; for (int p = 0; p < 16; p++) said += PAD_KEY[p] >= 0; for (auto& s : stock) right += NOTE_OF_KEY + PAD_KEY[s.pad] == s.note; check(said == 8 && right == 8, "every drum is on its key of a stock kit", right); }
    // two hats at once are one hit, the louder; and one key alone is itself
    { frank_run(1, OP1F_RUN_ON); in_tick = 1; size_t from = heard.size(); long a = ons, w = wrong; Play p; p(0, 6, 90); p(0, 2, 40); p(0, 4, 70); strike(5); bool ok = heard.size() == from + 2 && heard[from].note == 53 && heard[from].vel == 70 && heard[from + 1].note == 54 && heard[from + 1].vel == 90; p(0, 2, 33); strike(9); ok &= heard.back().note == 54 && heard.back().vel == 33 && wrong == w; end_key(0); end_key(1); in_tick = 0; check(ok, "a pedal and a closed hat at once are the louder one", ons - a); heard.clear(); ons = offs = 0; seen.head = seen.tail; }
    run(true); play(60 * 6); check(ons > 20, "plays when switched on", ons); check(wrong == 0, "no note refused, doubled or out of range", wrong); check(ons - offs <= 4, "every hit is let go", ons - offs);
    // the same hits, pulse for pulse, as the engine gives alone
    { auto P = new Player(); std::memset(P, 0, sizeof *P); static lists_t l; static Groove G; genfield::init(G); genfield::rebuild(G, set, l); P->use(&l); std::vector<N> want; const u32 from_ = ((u32)(song >> 10) + 768 * 9 - cnt) % 768; check(from_ < 2, "switched on as the tape begins, he is at its top", (long)from_); for (u32 c = 0; c < cnt; c++) { std::map<int, int> pulse; i32 p = (i32)((c + from_) % 768) * 1024; P->run(true, p, p + 1024, 9000, 0, 0, [&](i32, int pad, int v) { pulse[pad == 4 ? 53 : pad == 0 ? 57 : pad == 5 ? 55 : pad == 8 ? 59 : pad == 6 || pad == 2 ? 54 : pad == 7 ? 56 : pad == 11 ? 62 : 0] = std::max(pulse[pad == 4 ? 53 : pad == 0 ? 57 : pad == 5 ? 55 : pad == 8 ? 59 : pad == 6 || pad == 2 ? 54 : pad == 7 ? 56 : pad == 11 ? 62 : 0], v); }); for (auto& h : pulse) want.push_back({c, h.first, h.second}); } bool ok = want.size() == heard.size(); for (size_t i = 0; ok && i < want.size(); i++) ok = want[i].count == heard[i].count && want[i].note == heard[i].note && want[i].vel == heard[i].vel; check(ok, "the notes are the engine's, pulse for pulse", (long)want.size()); }
    long a = ons; key(23, true); play(40); a = ons; play(60); check(ons == a, "Cut held on the last white key is silent", ons - a); check(on_notes.empty(), "with every note let go", (long)on_notes.size()); check(now_playing.nfx == 1 && now_playing.fx[0] == 12, "and the page is told so", now_playing.nfx); key(23, false); play(60); check(ons > a, "and let go it plays on", ons - a);
    { std::set<int> d; int hold = 0; for (int k = 0; k < 24; k++) { int x = KEY_DOES[k]; d.insert(x); if (x == -2) hold++; } check(d.size() == 24 && hold == 1, "24 keys, 24 different jobs", (long)d.size()); const int white[14] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23}; bool ok = true; for (int i = 0; i < 14; i++) ok &= KEY_DOES[white[i]] == (i ? i - 1 : -2); check(ok, "Hold and the punch-ins on the white keys, in the mockup's order"); }
    key(8, true); key(8, false); play(4); check(set.feel == 3, "a black key sets Feel", set.feel); key(22, true); key(22, false); play(4); check(set.groove == 38, "plus ten", set.groove + 1); int g0 = set.groove; key(17, true); key(17, false); play(4); check(set.groove != g0 && set.groove >= 0 && set.groove < 100, "Jolt picks another", set.groove + 1);
    check(input(OP1F_TURN, 1, 3 * 1024) == 1 && input(OP1F_TURN, 1, -1024) == 1, "a knob's turn is taken"); play(2); check(set.take[1] == 2, "three up and one down is Take 2", set.take[1]); input(OP1F_TURN, 2, -1024, 1); play(2); check(set.dens[2] == 2, "Shift turns Density", set.dens[2]); input(OP1F_DOWN, 54); play(2); check(set.mute[0] == 1, "a press mutes", set.mute[0]); check(input(OP1F_TURN, 0, 1024, 0, 0) == 0, "off its page the knobs are the unit's");
    { std::string k = kept; check(!k.empty(), "the tape has the settings", (long)k.size()); std::printf("     %s\n", k.c_str()); Settings s = set; kept.clear(); frank_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE); play(2); check(set.groove == 28 && !set.mute[0], "a new tape starts clean", set.groove + 1); kept = k; not_now = 1; frank_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED); play(3); check(kept == k, "nothing is written over a tape still loading"); not_now = 0; play(3); check(!std::memcmp(&s, &set, sizeof s), "going back to the first tape brings its settings back", set.groove + 1); for (const char* bad : {"{}", "[1,2]", "{\"g\":100,\"s\":[2,0,0,0,0,3,3,3,3,0,0,0,0]}", "{\"g\":5,\"s\":[2,0,0,0,0,3,3,3,3,0,0,0,7]}", "{\"g\":-5}", "{\"g\":99999999999999}"}) { kept = bad; Settings q = set; frank_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED); play(2); if (std::memcmp(&q, &set, sizeof q)) { check(false, "a spoiled value is left alone"); } } check(true, "six spoiled values are left alone"); }
    run(false); play(0); a = ons; for (int i = 0; i < 20; i++) frame(); check(ons == a && !is_on, "off is off"); run(true); play(180); check(ons > a && wrong == 0, "and on again plays, with nothing refused", wrong);
    // play and stop: the clock ticks on with the tape still, and Frank must not
    kept.clear(); frank_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE); play(2); input(OP1F_DOWN, 54); play(2); input(OP1F_DOWN, 54);
    clock_is = OP1F_CLOCK_OWN; run(true); a = ons; play(300); check(ons == a && !creature::life.wake, "switched on with the tape still: silent, and asleep", ons - a);
    size_t top = heard.size(); u32 from = cnt; clock_is = OP1F_CLOCK_TAPE; pulses(1 / 60., 9000, true); play(200); check(heard.size() > top && rolls && creature::life.wake > 0, "play starts it", ons - a);
    std::vector<N> one(heard.begin() + (long)top, heard.end()); for (N& n : one) n.count -= from;
    key(2, true); play(20); clock_is = OP1F_CLOCK_OWN; pulses(1 / 60., 9000); check(on_notes.empty() && !rolls && !now_playing.nfx, "stop ends it, with every note let go", (long)on_notes.size()); a = ons; key(2, false); key(4, true); play(300); key(4, false); check(ons == a, "and it stays stopped", ons - a);
    for (int late = 0; late < 12; late += 3) {              // the clock set back with the start, and some pulses after it
        play(37); top = heard.size(); clock_is = OP1F_CLOCK_TAPE; due = late; pulses(0, 9000, late == 0); from = cnt; due = 1; pulses(0, 9000, true); play(200);
        std::vector<N> two; for (size_t i = top; i < heard.size(); i++) two.push_back({heard[i].count - from, heard[i].note, heard[i].vel});
        bool same = two.size() > 5; long kicks = 0; for (size_t i = 0; i < two.size() && i < one.size(); i++) { same &= two[i].note == one[i].note && two[i].vel == one[i].vel; if ((int)two[i].count >= late) same &= two[i].count == one[i].count; } for (N& n : two) kicks += (int)n.count < 12;
        long first = 0; for (N& n : one) first += n.count < 12; check(same && first && kicks == first, "play again: the same beat from its top, nothing struck twice", late); clock_is = OP1F_CLOCK_OWN; play(5);
    }
    // a recording with a count-in: the unit says the tape plays, but it stands for a bar; the take must hold the groove from its top
    for (int seen_late = 0; seen_late < 9; seen_late += 2) {
        play(20); a = ons; long struck_before = (long)seen.tail; stands = true; clock_is = OP1F_CLOCK_TAPE; due = 1; pulses(0, 9000, true); for (int i = 1; i < 384 + seen_late; i++) { due = 1; pulses(0, 9000); if (!(i % 5)) frame(); }
        check(ons == a && !rolls && struck_before == (long)seen.tail, "silent while a recording counts in", ons - a);
        stands = false; top = heard.size(); from = cnt; due = 0; play(200); bool same = heard.size() > top + 5; for (size_t i = top; i < heard.size() && i - top < one.size(); i++) { u32 c = heard[i].count - from; same &= heard[i].note == one[i - top].note && heard[i].vel == one[i - top].vel && c == one[i - top].count; }
        check(same && waited >= 384, "and the take has the groove from its top, on the tape's beat wherever the clock is", seen_late); clock_is = OP1F_CLOCK_OWN; play(5);
    }
    // the same with the unit's own word for it, whatever the tape's place does; and where that word comes some pulses late
    for (int l = 0; l < 30; l += 29) { play(20); clock_is = OP1F_CLOCK_TAPE; due = 1; pulses(0, 9000, true); for (int i = 1; i < l; i++) { due = 1; pulses(0, 9000); } counts_in = 1; due = 1; pulses(0, 9000); a = ons; for (int i = (l ? l : 1) + 2; i <= 384; i++) { due = 1; pulses(0, 9000); if (!(i % 5)) frame(); }
        check(ons == a && !rolls && on_notes.empty(), "silent while the unit says it counts in, its place moving or not", l); counts_in = 0; top = heard.size(); from = cnt; due = 0; play(200); bool same = heard.size() > top + 5; for (size_t i = top; i < heard.size() && i - top < one.size(); i++) same &= heard[i].note == one[i - top].note && heard[i].count - from == one[i - top].count; check(same, "then the groove from its top", l); clock_is = OP1F_CLOCK_OWN; play(5); }
    coasts = true; play(3); coasts = false; stands = true; a = ons; clock_is = OP1F_CLOCK_TAPE; play(30); check(ons == a, "a tape still running out before the count is not taken for playing", ons - a); stands = false; clock_is = OP1F_CLOCK_OWN; play(5);
    clock_is = OP1F_CLOCK_MIDI; play(2); a = ons; play(300); check(ons == a && !rolls, "with another machine's clock and the tape still, silent", ons - a); plays_midi = true; play(300); check(ons > a && rolls, "and with the tape running it plays", ons - a); clock_is = OP1F_CLOCK_OWN; play(2); plays_midi = false; clock_is = OP1F_CLOCK_TAPE; play(5);
    u32 r = 4242; auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (int)(r % (u32)n); }; bool dn[24] = {}; int stops = 0;
    for (int i = 0; i < 60 * 600; i++) { if (!rnd(9)) { int k = rnd(24); dn[k] = !dn[k]; key(k, dn[k]); } if (!rnd(15)) input(OP1F_TURN, (unsigned)rnd(4), (rnd(7) - 3) * 1024, (unsigned)rnd(2)); if (!rnd(90)) input(OP1F_DOWN, 54 + (unsigned)rnd(4)); if (!rnd(700)) { run(false); for (int j = 0; j < 9; j++) frame(); run(true); stops++; } if (!rnd(300)) clock_is = (unsigned)rnd(2); if (!rnd(400)) { kept.clear(); frank_changed(OP1F_KEEP_TAPE, 0, rnd(2) ? OP1F_KEPT_MADE : OP1F_KEPT_LOADED); } pulses(1 / 60., 4000 + (unsigned)rnd(16000), !rnd(300)); visible = rnd(5) != 0; if (i % 3 == 0 || !visible) frame(); }
    check(other_key == 0, "tapes from before the name Frank are still read", other_key);
    check(wrong == 0, "ten minutes of random playing: nothing refused, doubled or off the screen", wrong); std::printf("     %ld hits, %d stops, %d saves, the busiest frame covers %ld pixels\n", ons, stops, saves, most_pixels);
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails); return fails != 0;
}
