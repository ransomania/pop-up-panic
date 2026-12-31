// SPDX-License-Identifier: GPL-3.0-only
// What came out of the build: the installer's own checks on its package, the sizes, and the sound's loop as compiled for the FM-1.
//   node tools/check_build.mjs PACKAGE.fwsc build.log tessera/build/melodee.dis
import { readFileSync } from "node:fs";
import { Package, productOf, logicalImage } from "../web/fm1pkg.js";
const [pkg, log, dis] = process.argv.slice(2), note = (t, s) => console.log(`::notice title=${t}::${s.replace(/%/g, "%25").replace(/\n/g, "%0A")}`);
const raw = new Uint8Array(readFileSync(pkg)); new Package(raw);
if (productOf(raw) !== "FM-1_767") throw new Error("identity " + productOf(raw));
const has = (s) => Buffer.from(raw).includes(s);
if (!has("FELUCCA-LOADER-1")) throw new Error("no update loader");
note("Package", `${raw.length} B, FM-1_767, image ${logicalImage(raw).length} B, loader in it`);
const t = readFileSync(log, "utf8"); note("Log", t.split("\n").filter((l) => /warning|image|arena|\bRAM\b|pool|loader |app |package|FAIL|free/i.test(l)).slice(0, 40).map((l) => l.slice(0, 200)).join("\n"));
// syn_run: how long it is, what it divides, and what it calls. It may call nothing: the rest is in the flash
const f = {}; let at = ""; for (const l of readFileSync(dis, "utf8").split("\n")) { const m = /^([A-Za-z_][\w.]*):$/.exec(l); if (m && !m[1].startsWith(".")) f[at = m[1]] = []; else if (/^\s*[0-9a-f]+:\s/.test(l) && at) f[at].push(l.trim()); }
const run = f.syn_run; if (!run) throw new Error("no syn_run in the listing");
const calls = run.filter((l) => /\bcall\b/.test(l)), div = run.filter((l) => /\/|fdiv/.test(l.replace(/<[^>]*>/, "")));
note("syn_run", `${run.length} instructions, ${div.length} divides, ${calls.length} calls\nfrom ${run[0]}\n${[...calls, ...div].join("\n")}`);
note("syn_run listing", run.map((l) => l.replace(/^([0-9a-f]+):\s+(?:[0-9a-f]{2} )+\s*/, "$1 ")).join("\n").slice(0, 30000));
