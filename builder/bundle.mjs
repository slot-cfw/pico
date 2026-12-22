import fs from "node:fs";
import path from "node:path";
import { createHash } from "node:crypto";
import { gzipSync } from "node:zlib";
import { TOOLS, editsFromPatch } from "./page/engine.mjs";

const [toolsDir, out] = process.argv.slice(2).map((p) => path.resolve(p));
if (!out) throw new Error("usage: node builder/bundle.mjs TOOLS OUT");
const here = import.meta.dirname;
const read = (p) => fs.readFileSync(path.join(here, p));
const files = {};

for (const name of TOOLS) {
  files[`${name}.js`] = fs.readFileSync(path.join(toolsDir, "tools", `${name}.cjs`));
  files[`${name}.bin`] = gzipSync(fs.readFileSync(path.join(toolsDir, "tools", `${name}.wasm`)), { level: 9 });
}

const index = [], parts = [];
const root = path.join(toolsDir, "sysroot");
for (const name of fs.readdirSync(root, { recursive: true }).sort()) {
  const p = path.join(root, name);
  if (!fs.statSync(p).isFile()) continue;
  const bytes = fs.readFileSync(p);
  index.push(["/opt/devkitpro/" + name, bytes.length]);
  parts.push(bytes);
}
const head = Buffer.from(JSON.stringify(index));
const size = Buffer.alloc(4);
size.writeUInt32LE(head.length);
files["sysroot.bin"] = gzipSync(Buffer.concat([size, head, ...parts]), { level: 9 });

files["plan.bin"] = gzipSync(read("plan.json"), { level: 9 });
files["source.bin"] = gzipSync(read("source.json"), { level: 9 });
const patch = read("../spike/launch-test/patches/gbarunner3-exit.edits").toString();
files["edits.bin"] = gzipSync(JSON.stringify(editsFromPatch(patch)), { level: 9 });
files["engine.mjs"] = read("page/engine.mjs");
files["worker.js"] = read("page/worker.js");

const hash = createHash("sha256");
for (const name of Object.keys(files).sort()) hash.update(name).update(files[name]);
const version = hash.digest("hex").slice(0, 12);

const assets = path.join(out, "assets/builder");
fs.rmSync(assets, { recursive: true, force: true });
fs.mkdirSync(path.join(assets, version), { recursive: true });
for (const [name, bytes] of Object.entries(files)) fs.writeFileSync(path.join(assets, version, name), bytes);
const sizes = Object.fromEntries(Object.entries(files).filter(([n]) => n.endsWith(".bin")).map(([n, b]) => [n, b.length]));
fs.writeFileSync(path.join(assets, "manifest.json"), JSON.stringify({ version, files: sizes }));
fs.cpSync(path.join(toolsDir, "licenses"), path.join(assets, "licenses"), { recursive: true });
for (const name of ["main.mjs", "builder.css"]) fs.copyFileSync(path.join(here, "page", name), path.join(assets, name));
for (const name of ["builder.md", "builder-tools.md"]) fs.copyFileSync(path.join(here, "page", name), path.join(out, name));
const total = Object.values(files).reduce((a, b) => a + b.length, 0);
console.log(version, (total / 1e6).toFixed(1), "MB");
