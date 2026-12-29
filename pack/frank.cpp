// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Frank, for the OP-1 Field: an open-field pack. A sequencer for the drum, in the unit's own list. It changes no
// place of the firmware. Everything goes through the base's interface but one byte it reads, COUNTS_IN.
//
// The threads. tick comes on the sequencer's thread, key on any (the audio thread among them), input on the key
// thread, frame on the display's. key and input only note what happened. frame changes the settings, works the groove
// out into the list nobody is playing from, and offers it; tick takes the offer at its next pulse and plays. What two
// of them share is one word, or is read and written between op1f_mask and op1f_unmask.
#include "build_r6e_card.h"
#include "creature.h"
using genfield::Settings; using genfield::Player; using genfield::lists_t; using genfield::Groove; using genfield::PadEvent;

extern "C" const Op1fCard op1f_card_frank OP1F_NAMED("op1f_card_frank");
extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now") __attribute__((weak));     // from base 71 on
#ifndef COUNTS_IN                                           // the checks on a computer bring their own
#define COUNTS_IN (*(const volatile unsigned char*)0x84c680d4u)     // not 0 while a recording counts in, on OS 1.7.3: the base reads it too, and hands it to no pack
#endif
static const char LOG_FILE[] = "op1f/frank.cpp", KEPT[] = "generate_op1f";     // from before the name Frank: tapes already hold their groove under it, so it never changes
enum { DRUM_HOST = 1, NOTE_OF_KEY = 53, GATE = 12, LATE = 12, RING = 32, KEYS = 24, FIRST_GROOVE = 28, FIRST_FEEL = 2 };

// The 24 keys, F to E: the white ones are Hold and the 13 punch-ins, the black ones Feel's five stops and the groove.
enum { FEEL0 = 32, BACK10 = 40, BACK1, JOLT, ON1, ON10 };
static const signed char KEY_DOES[KEYS] = {-2, FEEL0, 0, FEEL0 + 1, 1, FEEL0 + 2, 2, 3, FEEL0 + 3, 4, FEEL0 + 4, 5, 6, BACK10, 7, BACK1, 8, JOLT, 9, 10, ON1, 11, ON10, 12};
// Where each of the engine's pads sits on the Field's own kits, measured on 20 of them: kick F, closed hat F#, snare G, open
// hat G#. In 15 those four repeat up the keys, so the ghosts take the second kick and snare, A and B, and the ride takes D,
// a hat there and a cymbal in the other 5. The pedal hat plays the closed hat's key.
static const signed char PAD_KEY[16] = {4, -1, 1, -1, 0, 2, 1, 3, 6, -1, -1, 9, -1, -1, -1, -1};

static Settings set;                                        // frame's
static Groove groove;                                       // frame's
static lists_t lists[2];
static lists_t* volatile offered;                           // frame offers it, tick takes it
static Player player;                                       // tick's and run's
static struct { volatile u32 head, tail; struct { signed char k; u8 down; } e[RING]; } punches;      // key to tick
static struct { volatile u32 head, tail; u8 e[RING]; } orders;                                         // key to frame
static struct { volatile u32 head, tail; struct { u8 pad, vel; } e[RING]; } seen;               // tick to frame
static struct { i32 pos, clock, fx[13], nfx, held; } now_playing;                                     // tick to frame, masked
static u8 sounding[KEYS], struck[KEYS]; static u32 ends[KEYS];      // tick's
static volatile u32 is_on, shown_how, turned[4], shifted[4], clicks[4];
static volatile u32 told_load, told_made, refused, fresh;
static i32 song;                                            // tick's: where in the two bars
static u32 mute_for;                                        // tick's: pulses already heard, after a clock set back late
static u32 tape_at, tape_coasts, tape_went, waits, tape_moved;                     // tick's: the tape's place a pulse ago, whether it was still running out, how far it went since, and the pulses waited for it to move
static u32 joins, tape_blocks, tape_said, tape_plays;       // tick's: switched on since he last played; the blocks the tape has rolled, whether the base says, and whether it plays
// Where the groove stood when the tape had rolled so many blocks, so that he can tell where it stands now. frame notes
// it while the tape stands, whether he is on or not, and tick at each pulse he plays. Masked.
enum { UNKNOWN, STOOD, COUNTED, PLAYED };                   // STOOD: at its top, for the next play. COUNTED: the same, in a count-in
static struct { u32 how, blocks, song, pulse; } mark;
static u32 last_tempo, other_tempo;                         // tick's: the tempo at the last pulse that reached him, and whether it had changed when he was switched on
static volatile u32 rolls, starts, began_at, waited, went, late_by, joined;       // tick to frame: playing now; how often it began, on which pulse after how many waited and how far into the tape, how late the clock was set back, and where in the two bars he joined a tape already rolling, plus 1
static struct { u32 started, stood, turned[4], shifted[4], clicks[4], keeps, load_waits, dirty, was_on, dice, starts; char text[128]; char held[128]; } mine_;

