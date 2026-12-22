import fs from "node:fs";
import path from "node:path";
import { createHash } from "node:crypto";
import { TOOLS, editsFromPatch } from "./page/engine.mjs";

const [toolsDir, out] = process.argv.slice(2).map((p) => path.resolve(p));
if (!out) throw new Error("usage: node builder/bundle.mjs TOOLS OUT");
const here = import.meta.dirname;
const read = (p) => fs.readFileSync(path.join(here, p));
const files = {};

const tool = (p) => fs.readFileSync(path.join(toolsDir, p));

for (const name of TOOLS) files[`${name}.js`] = tool(`tools/${name}.js`);
files["pack.xz"] = tool("pack.xz");
files["unxz.wasm"] = tool("unxz.wasm");
files["plan.json"] = read("plan.json");
files["source.json"] = read("source.json");
const patch = read("../spike/launch-test/patches/gbarunner3-exit.edits").toString();
files["edits.json"] = Buffer.from(JSON.stringify(editsFromPatch(patch)));
files["engine.mjs"] = read("page/engine.mjs");
files["worker.js"] = Buffer.from(files["engine.mjs"].toString().replace(/^export /gm, "") + read("page/worker.js"));

const hash = createHash("sha256");
for (const name of Object.keys(files).sort()) hash.update(name).update(files[name]);
const version = hash.digest("hex").slice(0, 12);

const assets = path.join(out, "assets/builder");
fs.rmSync(assets, { recursive: true, force: true });
fs.mkdirSync(path.join(assets, version), { recursive: true });
for (const [name, bytes] of Object.entries(files)) fs.writeFileSync(path.join(assets, version, name), bytes);
fs.writeFileSync(path.join(assets, "manifest.json"), JSON.stringify({ version, packed: files["pack.xz"].length, size: +tool("pack.size") }));
fs.cpSync(path.join(toolsDir, "licenses"), path.join(assets, "licenses"), { recursive: true });
fs.copyFileSync(path.join(here, "../licenses/pico-loader.txt"), path.join(assets, "licenses/pico-loader.txt"));
for (const name of ["main.mjs", "builder.css"]) fs.copyFileSync(path.join(here, "page", name), path.join(assets, name));
for (const name of ["builder.md", "builder-tools.md"]) fs.copyFileSync(path.join(here, "page", name), path.join(out, name));
const total = Object.values(files).reduce((a, b) => a + b.length, 0);
console.log(version, (total / 1e6).toFixed(1), "MB");
