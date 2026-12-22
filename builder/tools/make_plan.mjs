import fs from "node:fs";
const [, , tracePath, outPath] = process.argv;
function split(line) {
  const out = [];
  let cur = "", on = false, q = false;
  for (let i = 0; i < line.length; i++) {
    const c = line[i];
    if (c === "\\") { cur += line[++i]; on = true; }
    else if (c === '"') { q = !q; on = true; }
    else if (c === " " && !q) { if (on) out.push(cur); cur = ""; on = false; }
    else { cur += c; on = true; }
  }
  if (on) out.push(cur);
  return out;
}
const abs = (cwd, p) => (p.startsWith("/") ? p : cwd + "/" + p);
const steps = [];
let cwd = "/", lastBin2s = null;
for (const line of fs.readFileSync(tracePath, "utf8").split("\n")) {
  if (line.startsWith("@@CWD ")) { cwd = line.slice(6); continue; }
  const tool = line.startsWith("@@TOOL ") || line.startsWith(" /opt/");
  if (!tool) continue;
  const a = split(line.replace(/^@@TOOL /, "").trim());
  let name = a.shift().split("/").pop().replace("arm-none-eabi-", "").replace("gcc-ar", "ar").replace("collect2", "ld");
  let args = a, out, stdout;
  const after = (f) => abs(cwd, args[args.indexOf(f) + 1]);
  if (["cc1", "cc1plus", "as", "ld"].includes(name)) out = [after("-o")];
  if (name === "ar") out = [abs(cwd, args[1])];
  if (name === "objcopy" || name === "cp") out = [abs(cwd, args.at(-1))];
  if (name === "ndstool") out = [abs(cwd, args[1])];
  if (name === "grit") { const b = args.at(-1).slice(2); out = [abs(cwd, b + ".s"), abs(cwd, b + ".h")]; }
  if (name === "bin2s") { out = [after("-H")]; stdout = "/tmp/bin2s.s"; }
  args = args.map((x) => (x.startsWith("/tmp/tmp.") ? "/tmp/bin2s.s" : x));
  steps.push({ tool: name, cwd, args, out, ...(stdout ? { stdout } : {}) });
}
fs.writeFileSync(outPath, JSON.stringify(steps));
const n = {};
for (const s of steps) n[s.tool] = (n[s.tool] || 0) + 1;
console.log(n);