// ---- the sequencer ----
static void end_key(int key) { if (sounding[key]) { sounding[key] = 0; op1f_note_off(&op1f_card_frank, (unsigned)(NOTE_OF_KEY + key), 0); } }

extern "C" void frank_run(unsigned host, unsigned how) OP1F_NAMED("frank_run");
extern "C" void frank_run(unsigned host, unsigned how) {
    if (host != (unsigned)DRUM_HOST) return;
    // It comes on another thread than tick, and may come while tick is halfway: so it only says so, and tick begins
    // afresh at its next pulse. The base ends the notes left sounding.
    u32 was = op1f_mask();
    fresh = 1; is_on = how == (unsigned)OP1F_RUN_ON;
    now_playing.nfx = now_playing.held = now_playing.pos = now_playing.clock = 0;
    op1f_unmask(was);
}

// A pulse's hits are gathered first, then played: where two land on one key at once, the louder is the one heard.
struct Play {
    void operator()(i32, int pad, int vel) const {
        int key = PAD_KEY[pad & 15];
        if (key < 0) return;
        if (vel > struck[key]) struck[key] = (u8)vel;
        u32 t = seen.tail; if (t - seen.head < (u32)RING) { seen.e[t & (RING - 1)].pad = (u8)pad; seen.e[t & (RING - 1)].vel = (u8)vel; seen.tail = t + 1; }
    }
};
static void strike(u32 count) {
    for (int key = 0; key < KEYS; key++) {
        unsigned vel = struck[key]; if (!vel) continue;
        struck[key] = 0; end_key(key);
        if (op1f_note_on(&op1f_card_frank, (unsigned)(NOTE_OF_KEY + key), vel, 0)) { sounding[key] = 1; ends[key] = count + GATE; } else refused = refused + 1;
    }
}

