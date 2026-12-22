import fs from "node:fs";
import path from "node:path";
import { execFileSync } from "node:child_process";
import { applyEdit, editsFromPatch } from "./page/engine.mjs";

export function strip(patch) {
  const refused = /^(\\|rename |copy |deleted file|old mode|Binary files|GIT binary)/m.exec(patch);
  if (refused) throw new Error(`cannot store "${refused[0].trim()}"`);
  const edits = editsFromPatch(patch);
  if (!edits.length) throw new Error("no changes");
  const out = [];
  for (const { path: name, isNew, ops } of edits) {
    out.push(`diff --git a/${name} b/${name}`);
    if (isNew) out.push("new file mode 100644");
    out.push(isNew ? "--- /dev/null" : `--- a/${name}`, `+++ b/${name}`);
    let moved = 0;
    for (const { at, del, ins } of ops) {
      out.push(`@@ -${at + (del ? 1 : 0)},${del} +${at + moved + (ins.length ? 1 : 0)},${ins.length} @@`);
      out.push(...Array(del).fill("-"), ...ins.map((l) => "+" + l));
      moved += ins.length - del;
    }
  }
  return out.join("\n") + "\n";
}

if (process.argv[1] === import.meta.filename) {
  const [command, source, file] = process.argv.slice(2);
  const git = (...args) => execFileSync("git", ["-C", source, ...args], { maxBuffer: 1 << 28 });
  if (command === "make" && file) {
    fs.writeFileSync(file, strip(git("diff", "--no-ext-diff", "--no-color", "--no-renames", "HEAD").toString()));
  } else if (command === "apply" && file) {
    if (git("status", "--porcelain").length) throw new Error("the source tree has changes");
    for (const edit of editsFromPatch(fs.readFileSync(file).toString())) {
      const target = path.join(source, edit.path);
      fs.writeFileSync(target, applyEdit(edit.isNew ? undefined : fs.readFileSync(target), edit));
    }
  } else {
    throw new Error("usage: node builder/edits.mjs make|apply SOURCE FILE");
  }
}
