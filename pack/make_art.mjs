// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Writes art.h: every fixed shape of the locked screen (mockups/creature/screen.js) as points, in 64ths of a pixel, so
// the pack draws the same creature. It runs the mockup's own drawing code and takes down the paths it asks for.
import fs from "node:fs"; import vm from "node:vm"; import path from "node:path"; import { fileURLToPath } from "node:url";
const here = path.dirname(fileURLToPath(import.meta.url)), M = path.join(here, "../mockups/creature");
class P2 { constructor(d) { this.d = d || ""; } }
const ctx = { Path2D: P2, atob, console, Math, BigInt }; vm.createContext(ctx);
vm.runInContext(["engine-data.js", "engine.js", "screen.js"].map(f => fs.readFileSync(path.join(M, f), "utf8")).join("\n") + "\nthis.out={Screen,GL,NAME_ADJ,NAME_NOUN};", ctx);
const { Screen, GL, NAME_ADJ, NAME_NOUN } = ctx.out, TOL = .06;
function flat(d) {   // the path's lines, curves cut to straight pieces that stay within TOL of a pixel
  const t = d.match(/[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)/g) || [], subs = []; let i = 0, c = "", x = 0, y = 0, sx = 0, sy = 0, cur = null; const n = () => parseFloat(t[i++]);
  const to = (a, b) => { cur.p.push([a, b]); x = a; y = b; };
  const quad = (a, b, u, v) => { const k = Math.max(2, Math.ceil(Math.sqrt(Math.hypot(x - 2 * a + u, y - 2 * b + v) / 4 / TOL))), x0 = x, y0 = y; for (let j = 1; j <= k; j++) { const s = j / k; to(x0 * (1 - s) ** 2 + 2 * a * s * (1 - s) + u * s * s, y0 * (1 - s) ** 2 + 2 * b * s * (1 - s) + v * s * s); } };
  const arc = (rx, ry, rot, la, sw, u, v) => { const px = (x - u) / 2, py = (y - v) / 2, l = px * px / rx / rx + py * py / ry / ry; if (l > 1) { rx *= Math.sqrt(l); ry *= Math.sqrt(l); } const q = Math.sqrt(Math.max(0, (rx * rx * ry * ry - rx * rx * py * py - ry * ry * px * px) / (rx * rx * py * py + ry * ry * px * px))) * (la === sw ? -1 : 1), cx = q * rx * py / ry, cy = -q * ry * px / rx, a0 = Math.atan2((py - cy) / ry, (px - cx) / rx); let da = Math.atan2((-py - cy) / ry, (-px - cx) / rx) - a0; if (!sw && da > 0) da -= 2 * Math.PI; if (sw && da < 0) da += 2 * Math.PI; const ox = cx + (x + u) / 2, oy = cy + (y + v) / 2, k = Math.max(3, Math.ceil(Math.abs(da) / (2 * Math.acos(Math.max(0, 1 - TOL / Math.max(rx, ry)))))); for (let j = 1; j <= k; j++) j === k ? to(u, v) : to(ox + rx * Math.cos(a0 + da * j / k), oy + ry * Math.sin(a0 + da * j / k)); };
  while (i < t.length) {
    if (/[A-Za-z]/.test(t[i])) c = t[i++]; const r = c !== c.toUpperCase(), bx = r ? x : 0, by = r ? y : 0;
    switch (c.toUpperCase()) {
      case "M": x = bx + n(); y = by + n(); sx = x; sy = y; cur = { p: [[x, y]], z: 0 }; subs.push(cur); c = r ? "l" : "L"; break;
      case "L": to(bx + n(), by + n()); break; case "H": to(bx + n(), y); break; case "V": to(x, by + n()); break;
      case "Q": quad(bx + n(), by + n(), bx + n(), by + n()); cur.lastQ = 1; break;
      case "T": quad(x + (x - cur.qx || 0), y, bx + n(), by + n()); break;
      case "A": { const a = [n(), n(), n(), n(), n()]; arc(...a, bx + n(), by + n()); break; }
      case "Z": cur.z = 1; to(sx, sy); break; default: throw Error("path " + c + " in " + d);
    }
  }
  return subs;
}
// T, the smooth curve, is rewritten as Q first, since it needs the last control point
const noT = d => { let out = "", last = null, pos = [0, 0]; const t = d.match(/[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)/g) || []; let i = 0, c = ""; const n = () => parseFloat(t[i++]); while (i < t.length) { if (/[A-Za-z]/.test(t[i])) { c = t[i++]; if (c === "Z") { out += "Z"; continue; } } const need = { M: 2, L: 2, H: 1, V: 1, Q: 4, T: 2, A: 7 }[c.toUpperCase()]; const a = []; for (let k = 0; k < need; k++) a.push(n()); if (c === "T") { const q = last ? [2 * pos[0] - last[0], 2 * pos[1] - last[1]] : pos; out += `Q${q[0]} ${q[1]} ${a[0]} ${a[1]}`; last = q; pos = a; } else { out += c + a.join(" "); if (c === "Q") { last = [a[0], a[1]]; pos = [a[2], a[3]]; } else { last = null; if (c === "H") pos = [a[0], pos[1]]; else if (c === "V") pos = [pos[0], a[0]]; else if (c === c.toUpperCase()) pos = a.slice(-2); } } } return out; };
const pts = [], subs = [], shapes = []; const add = d => { const s = flat(noT(d)); shapes.push([subs.length, s.length]); for (const q of s) { subs.push([pts.length / 2, q.p.length, q.z]); for (const [x, y] of q.p) pts.push(Math.round(x * 64), Math.round(y * 64)); } return shapes.length - 1; };
const seen = []; const S = Object.create(Screen.prototype); S.g = new Proxy({}, { get: () => () => {}, set: () => true }); S.f = 0; S.path = d => seen.push(d); S.line = () => {}; S.stripes = () => {}; S.at = (x, y, r, fn) => fn();
const grab = fn => { seen.length = 0; fn(); return seen.slice(); };
const boots = [], tools = [], hats = []; for (let k = 0; k < 7; k++) { boots.push(add(grab(() => S.boot(k, 0, "x"))[0])); tools.push(add(grab(() => S.tool(k, 0, "x"))[0])); }
const cym = grab(() => S.hat(0, 0, "x", 0)), brim = add(cym[0]), top = add("M-24 0Q0-8 24 0Q0 3-24 0Z"); hats.push(top); for (let k = 1; k < 7; k++) hats.push(add(grab(() => S.hat(k, 0, "x", 0))[0]));
const src = fs.readFileSync(path.join(M, "screen.js"), "utf8"), T5 = JSON.parse(src.match(/const T5 = (\[.*?\]),/s)[1]).map(add);
const rr = (x, y, w, h, r) => `M${x + r} ${y}H${x + w - r}A${r} ${r} 0 0 1 ${x + w} ${y + r}V${y + h - r}A${r} ${r} 0 0 1 ${x + w - r} ${y + h}H${x + r}A${r} ${r} 0 0 1 ${x} ${y + h - r}V${y + r}A${r} ${r} 0 0 1 ${x + r} ${y}Z`, circ = r => `M${-r} 0A${r} ${r} 0 1 0 ${r} 0A${r} ${r} 0 1 0 ${-r} 0Z`;
const one = { BRIM: brim, SHOE: add("M221 158V166H238Q237 160 232 158Z"), HIP: add("M224 130Q240 120 256 130Q240 138 224 130Z"), PATCH: add("M0 104h11v11h-11Z"), SNAREDRUM: add("M-17-6H17V6H-17Z"), TAG: add("M-44 20L-34 8H34L44 20V78H-44Z"), HEAD: add(rr(-34, -55, 68, 48, 9)), TUBE: add(rr(-28, -49, 46, 36, 10)), CIRCLE: add(circ(16)), COIL: add("M-9 0A9 6 0 1 0 9 0A9 6 0 1 0 -9 0Z"), HALFEYE: add("M4.5 0A4.5 4.5 0 0 1 -4.5 0Z"), SPIN: add((() => { let d = ""; for (let i = 0; i <= 16; i++) { const a = 4.8 * i / 16; d += (i ? "L" : "M") + 4.5 * Math.cos(a) + " " + 4.5 * Math.sin(a); } return d; })()) };
const chars = Object.keys(GL), gl = chars.map(c => [c.charCodeAt(0), GL[c][0] ? add(GL[c][0].replace(/([A-Z])/g, " $1 ").replace(/-/g, " -")) : -1, Math.round(GL[c][1] * 64)]).sort((a, b) => a[0] - b[0]);
const A = (t, n, a, per = 24) => `static const ${t} ${n}[] = {\n  ${a.map((v, i) => v + "," + ((i + 1) % per ? "" : "\n  ")).join("")}\n};\n`;
let o = `// Written by make_art.mjs from mockups/creature/screen.js, the locked screen: do not edit.\n// Original artwork. SPDX-License-Identifier: AGPL-3.0-only. Copyright (C) 2026 Sample Found\n#pragma once\n#include <stdint.h>\nnamespace art {\nstruct sub_t { uint16_t first, n, closed; };\nstruct shape_t { uint16_t first, n; };\nstruct glyph_t { int16_t ch, shape, wide; };\n`;
o += "// x, y pairs in 64ths\n" + A("int16_t", "PT", pts) + "static const sub_t SUB[] = {\n  " + subs.map(s => `{${s}}`).join(",") + "\n};\nstatic const shape_t SHAPE[] = {\n  " + shapes.map(s => `{${s}}`).join(",") + "\n};\n";
o += A("uint8_t", "BOOT", boots) + A("uint8_t", "TOOL", tools) + A("uint8_t", "HAT", hats) + A("uint8_t", "TRUNK", T5) + "enum { " + Object.entries(one).map(([k, v]) => `${k} = ${v}`).join(", ") + " };\n";
o += `enum { GLYPHS = ${gl.length} };\nstatic const glyph_t GLYPH[] = {\n  ${gl.map(g => `{${g}}`).join(",")}\n};\n`;
const words = (n, w) => `static const char ${n}[][${Math.max(...w.map(s => s.length)) + 1}] = {${w.map(s => `"${s.toLowerCase()}"`).join(",")}};\nenum { ${n}_N = ${w.length} };\n`; o += words("ADJ", NAME_ADJ) + words("NOUN", NAME_NOUN);
o += "// a sine, 16384 = 1, 1024 steps a turn\n" + A("int16_t", "SINE", Array.from({ length: 1024 }, (_, i) => Math.round(16384 * Math.sin(i * Math.PI / 512))));
o += "// how much a line covers a pixel, by the squared distance in 16ths: the root, in 16ths of 16ths\n" + A("uint8_t", "ROOT", Array.from({ length: 4097 }, (_, i) => Math.min(255, Math.round(Math.sqrt(i) * 4))));
o += "// the root of the sine of half a turn, 256 = 1: how far lightning strays along its way\n" + A("uint16_t", "STRAY", Array.from({ length: 65 }, (_, i) => Math.round(256 * Math.sqrt(Math.max(0, Math.sin(Math.PI * i / 64))))));
fs.writeFileSync(path.join(here, "art.h"), o + "}\n"); console.log(`${shapes.length} shapes, ${pts.length / 2} points, ${o.length} characters`);