// Whether the tape's place changed since the pulse before. The unit says the tape plays while a recording still counts
// in, but the tape stands until the count is over. A base too old to say where the tape is counts as moving.
static void read_tape(bool leads) {
    Op1fTapeNow t; t.bytes = sizeof t;
    tape_said = &op1f_tape_now && !op1f_tape_now(&t);
    if (!tape_said) { tape_moved = 1; tape_plays = 1; tape_went = 0; return; }
    const bool speeds = (t.flags & (u32)OP1F_TAPE_MOVES) != 0; tape_plays = (t.flags & (u32)OP1F_TAPE_PLAYS) != 0; tape_blocks = t.blocks;
    tape_moved = t.place != tape_at && speeds && !(leads && tape_coasts);
    tape_went = t.place - tape_at;
    tape_at = t.place; tape_coasts = !leads && speeds;
}
// The pulses in so many blocks of the tape: blocks * 64 * tempo / 2756250, with 64 frames to a block, 44,100 of them a
// second, 96 pulses to the quarter and a tempo in hundredths. Done a bit at a time: the product is longer than a word.
static u32 pulses_in(u32 blocks, u32 tempo) {
    enum { WHOLE = 2756250 };
    u32 whole = 0, rest = 0, each = tempo * 64;
    for (int bit = 31; bit >= 0; bit--) { rest = rest * 2 + (blocks >> bit & 1 ? each : 0); whole *= 2; if (rest >= (u32)WHOLE) { rest -= WHOLE; whole++; } if (rest >= (u32)WHOLE) { rest -= WHOLE; whole++; } }
    return whole + (rest * 2 >= (u32)WHOLE);
}
// Where in the two bars the groove would be now, had he never left it: where it was, and what the tape has rolled since,
// wherever the tape jumped or its loop came round. The clock's count is the finer of the two, and says exactly where in
// an eighth that is, so the nearest such place is taken. Where the clock's first pulse isn't known, after a count-in or
// with another machine's clock he hasn't played by yet, the tape's alone has to do. The tape also has the last word if
// the clock is more than NEAR away from it: a synth's sequencer may have set the clock back while he was `away`. That
// isn't so where the tape can be the one that is out, by a tempo that changed or one that is only measured.
static i32 where_now(const Op1fTick* now, bool away) {
    enum { BARS = 2 * 4 * 96, NEAR = 6 };
    u32 at_ = mark.song + pulses_in(tape_blocks - mark.blocks, now->tempo);
    const bool midi = now->clock == (unsigned)OP1F_CLOCK_MIDI;
    if (mark.how == (u32)PLAYED || (mark.how == (u32)STOOD && !midi)) {
        const i32 off = (i32)genfield::mod(at_ - now->pulse - (mark.song - mark.pulse) + 24 + 48 * 64, 48) - 24;
        if (!away || midi || other_tempo || (off <= NEAR && off >= -NEAR)) at_ -= (u32)off;
    }
    return (i32)genfield::mod(at_ + BARS, BARS) * genfield::PULSE;
}
// The base says `jumped` for a clock set back and for one that ran on while no pulse reached him, as while a kit loads.
// It ran on if it went as far as the tape did, or if the tape rolled for more than two pulses take at any tempo. Another
// machine's clock that comes back at 0 was stopped and started there.
static bool ran_on(const Op1fTick* now) {
    const u32 gone = tape_blocks - mark.blocks;
    // The Field's own, back at 0 just after he began, is the tape's start seen late.
    if (now->pulse == 0 && (now->clock == (unsigned)OP1F_CLOCK_MIDI || (gone <= 40 && ((u32)song >> 10) < (u32)LATE))) return false;
    return tape_said && mark.how && (gone > 40 || (genfield::mod(now->pulse - mark.pulse + 48, 48) > 1 && genfield::mod(now->pulse - mark.pulse - pulses_in(gone, now->tempo) + 1 + 48 * 64, 48) <= 2));
}
static void note_standing() {
    Op1fTapeNow t; t.bytes = sizeof t;
    if (!&op1f_tape_now || op1f_tape_now(&t) || ((t.flags & (u32)OP1F_TAPE_PLAYS) && !COUNTS_IN)) return;
    u32 was = op1f_mask(); mark.how = COUNTS_IN ? COUNTED : STOOD; mark.blocks = t.blocks; mark.song = mark.pulse = 0; op1f_unmask(was);
}

