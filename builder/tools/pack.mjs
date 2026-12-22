import fs from "node:fs";
import path from "node:path";
const [, , out, tools, sysroot] = process.argv;
const files = ["cc1", "cc1plus", "as", "ld", "ar", "objcopy", "bin2s", "grit", "ndstool"].map((t) => [`${t}.wasm`, path.join(tools, `${t}.wasm`)]);
const walk = (dir, to) => {
  for (const e of fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => (a.name < b.name ? -1 : 1))) {
    if (e.isDirectory()) walk(path.join(dir, e.name), `${to}/${e.name}`);
    else files.push([`${to}/${e.name}`, path.join(dir, e.name)]);
  }
};
walk(sysroot, "/opt/devkitpro");
const bytes = files.map(([, from]) => fs.readFileSync(from));
const index = Buffer.from(JSON.stringify(files.map(([to], i) => [to, bytes[i].length])));
const size = Buffer.alloc(4);
size.writeUInt32LE(index.length);
fs.writeFileSync(out, Buffer.concat([size, index, ...bytes]));
