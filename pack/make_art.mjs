// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Writes art.h: every fixed shape of the locked screen (mockups/creature/screen.js) as points, in 64ths of a pixel, so
// the pack draws the same creature. It runs the mockup's own drawing code and takes down the paths it asks for.
import fs from "node:fs"; import vm from "node:vm"; import path from "node:path"; import { fileURLToPath } from "node:url"; import { add, pts, shapes, subs, table as A } from "./paths.mjs";
const here = path.dirname(fileURLToPath(import.meta.url)), M = path.join(here, "../mockups/creature");
class P2 { constructor(d) { this.d = d || ""; } }
const ctx = { Path2D: P2, atob, console, Math, BigInt }; vm.createContext(ctx);
vm.runInContext(["engine-data.js", "engine.js", "screen.js"].map(f => fs.readFileSync(path.join(M, f), "utf8")).join("\n") + "\nthis.out={Screen,GL,NAME_ADJ,NAME_NOUN};", ctx);
const { Screen, GL, NAME_ADJ, NAME_NOUN } = ctx.out;
const seen = []; const S = Object.create(Screen.prototype); S.g = new Proxy({}, { get: () => () => {}, set: () => true }); S.f = 0; S.path = d => seen.push(d); S.line = () => {}; S.stripes = () => {}; S.at = (x, y, r, fn) => fn();
const grab = fn => { seen.length = 0; fn(); return seen.slice(); };
const boots = [], tools = [], hats = []; for (let k = 0; k < 7; k++) { boots.push(add(grab(() => S.boot(k, 0, "x"))[0])); tools.push(add(grab(() => S.tool(k, 0, "x"))[0])); }
const cym = grab(() => S.hat(0, 0, "x", 0)), brim = add(cym[0]), top = add("M-24 0Q0-8 24 0Q0 3-24 0Z"); hats.push(top); for (let k = 1; k < 7; k++) hats.push(add(grab(() => S.hat(k, 0, "x", 0))[0]));
const src = fs.readFileSync(path.join(M, "screen.js"), "utf8"), T5 = JSON.parse(src.match(/const T5 = (\[.*?\]),/s)[1]).map(add);
const rr = (x, y, w, h, r) => `M${x + r} ${y}H${x + w - r}A${r} ${r} 0 0 1 ${x + w} ${y + r}V${y + h - r}A${r} ${r} 0 0 1 ${x + w - r} ${y + h}H${x + r}A${r} ${r} 0 0 1 ${x} ${y + h - r}V${y + r}A${r} ${r} 0 0 1 ${x + r} ${y}Z`, circ = r => `M${-r} 0A${r} ${r} 0 1 0 ${r} 0A${r} ${r} 0 1 0 ${-r} 0Z`;
const one = { BRIM: brim, SHOE: add("M221 158V166H238Q237 160 232 158Z"), HIP: add("M224 130Q240 120 256 130Q240 138 224 130Z"), PATCH: add("M0 104h11v11h-11Z"), SNAREDRUM: add("M-17-6H17V6H-17Z"), TAG: add("M-44 20L-34 8H34L44 20V78H-44Z"), HEAD: add(rr(-34, -55, 68, 48, 9)), TUBE: add(rr(-28, -49, 46, 36, 10)), CIRCLE: add(circ(16)), COIL: add("M-9 0A9 6 0 1 0 9 0A9 6 0 1 0 -9 0Z"), HALFEYE: add("M4.5 0A4.5 4.5 0 0 1 -4.5 0Z"), SPIN: add((() => { let d = ""; for (let i = 0; i <= 16; i++) { const a = 4.8 * i / 16; d += (i ? "L" : "M") + 4.5 * Math.cos(a) + " " + 4.5 * Math.sin(a); } return d; })()) };
const chars = Object.keys(GL), gl = chars.map(c => [c.charCodeAt(0), GL[c][0] ? add(GL[c][0].replace(/([A-Z])/g, " $1 ").replace(/-/g, " -")) : -1, Math.round(GL[c][1] * 64)]).sort((a, b) => a[0] - b[0]);
let o = `// Written by make_art.mjs from mockups/creature/screen.js, the locked screen: do not edit.\n// Original artwork. SPDX-License-Identifier: AGPL-3.0-only. Copyright (C) 2026 Sample Found\n#pragma once\n#include <stdint.h>\nnamespace art {\nstruct sub_t { uint16_t first, n, closed; };\nstruct shape_t { uint16_t first, n; };\nstruct glyph_t { int16_t ch, shape, wide; };\n`;
o += "// x, y pairs in 64ths\n" + A("int16_t", "PT", pts) + "static const sub_t SUB[] = {\n  " + subs.map(s => `{${s}}`).join(",") + "\n};\nstatic const shape_t SHAPE[] = {\n  " + shapes.map(s => `{${s}}`).join(",") + "\n};\n";
o += A("uint8_t", "BOOT", boots) + A("uint8_t", "TOOL", tools) + A("uint8_t", "HAT", hats) + A("uint8_t", "TRUNK", T5) + "enum { " + Object.entries(one).map(([k, v]) => `${k} = ${v}`).join(", ") + " };\n";
o += `enum { GLYPHS = ${gl.length} };\nstatic const glyph_t GLYPH[] = {\n  ${gl.map(g => `{${g}}`).join(",")}\n};\n`;
const words = (n, w) => `static const char ${n}[][${Math.max(...w.map(s => s.length)) + 1}] = {${w.map(s => `"${s.toLowerCase()}"`).join(",")}};\nenum { ${n}_N = ${w.length} };\n`; o += words("ADJ", NAME_ADJ) + words("NOUN", NAME_NOUN);
o += "// a sine, 16384 = 1, 1024 steps a turn\n" + A("int16_t", "SINE", Array.from({ length: 1024 }, (_, i) => Math.round(16384 * Math.sin(i * Math.PI / 512))));
o += "// how much a line covers a pixel, by the squared distance in 16ths: the root, in 16ths of 16ths\n" + A("uint8_t", "ROOT", Array.from({ length: 4097 }, (_, i) => Math.min(255, Math.round(Math.sqrt(i) * 4))));
o += "// the root of the sine of half a turn, 256 = 1: how far lightning strays along its way\n" + A("uint16_t", "STRAY", Array.from({ length: 65 }, (_, i) => Math.round(256 * Math.sqrt(Math.max(0, Math.sin(Math.PI * i / 64))))));
fs.writeFileSync(path.join(here, "art.h"), o + "}\n"); console.log(`${shapes.length} shapes, ${pts.length / 2} points, ${o.length} characters`);