extern "C" void frank_tick(const Op1fTick* now) OP1F_NAMED("frank_tick");
extern "C" void frank_tick(const Op1fTick* now) {
    if (now->bytes < 32u || now->host != (unsigned)DRUM_HOST) return;
    is_on = 1;
    u32 held_off = op1f_mask();
    lists_t* l = offered; if (l) { player.live = l; offered = 0; }
    u32 begin = fresh; fresh = 0; if (begin) punches.head = punches.tail;
    op1f_unmask(held_off);
    if (begin) other_tempo = last_tempo != now->tempo;
    last_tempo = now->tempo;
    if (begin) { rolls = 0; joins = 1; tape_coasts = 0; song = 0; player.playing = 0; player.npend = 0; for (int i = 0; i < KEYS; i++) sounding[i] = 0; }
    if (l) player.use(l);
    if (!player.live) return;
    for (int i = 0; i < KEYS; i++) if (sounding[i] && (i32)(now->count - ends[i]) >= 0) end_key(i);
    // The unit's clock ticks whenever the sequencer is on, the tape still or not. So Frank plays only while the tape
    // does: play starts both, stop ends both. With another machine's clock it's the same, and there the tape says so.
    const bool own = now->clock == (unsigned)OP1F_CLOCK_OWN, counts = !own && COUNTS_IN != 0;
    read_tape(!own);
    if (own || counts || (now->clock == (unsigned)OP1F_CLOCK_MIDI && !tape_plays)) {     // still, or a recording counts in
        if (rolls) { rolls = 0; for (int i = 0; i < KEYS; i++) end_key(i); player.run(false, 0, 0, 0, 0, 0, Play()); player.npend = 0; u32 was = op1f_mask(); now_playing.nfx = now_playing.held = now_playing.pos = now_playing.clock = 0; op1f_unmask(was); }
        song = 0; mute_for = 0; joins = 0; waits = counts ? waits + 1 : 0; punches.head = punches.tail; return;
    }
    if (!rolls) {
        // After a count-in the groove starts with the tape, on its first beat. The unit's clock may be a few pulses past
        // the beat by then: the tape's bar lines are what a take is heard against, so the clock's are not caught up with.
        if (!tape_moved) { waits = waits + 1; punches.head = punches.tail; return; }
        // Come back from the synth, or switched on, while the tape rolls: in time with it, instead of from the top. The
        // same if play was pressed while a kit loaded: pulses were missed then, which the base marks, where pulses that are
        // only late run on. Another machine's clock at 0 while his groove stood is that machine's start.
        if (now->clock == (unsigned)OP1F_CLOCK_MIDI && now->pulse == 0 && mark.how == (u32)STOOD) joins = 0;
        const bool missed = now->jumped && now->pulse && mark.how == (u32)STOOD && tape_blocks - mark.blocks > 40;
        rolls = 1; song = 0; joined = 0; if ((joins || missed) && tape_said && mark.how) { song = where_now(now, joins != 0); joined = ((u32)song >> 10) + 1; }
        joins = 0; mute_for = 0; began_at = now->pulse; waited = waits; late_by = 0; starts = starts + 1;
        went = tape_went; waits = 0;
    }
    // Pulses were missed while the tape rolled on: in time with it.
    else if (now->jumped && ran_on(now)) { song = where_now(now, false); joined = ((u32)song >> 10) + 1; }
    // The tape started: from the top, as the unit's own do. Where the clock is set back a few pulses after the tape shows
    // as playing, those pulses are not struck a second time.
    else if (now->jumped) { u32 done = (u32)song >> 10; mute_for = done < (u32)LATE && player.clk_off == 0 ? done : 0; late_by = done; song = 0; }
    if (tape_said) { u32 was = op1f_mask(); mark.how = PLAYED; mark.blocks = tape_blocks; mark.song = (u32)song >> 10; mark.pulse = now->pulse; op1f_unmask(was); }
    PadEvent in[8]; int n = 0;
    while (punches.head != punches.tail && n < 8) { u32 h = punches.head; int k = punches.e[h & (RING - 1)].k; for (int p = 0; p < 16; p++) if (genfield::PAD_FX[p] == k) { in[n].t = song; in[n].pad = p; in[n].down = punches.e[h & (RING - 1)].down; n++; break; } punches.head = h + 1; }
    player.run(true, song, song + genfield::PULSE, (i32)now->tempo, in, n, Play());
    if (mute_for) { mute_for--; for (int i = 0; i < KEYS; i++) struck[i] = 0; }
    strike(now->count);
    i32 at_ = song; song += genfield::PULSE; if (song >= genfield::LOOP) song = 0;
    i32 c = at_ + player.clk_off, order[13], m = 0, held = player.hold_down;
    for (int k = 0; k < genfield::NFX; k++) { const genfield::fx_t& f = player.pfx[k]; if (!f.on) continue; if (f.latched && f.end == genfield::NEVER) held = 1; if (c < f.start || c >= f.end) continue; int i = m++; while (i > 0 && player.pfx[order[i - 1]].seq > f.seq) { order[i] = order[i - 1]; i--; } order[i] = k; }
    u32 was = op1f_mask();
    now_playing.pos = at_; now_playing.clock = c; now_playing.nfx = m; now_playing.held = held; for (int i = 0; i < m; i++) now_playing.fx[i] = order[i];
    op1f_unmask(was);
}

