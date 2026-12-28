// The cases and the hashing of Found OS's tests/found_generate.cpp, copied unchanged from it.
#pragma once
// ---- the cases, as tools/generate_fixture.c has them ----
enum { ACT_END = -9, ACT_STOP = -1, ACT_JUMP = -2, ACT_LISTS = -3 };
struct act_t { double c; int pad, down; double to; };   // c: on the clock, in quarter notes
struct script_t { const char* name; act_t a[32]; };
#define D(c, p) {c, p, 1, 0}
#define U(c, p) {c, p, 0, 0}
#define STOP(c) {c, ACT_STOP, 0, 0}
#define JUMP(c, to) {c, ACT_JUMP, 0, to}
#define LISTS(c) {c, ACT_LISTS, 0, 0}
#define END {0, ACT_END, 0, 0}
const script_t SCRIPTS[] = {
    {"A01 Hold alone", {D(1.1, 0), U(5.6, 0), END}},
    {"A02 Drop held", {D(1.1, 1), U(5.6, 1), END}},
    {"A03 Cut held", {D(1.1, 2), U(5.6, 2), END}},
    {"A04 free", {D(1.1, 3), U(5.6, 3), END}},
    {"A05 Half-time held", {D(1.1, 4), U(5.6, 4), END}},
    {"A06 Repeat 1/4 held", {D(1.1, 5), U(5.6, 5), END}},
    {"A07 Repeat 1/8 held", {D(1.1, 6), U(5.6, 6), END}},
    {"A08 free", {D(1.1, 7), U(5.6, 7), END}},
    {"A09 Fill held", {D(1.1, 8), U(5.6, 8), END}},
    {"A10 Fill, no hats, held", {D(1.1, 9), U(5.6, 9), END}},
    {"A11 Fill, hats, held", {D(1.1, 10), U(5.6, 10), END}},
    {"A12 Strip held", {D(1.1, 11), U(5.6, 11), END}},
    {"A13 Roll held", {D(1.1, 12), U(5.6, 12), END}},
    {"A14 Roll speeding up, held", {D(1.1, 13), U(5.6, 13), END}},
    {"A15 Roll, kick, held", {D(1.1, 14), U(5.6, 14), END}},
    {"A16 Flam held", {D(1.1, 15), U(5.6, 15), END}},
    {"taps shorter than a 16th", {D(2.05, 8), U(2.1, 8), D(4.0, 12), U(4.0, 12), END}},
    {"Repeat 1/4 off the beat", {D(1.3, 5), U(5.2, 5), END}},
    {"Repeat 1/8 off the beat", {D(2.6, 6), U(4.9, 6), END}},
    {"held across the loop point", {D(6.0, 13), D(6.5, 8), U(9.5, 8), U(11.0, 13), END}},
    {"Repeat across the loop point, then Half-time", {D(7.4, 5), U(10.2, 5), D(12.0, 4), U(14.0, 4), END}},
    {"Hold latches, the pad again unlatches",
     {D(1.0, 0), D(1.5, 8), U(2.0, 8), U(2.5, 0), D(5.0, 8), U(5.5, 8), D(9.0, 14), U(10.0, 14), END}},
    {"Hold let go first still latches",
     {D(0.5, 0), D(0.75, 12), U(1.0, 0), U(1.25, 12), D(2.0, 11), U(3.0, 11), D(4.0, 0), U(4.5, 0), D(6.0, 12), U(6.5, 12), END}},
    {"Hold alone clears every latch, across the loop point",
     {D(0.25, 0), D(0.5, 10), U(0.75, 10), D(1.0, 15), U(1.25, 15), U(1.5, 0), D(9.0, 0), U(9.1, 0), END}},
    {"unlatched while Hold is down",
     {D(1.0, 0), D(1.2, 4), U(1.4, 4), D(2.0, 4), U(2.3, 4), U(3.0, 0), D(4.0, 4), U(4.6, 4), END}},
    {"Roll with a Fill", {D(1.0, 8), D(2.0, 12), D(3.0, 14), U(4.0, 12), U(5.0, 14), U(6.0, 8), END}},
    {"Fill then Strip, the newest wins",
     {D(1.0, 8), D(2.0, 11), U(4.0, 11), D(4.5, 4), D(5.0, 9), U(5.5, 4), U(6.0, 9), U(7.0, 8), END}},
    {"Strip then Fill, then a Repeat", {D(1.0, 11), D(2.0, 8), U(3.0, 8), D(3.5, 6), U(4.5, 6), U(7.0, 11), END}},
    {"Drop and Cut over the others",
     {D(1.0, 8), D(1.5, 14), D(2.0, 1), U(3.0, 1), D(4.0, 2), D(4.5, 15), U(5.0, 2), U(6.0, 14), U(6.5, 15), U(7.0, 8), END}},
    {"Flam over a Roll, held long", {D(0.0, 15), D(3.0, 12), U(5.0, 12), U(15.0, 15), END}},
    {"every effect at once",
     {D(1.0, 4), D(1.1, 5), D(1.2, 6), D(1.3, 8), D(1.4, 9), D(1.5, 10), D(1.6, 11), D(1.7, 12), D(1.8, 13), D(1.9, 14),
      D(2.0, 15), D(3.0, 1), U(3.5, 1), D(5.0, 2), U(5.25, 2), U(6.0, 15), U(6.1, 14), U(6.2, 13), U(6.3, 12), U(6.4, 11),
      U(6.5, 10), U(6.6, 9), U(6.7, 8), U(6.8, 6), U(6.9, 5), U(7.0, 4), END}},
    // the transport: through run() only; the 32nd by 32nd cases leave these actions out
    {"a stop with Fill held", {D(1.0, 8), STOP(3.0), U(4.0, 8), D(5.0, 12), U(6.0, 12), END}},
    {"a relocation with a Repeat held", {D(1.3, 5), JUMP(2.5, 6.0), U(4.0, 5), D(5.0, 8), U(6.0, 8), END}},
    {"new lists while playing", {D(1.0, 8), LISTS(2.0), U(5.0, 8), LISTS(6.0), D(9.0, 12), U(10.0, 12), END}},
    {"Hold through a stop", {D(1.0, 0), D(1.5, 8), U(2.0, 8), STOP(3.0), U(4.0, 0), D(5.0, 8), U(5.5, 8), END}},
};
constexpr int NSCRIPT = int(sizeof SCRIPTS / sizeof SCRIPTS[0]);
const int PUNCH_GROOVE[4] = {0, 1, 2, 4};   // hip hop, notebook, funk, soul

