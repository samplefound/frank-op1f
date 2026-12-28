// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// generate/generate_int.h in JavaScript, function for function, so the mockup plays what the Field would play.
const T = {}; for (const k in D64) { const b = atob(D64[k][1]), u = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i); T[k] = new D64[k][0](u.buffer); }
const NDRUM = 4, STEPS = 32, SLOTS = 64, AS_PLAYED = 3, QUARTER = 98304, PULSE = 1024, STEP = 24576, SLOT = 12288, HALF = 6144, LOOP = QUARTER * 8, BAR = QUARTER * 4, NEVER = 0x7fffffff;
const KICK = 4, SNARE = 5, GHOST_KICK = 0, DRUM_PADS = [[4], [5], [6, 7, 11, 2], [0, 8]];
const FX = { ROLL_SNARE: 0, ROLL_SPEED: 1, ROLL_KICK: 2, FLAM: 3, FILL_ALL: 4, FILL_NOHATS: 5, FILL_HATS: 6, STRIP: 7, HALF: 8, REP4: 9, REP8: 10, DROP: 11, CUT: 12, N: 13, HOLD: -2 };
const mulhi = (a, b) => Number((BigInt(a >>> 0) * BigInt(b >>> 0)) >> 32n), down = (t, len) => Math.floor(t / len), wrapTo = (t, len) => ((t % len) + len) % len, upStep = t => Math.ceil(t / STEP) * STEP;
const at3 = (s, p, i) => (s * 16 + p) * 32 + i, mix32 = x => { x = Math.imul(x ^ x >>> 16, 0x7feb352d); x = Math.imul(x ^ x >>> 15, 0x846ca68b); x = (x ^ x >>> 16) >>> 0; return x || 1; };
class Groove {
  constructor() { this.index = -1; this.groove = new Uint8Array(512); this.play = new Uint8Array(512); this.taken = new Uint8Array(512); this.take = [0, 0, 0, 0]; this.dens = [3, 3, 3, 3]; this.mute = [0, 0, 0, 0]; this.feel = 0; }
  next() { let x = this.rng; x ^= x << 13; x ^= x >>> 17; x ^= x << 5; return this.rng = x >>> 0; }
  writeRow(gr, pad, ctx) {
    const row = new Uint8Array(32);
    for (let s = 0; s < 32; s++) {
      let m = T.BASE[at3(this.set, pad, s)], e = 32;
      for (let b = 0; b < 16 && m; b++) { if (b === pad || !(ctx >> b & 1) || !gr[b * 32 + s]) continue; while (m < 2147483648) { m *= 2; e++; } const i = (this.set * 16 + pad) * 16 + b; m = mulhi(m, T.LIFT_M[i]); e += T.LIFT_E[i] - 32; }
      while (m && m < 2147483648) { m *= 2; e++; }
      const r = this.next() >>> 8; let lim = 0;
      if (m) lim = e < 32 ? 1 << 24 : e - 24 > 31 ? 1 : Math.ceil(m / 2 ** (e - 24));
      if (r >= lim) continue;
      const v = Math.min(100 << 20, Math.max(10 << 20, T.VEL20[at3(this.set, pad, s)] + (this.next() >>> 8) - (8 << 20)));
      row[s] = (v + (1 << 19)) >> 20;
    }
    gr.set(row, pad * 32);
  }
  load(index) {
    this.rng = mix32(Math.imul(index + 1, 0x9e3779b1) ^ 0x5346476e);
    const style = this.next() >>> 30, mine = SETS.map((s, i) => i).filter(i => SETS[i].style === style), r = (this.next() >>> 8) * mine.reduce((a, i) => a + SETS[i].n, 0);
    let sum = 0; for (const i of mine) { this.set = i; sum += SETS[i].n; if (r < sum * 16777216) break; }
    this.groove.fill(0); let ctx = 0; for (const p of SETS[this.set].order) { this.writeRow(this.groove, p, ctx); ctx |= 1 << p; }
    const a = this.next(), n = this.next(); this.name = [NAME_ADJ[a % NAME_ADJ.length], NAME_NOUN[n % NAME_NOUN.length]]; this.index = index;
  }
  pads(d) { return SETS[this.set].order.filter(p => DRUM_PADS[d].includes(p)); }
  applyTake(d, take) {
    const pads = this.pads(d), part = g => pads.map(p => g.slice(p * 32, p * 32 + 32).join()).join("|"), seen = [part(this.groove)], t = this.groove.slice(); let last = null;
    for (let seed = 1, found = 0; seed <= 400 && found < take; seed++) {
      for (const p of pads) t.fill(0, p * 32, p * 32 + 32);
      let ctx = 0; for (let b = 0; b < 16; b++) if (t.subarray(b * 32, b * 32 + 32).some(v => v)) ctx |= 1 << b;
      this.rng = mix32(Math.imul(this.index + 1, 0x9e3779b1) ^ Math.imul(d + 1, 0x85ebca6b) ^ Math.imul(seed, 0xc2b2ae35) ^ 0x5346476e);
      for (const p of pads) { this.writeRow(t, p, ctx); ctx |= 1 << p; }
      const k = part(t); if (!pads.some(p => t.subarray(p * 32, p * 32 + 32).some(v => v)) || seen.includes(k)) continue;
      seen.push(k); found++; last = pads.map(p => t.slice(p * 32, p * 32 + 32));
    }
    if (last) pads.forEach((p, i) => this.play.set(last[i], p * 32));
  }
  applyDensity(d, zone) {
    const pads = this.pads(d), c = [], P = this.play; let hits = 0;
    for (const p of pads) for (let s = 0; s < 32; s++) if (P[p * 32 + s]) hits++;
    const put = (p, s) => c.push({ p, s, k: T.BASE[at3(this.set, p, s)] }), drop = i => { const z = c.pop(); if (i < c.length) c[i] = z; };
    if (zone < 3) {
      const keep = (hits * (zone + 1) + 3) >> 2; for (const p of pads) for (let s = 0; s < 32; s++) if (P[p * 32 + s]) put(p, s);
      while (c.length > keep) { let w = 0; for (let i = 1; i < c.length; i++) if (c[i].k < c[w].k || (c[i].k === c[w].k && c[i].s > c[w].s)) w = i; P[c[w].p * 32 + c[w].s] = 0; drop(w); }
    } else if (zone > 3) {
      const add = (Math.max(hits, 2) * (1 << (zone - 4)) + 3) >> 2;
      for (let s = 0; s < 32; s++) if (!pads.some(p => P[p * 32 + s])) for (const p of pads) if (T.BASE[at3(this.set, p, s)]) put(p, s);
      for (let a = 0; a < add && c.length; a++) { let w = 0; for (let i = 1; i < c.length; i++) if (c[i].k > c[w].k || (c[i].k === c[w].k && c[i].s < c[w].s)) w = i; const { p, s } = c[w]; P[p * 32 + s] = T.VEL100[at3(this.set, p, s)]; for (let i = 0; i < c.length;) if (c[i].s === s) drop(i); else i++; }
    }
  }
  muted(p) { return this.mute.some((m, d) => m && DRUM_PADS[d].includes(p)); }
  events(gr) {
    const out = []; for (let p = 0; p < 16; p++) if (!this.muted(p)) for (let s = 0; s < 32; s++) { const v = gr[p * 32 + s]; if (v) out.push({ t: this.feel ? Math.max(0, s * STEP + T.SHIFT[(this.feel - 1) * 2048 + at3(this.set, p, s)]) : s * STEP, pad: p, vel: T.MIDI_VEL[v] }); }
    return out;
  }
  slots(ev) { const L = Array.from({ length: SLOTS }, () => []); for (const e of ev) { const j = down(e.t + HALF, SLOT); L[j & 63].push({ t: e.t - j * SLOT, pad: e.pad, vel: e.vel }); } return L; }
  rebuild(s) {
    if (s.groove !== this.index) this.load(s.groove);
    this.feel = s.feel; this.take = [...s.take]; this.dens = [...s.dens]; this.mute = [...s.mute];
    this.play = this.groove.slice(); this.take.forEach((t, d) => { if (t) this.applyTake(d, t); }); this.taken = this.play.slice(); this.dens.forEach((z, d) => { if (z !== 3) this.applyDensity(d, z); });
    const e = this.events(this.play), half = [];
    for (const x of e) { if (DRUM_PADS[2].includes(x.pad)) { half.push(x); continue; } const b = down(x.t + HALF, BAR) * BAR, q = x.t - b; if (q < BAR / 2 - HALF) half.push({ ...x, t: wrapTo(b + 2 * q, LOOP) }); }
    const saved = this.play, v = [this.slots(e)];
    for (const z of [[6, 6, 6, 6], [6, 6, -1, 6], [-1, -1, 6, -1], [0, 0, 0, 0]]) { this.play = this.taken.slice(); z.forEach((q, d) => { const w = q < 0 ? this.dens[d] : q; if (w !== 3) this.applyDensity(d, w); }); v.push(this.slots(this.events(this.play))); }
    v.push(this.slots(half)); this.play = saved; return { v, silent: Array.from({ length: 16 }, (_, p) => this.muted(p)) };
  }
}
class Player {
  constructor() { this.seq = 0; this.clear(); this.clk = 0; this.pend = []; this.nextSlot = 0; this.nextPos = 0; this.playing = false; this.live = null; }
  clear() { this.fx = Array.from({ length: 13 }, () => ({ on: 0 })); this.holdDown = this.holdUsed = 0; }
  use(l) { this.live = l; this.pend = []; if (this.playing) this.nextSlot = (down(this.nextPos - HALF, SLOT) + 1) * SLOT; }
  stop() { this.playing = false; this.clear(); this.pend = []; }
  restart(p) { this.pend = []; this.nextSlot = (down(p - HALF, SLOT) + 1) * SLOT; }
  run(start, tempo100, pads) {   // one pulse
    const end = start + PULSE;
    if (!this.playing) { this.clear(); this.clk = 0; this.restart(start); } else if (start !== this.nextPos) { this.clk += this.nextPos - start; this.restart(start); }
    this.playing = true; this.nextPos = end;
    for (const p of pads) p.down ? this.press(p.k, start) : this.release(p.k, start);
    while (this.nextSlot - STEP < end) { for (const h of this.slotHits(this.nextSlot, tempo100)) this.pend.push({ ...h, slot: this.nextSlot }); this.nextSlot += SLOT; }
    const due = this.pend.filter(p => p.t < end && p.t >= start && p.t >= 0); this.pend = this.pend.filter(p => p.t >= end);
    for (const f of this.fx) if (f.on && start + this.clk >= f.end) f.on = 0;
    return due.sort((a, b) => a.t - b.t);
  }
  active(k, c) { const f = this.fx[k]; return f.on && c >= f.start && c < f.end; }
  slotHits(t, tempo100) {
    const c = t + this.clk, act = this.fx.map((f, k) => this.active(k, c)); let base = -1, h = [];
    for (let k = 4; k <= 10; k++) if (act[k] && (base < 0 || this.fx[k].seq > this.fx[base].seq)) base = k;
    if (act[12]) return h;
    let L = this.live.v[0], q = wrapTo(t, LOOP);
    if (base === 9 || base === 10) q = wrapTo(this.fx[base].src + wrapTo(c - this.fx[base].start, base === 9 ? QUARTER : QUARTER / 2), LOOP); else if (base >= 0) L = this.live.v[base === 8 ? 5 : base - 3];
    for (const e of L[down(q + HALF, SLOT) & 63]) h.push({ t: t + e.t, pad: e.pad, vel: e.vel });
    for (let k = 0; k < 3; k++) if (act[k]) { const pad = k === 2 ? KICK : SNARE, v = this.rollVel(k, t, c - this.fx[k].start); if (this.live.silent[pad] || !v) continue; h = h.filter(x => x.pad !== pad || x.vel > v); if (!h.some(x => x.pad === pad)) h.push({ t, pad, vel: v }); }
    if (act[3]) { const lead = Math.floor((tempo100 * 26844 + 32768) / 65536); for (const x of h.filter(x => x.pad === SNARE)) h.push({ t: x.t - lead, pad: SNARE, vel: T.FLAM_VEL[x.vel], grace: 1 }); }
    if (act[11]) h = h.filter(x => x.pad !== KICK && x.pad !== GHOST_KICK);
    return h;
  }
  rollVel(k, t, e) {
    if (e < 0) return 0; const j = down(t, SLOT), m = down(e, SLOT);
    if (k === 1) return j & (e < QUARTER * 2 ? 3 : e < QUARTER * 3 ? 1 : 0) ? 0 : 50 + ((77 * Math.min(m, 32) + 16) >> 5);
    return j & 1 ? 0 : 50 + ((77 * Math.min(m >> 1, 16) + 8) >> 4);
  }
  press(k, t) {
    if (k === FX.HOLD) { this.holdDown = 1; this.holdUsed = 0; return; }
    const f = this.fx[k], b = upStep(t); if (f.on && f.latched && f.end === NEVER) { this.end(f, t); f.consumed = 1; return; }
    this.fx[k] = { start: b + this.clk, end: NEVER, src: wrapTo(b, LOOP), seq: ++this.seq, on: 1, latched: this.holdDown, consumed: 0 }; if (this.holdDown) this.holdUsed = 1; this.reopen(b);
  }
  release(k, t) {
    if (k === FX.HOLD) { this.holdDown = 0; if (!this.holdUsed) for (const f of this.fx) if (f.on && f.latched && f.end === NEVER) this.end(f, t); return; }
    const f = this.fx[k]; if (!f.on) return; if (f.consumed) { f.consumed = 0; return; } if (this.holdDown) { f.latched = 1; this.holdUsed = 1; } if (!f.latched) this.end(f, t);
  }
  reopen(b) { this.pend = this.pend.filter(p => p.slot < b); if (this.nextSlot > b) this.nextSlot = b; }
  end(f, t) { const b = Math.max(upStep(t), f.start - this.clk + STEP); f.end = b + this.clk; this.reopen(b); }
}