// Every key of the keyboard while the sequencer is on is Frank's, down and up. Off, the keys play the kit as ever.
extern "C" int frank_key(const Op1fKey* e) OP1F_NAMED("frank_key");
extern "C" int frank_key(const Op1fKey* e) {
    if (e->bytes < 32u || e->host != (unsigned)DRUM_HOST || e->key < 0 || e->key >= (int)KEYS) return 0;
    int does = KEY_DOES[e->key]; bool down = e->what == (unsigned)OP1F_DOWN;
    u32 was = op1f_mask();
    if (does < FEEL0) { u32 t = punches.tail; if (t - punches.head < (u32)RING) { punches.e[t & (RING - 1)].k = (signed char)does; punches.e[t & (RING - 1)].down = down; punches.tail = t + 1; } }
    else if (down) { u32 t = orders.tail; if (t - orders.head < (u32)RING) { orders.e[t & (RING - 1)] = (u8)does; orders.tail = t + 1; } }
    op1f_unmask(was);
    return 1;
}
extern "C" void frank_shown(unsigned where, unsigned how) OP1F_NAMED("frank_shown");
extern "C" void frank_shown(unsigned, unsigned how) { shown_how = how; }

// The four knobs on its page: a turn, a turn with shift, a press. Only this function writes the counts.
extern "C" int frank_input(const Op1fInput* e) OP1F_NAMED("frank_input");
extern "C" int frank_input(const Op1fInput* e) {
    if (e->bytes < 36u || !e->mine) return 0;
    if (e->what == (unsigned)OP1F_TURN && e->key < 4u) { volatile u32* to = e->shift ? shifted : turned; to[e->key] = to[e->key] + (u32)(e->turn >> 10); return 1; }
    if ((e->what == (unsigned)OP1F_DOWN || e->what == (unsigned)OP1F_DOWN_SHIFT) && e->key >= 54u && e->key <= 57u) { clicks[e->key - 54u] = clicks[e->key - 54u] + 1; return 1; }
    return 0;
}
extern "C" void frank_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("frank_changed");
extern "C" void frank_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0) return;
    if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_START) { told_load = 1; told_made = 0; } else if (how == (unsigned)OP1F_KEPT_MADE) { told_load = 1; told_made = 1; }
}