Settings plain(int groove, int stop) {
    Settings s;
    s.groove = groove;
    s.stop = stop;
    return s;
}
Settings lists_case(int n, int k) {
    Settings s = plain(n, 4 - n % 5);
    if (k) {
        s.stop = n % 5;
        for (int d = 0; d < NDRUM; d++) {
            static const int tm[NDRUM] = {1, 7, 13, 17}, dm[NDRUM] = {0, 3, 5, 1};
            s.take[d] = (n * tm[d]) % TAKES;
            s.dens[d] = (n + dm[d]) % NDENS;
            s.mute[d] = (n >> (d + 2)) & 1;
        }
    }
    return s;
}
Settings punch_case(int i) {   // i: 0 .. 71, groove, Feel, mute
    Settings s = plain(PUNCH_GROOVE[i % 4], (i / 4) % 3 * 2);
    int m = (i / 12) % 3;
    if (m) s.mute[m == 1 ? 1 : 0] = 1;   // the snare, or the kick
    return s;
}
double punch_tempo(int i) { return i / 36 ? 120.0 : 90.0; }
Settings alt_lists(Settings s) {   // what "new lists" changes to
    s.take[0] = 5;
    s.dens[2] = 6;
    return s;
}

void hash_events(u64& h, const events_t& e) {
    fnv(h, &e.n, sizeof e.n);
    for (int i = 0; i < e.n; i++) { fnvt(h, e.ev[i].ppq); fnv1(h, e.ev[i].pad); fnv1(h, e.ev[i].note); fnv1(h, e.ev[i].vel); }
}
void hash_lists(u64& h, const lists_t& l) {
    for (const auto& s : l.v) {
        fnv(h, s.first, sizeof s.first);
        for (int i = 0; i < s.first[SLOTS]; i++) { fnvt(h, s.ev[i].d); fnv1(h, s.ev[i].pad); fnv1(h, s.ev[i].note); fnv1(h, s.ev[i].vel); }
    }
    fnv(h, l.silent, sizeof l.silent);
}
void hash_hits(u64& h, const hit_t* out, int n) {
    fnv(h, &n, sizeof n);
    for (int i = 0; i < n; i++) { fnvt(h, out[i].t); fnv1(h, out[i].pad); fnv1(h, out[i].note); fnv1(h, out[i].vel); }
}