// ---- the frame's work ----
static void clean() { for (int d = 0; d < 4; d++) { set.take[d] = 0; set.dens[d] = genfield::AS_PLAYED; set.mute[d] = 0; } }
static void first() { set.groove = FIRST_GROOVE; set.feel = FIRST_FEEL; clean(); }
// Works the groove out into the list the player isn't on. An offer not taken yet is taken back first, so the list
// being written is never one that tick may pick up.
static void work_out() {
    u32 was = op1f_mask(); offered = 0; const lists_t* live = player.live; op1f_unmask(was);
    lists_t* to = live == &lists[0] ? &lists[1] : &lists[0];
    genfield::rebuild(groove, set, *to); offered = to;
}
// The settings as the tape keeps them: {"g":28,"s":[feel, takes, densities, mutes]}.
static void write_kept(char* to) {
    int n = creature::put(to, 0, "{\"g\":"); n = creature::number(to, n, set.groove); n = creature::put(to, n, ",\"s\":["); n = creature::number(to, n, set.feel);
    for (int d = 0; d < 12; d++) { n = creature::put(to, n, ","); n = creature::number(to, n, d < 4 ? set.take[d] : d < 8 ? set.dens[d - 4] : set.mute[d - 8]); }
    creature::put(to, n, "]}");
}
static bool read_kept(const char* s) {
    i32 v[14]; int n = 0; bool in = false; if (s[0] != '{') return false;
    for (; *s; s++) { if (*s >= '0' && *s <= '9') { if (!in) { if (n == 14) return false; v[n++] = 0; in = true; } v[n - 1] = v[n - 1] * 10 + (*s - '0'); if (v[n - 1] > 999) return false; } else { if (*s == '-' || *s == '.') return false; in = false; } }
    if (n != 14 || v[0] >= genfield::GROOVES || v[1] >= genfield::NFEEL) return false;
    for (int d = 0; d < 4; d++) if (v[2 + d] >= genfield::TAKES || v[6 + d] >= genfield::NDENS || v[10 + d] > 1) return false;
    set.groove = v[0]; set.feel = v[1]; for (int d = 0; d < 4; d++) { set.take[d] = v[2 + d]; set.dens[d] = v[6 + d]; set.mute[d] = v[10 + d]; }
    return true;
}
static bool same_text(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static bool tape_loaded() {
    int got = op1f_value_get(&op1f_card_frank, OP1F_KEEP_TAPE, 0, KEPT, mine_.text, sizeof mine_.text);
    if (got == OP1F_NOT_NOW) return false;                  // the unit is between two tapes: asked again next frame
    mine_.load_waits = 0; mine_.keeps = 1;
    if (got > 0 && read_kept(mine_.text)) { write_kept(mine_.held); op1f_log(3, LOG_FILE, 2, "frank: the tape's groove %u, feel %u", (unsigned)set.groove + 1, (unsigned)set.feel); return true; }
    mine_.held[0] = 0;                                      // a tape with nothing of ours keeps what is playing
    if (told_made) first();
    return true;
}
static void tape_keep() {
    if (!mine_.keeps || mine_.load_waits) return;
    write_kept(mine_.text); if (same_text(mine_.text, mine_.held)) return;
    int a = op1f_value_set(&op1f_card_frank, OP1F_KEEP_TAPE, 0, KEPT, mine_.text);
    if (a == OP1F_NOT_NOW) return;
    if (a) { mine_.keeps = 0; op1f_log(2, LOG_FILE, 3, "frank: the tape did not take its settings (answer %d)", a); return; }
    creature::put(mine_.held, 0, mine_.text);
}
static void tell_take(int d) { char w[12]; if (set.take[d]) { int n = creature::put(w, 0, "take "); creature::number(w, n, set.take[d]); } else creature::put(w, 0, "original"); creature::tell(d, w); creature::life.env[d] = draw::most(creature::life.env[d], draw::part(.7)); }

extern "C" void frank_frame(const Op1fFrame* now) OP1F_NAMED("frank_frame");
extern "C" void frank_frame(const Op1fFrame* now) {
    if (now->bytes < 40u) return;
    bool change = false;
    if (!mine_.started) { mine_.started = 1; genfield::init(groove); first(); change = true; mine_.load_waits = 1; for (int i = 0; i < 4; i++) { mine_.turned[i] = turned[i]; mine_.shifted[i] = shifted[i]; mine_.clicks[i] = clicks[i]; } }
    if (!mine_.stood && op1f_page_stand_in(&op1f_card_frank, 0, 0)) { mine_.stood = 1; op1f_log(3, LOG_FILE, 1, "frank: its page stands in for the sequencer's screen"); }
    if (told_load) { told_load = 0; mine_.load_waits = 1; }
    if (mine_.load_waits && tape_loaded()) change = true;
    mine_.dice += now->ms + 1;
    while (orders.head != orders.tail) {
        u32 h = orders.head; int o = orders.e[h & (RING - 1)]; orders.head = h + 1; change = true;
        if (o < FEEL0 + 5) { set.feel = o - FEEL0; continue; }
        i32 g = set.groove + (o == BACK10 ? -10 : o == BACK1 ? -1 : o == ON1 ? 1 : o == ON10 ? 10 : 0);
        if (o == JOLT) { mine_.dice = genfield::mix32(mine_.dice + 0x6d2b79f5u); g = set.groove + 1 + (i32)genfield::mod(mine_.dice, 99); }
        if (g < 0) g += 100;
        if (g >= 100) g -= 100;
        set.groove = g; clean(); creature::life.jolt = 22;
    }
    for (int d = 0; d < 4; d++) {
        i32 t = (i32)(turned[d] - mine_.turned[d]), s = (i32)(shifted[d] - mine_.shifted[d]); u32 c = clicks[d] - mine_.clicks[d]; mine_.turned[d] += (u32)t; mine_.shifted[d] += (u32)s; mine_.clicks[d] += c;
        i32 take = genfield::hold(set.take[d] + t, 0, genfield::TAKES - 1), dens = genfield::hold(set.dens[d] + s, 0, genfield::NDENS - 1);
        if (take != set.take[d]) { set.take[d] = take; change = true; tell_take(d); }
        if (dens != set.dens[d]) { set.dens[d] = dens; change = true; creature::tell(d, creature::DENS[dens]); creature::life.env[d] = draw::most(creature::life.env[d], draw::part(.7)); }
        if (c & 1) { set.mute[d] ^= 1; change = true; creature::tell(d, set.mute[d] ? "muted" : "back in"); }
    }
    if (change) work_out();
    note_standing();
    tape_keep();
    if (starts != mine_.starts) { mine_.starts = starts; op1f_log(3, LOG_FILE, 4, "frank: start %u, on pulse %u, %u waited, %u frames into the tape", (unsigned)starts, (unsigned)began_at, (unsigned)waited, (unsigned)went); }
    if (joined) { op1f_log(3, LOG_FILE, 6, "frank: joined the rolling tape %u pulses into the two bars", (unsigned)joined - 1); joined = 0; }
    if (late_by) { op1f_log(3, LOG_FILE, 5, "frank: the clock was set back %u pulses into the groove", (unsigned)late_by); late_by = 0; }
    u32 on = is_on && rolls && !(shown_how & (unsigned)OP1F_SHOWN_OFF); if (on && !mine_.was_on) creature::life.jolt = 22; mine_.was_on = on;
    while (seen.head != seen.tail) { u32 h = seen.head; creature::hit(seen.e[h & (RING - 1)].pad, seen.e[h & (RING - 1)].vel, false); seen.head = h + 1; }
    if (now->page != &op1f_card_frank || !now->canvas) return;
    creature::Look look; look.set = &set; look.g = &groove; look.on = (i32)on; look.nfx = look.held = look.pos = look.step = 0;
    if (on) { u32 was = op1f_mask(); look.pos = now_playing.clock; i32 p = now_playing.pos; look.nfx = now_playing.nfx; look.held = now_playing.held; for (int i = 0; i < look.nfx; i++) look.fx[i] = now_playing.fx[i]; op1f_unmask(was); look.step = (i32)genfield::third((u32)p >> 5); }
    creature::paint(now->canvas, look, op1f_frame_held(now), op1f_frame_picture(now));
    op1f_page_hold(&op1f_card_frank, 0);                 // the next frame starts from this picture, so only what moved is painted
}