// The 32nd by 32nd cases: fx_down, fx_up and slot_hits, every 32nd of two loops. An action lands before the first 32nd
// past it; the loop point is a jump from 8 to 0, as run() makes it.
void punch_direct(Player& p, const script_t& sc, double tempo, u64& h) {
    p.start_at(0);
    int a = 0;
    for (int i = 0; i < 2 * SLOTS; i++) {
        double c = i * SLOT;
        for (; sc.a[a].pad != ACT_END && sc.a[a].c < c; a++) {
            const act_t& x = sc.a[a];
            if (x.pad < 0) continue;
            if (x.down) p.fx_down(PAD_FX[x.pad], x.c - p.clock_offset());
            else p.fx_up(PAD_FX[x.pad], x.c - p.clock_offset());
        }
        if (i == SLOTS) p.jump(8.0, 0.0);
        hit_t out[MAX_SLOT_HITS];
        int n = p.slot_hits(c - p.clock_offset(), tempo, out);
        hash_hits(h, out, n);
    }
}

// Through run(): blocks of `frames` at `tempo` and 44100 Hz, the sequence looping at 8, the pads at their frames'
// positions as the plugin reckons them. Every hit it plays is hashed, its time, note and velocity.
void punch_run(Groove& g, lists_t lists[2], const script_t& sc, Settings s, double tempo, int frames, u64& h) {
    auto p = std::make_unique<Player>();
    p->use(&lists[0]);
    double rate = tempo / 60.0 / double(44100.0f), pos = 0, clock = 0;
    int a = 0, alt = 0;
    while (clock < 16.0) {
        double cs = clock, ce = clock + frames * rate;
        bool play = true;
        int delta[32], pad[32], down[32], nin = 0;
        for (; sc.a[a].pad != ACT_END && sc.a[a].c < ce; a++) {
            const act_t& x = sc.a[a];
            if (x.pad == ACT_STOP) play = false;
            else if (x.pad == ACT_JUMP) pos = x.to;
            else if (x.pad == ACT_LISTS) { alt = !alt; rebuild(g, alt ? alt_lists(s) : s, lists[alt]); p->use(&lists[alt]); }
            else {
                int d = int((x.c - cs) / rate);
                if (d < 0) d = 0;
                if (d > frames - 1) d = frames - 1;
                delta[nin] = d; pad[nin] = x.pad; down[nin] = x.down; nin++;
            }
        }
        double start = pos, end = start + frames * rate;
        PadEvent in[32];
        for (int k = 0; k < nin; k++) in[k] = PadEvent{start + delta[k] * rate, pad[k], down[k] != 0};
        p->run(play, start, end, tempo, in, nin, [&](double t, uint8_t, uint8_t note, uint8_t vel) {
            fnvt(h, t); fnv1(h, note); fnv1(h, vel);
        });
        if (!play) pos = 0;
        else { pos += frames * rate; if (pos >= 8.0) pos -= 8.0; }
        clock = ce;
    }
}

