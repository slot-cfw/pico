import test from "node:test";
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { execFileSync } from "node:child_process";
import fs from "node:fs";
import { applyEdit, editsFromPatch, fetchSource, pickWorkers, runJob, runPlan, toJobs, unpack, unxz, BuildError } from "../page/engine.mjs";
import { strip } from "../edits.mjs";

const bytes = (s) => new TextEncoder().encode(s);
const text = (b) => new TextDecoder().decode(b);
const sha = (b) => createHash("sha256").update(b).digest("hex");
const answer = (body, status = 200) => new Response(body, { status });

const patch = `diff --git a/code/a.c b/code/a.c
index 1..2 100644
--- a/code/a.c
+++ b/code/a.c
@@ -1,4 +1,5 @@
 one
-two
+TWO
+more
 three
 four
@@ -8,2 +9,3 @@ tail
 eight
+after
 nine
diff --git a/code/new.c b/code/new.c
new file mode 100644
--- /dev/null
+++ b/code/new.c
@@ -0,0 +1,2 @@
+int x;
+int y;
`;

test("a patch becomes edits that carry only the added lines", () => {
  const edits = editsFromPatch(patch);
  assert.deepEqual(edits.map((e) => [e.path, e.isNew]), [["code/a.c", false], ["code/new.c", true]]);
  assert.deepEqual(edits[0].ops, [{ at: 1, del: 1, ins: ["TWO", "more"] }, { at: 8, del: 0, ins: ["after"] }]);
  assert.ok(!JSON.stringify(edits).includes("three"));
});

test("edits rebuild the patched files", () => {
  const [a, b] = editsFromPatch(patch);
  const before = "one\ntwo\nthree\nfour\nfive\nsix\nseven\neight\nnine\n";
  assert.equal(text(applyEdit(bytes(before), a)), "one\nTWO\nmore\nthree\nfour\nfive\nsix\nseven\neight\nafter\nnine\n");
  assert.equal(text(applyEdit(undefined, b)), "int x;\nint y;\n");
});

test("a stripped patch keeps the edits and none of the original lines", () => {
  const stripped = strip(patch);
  assert.deepEqual(editsFromPatch(stripped), editsFromPatch(patch));
  assert.equal(strip(stripped), stripped);
  for (const word of ["one", "two", "three", "four", "tail", "eight", "nine"]) assert.ok(!stripped.includes(word), word);
  assert.ok(stripped.includes("@@ -2,1 +2,2 @@\n-\n+TWO\n+more\n@@ -8,0 +10,1 @@\n+after\n"));
});

test("a patch that cannot be stripped safely is refused", () => {
  assert.throws(() => strip(patch + "\\ No newline at end of file\n"));
  assert.throws(() => strip("diff --git a/a b/b\nrename from a\nrename to b\n"));
  assert.throws(() => strip("diff --git a/a b/a\ndeleted file mode 100644\n"));
  assert.throws(() => strip(""));
});

test("packed files come back with their names", () => {
  const index = bytes(JSON.stringify([["/a", 2], ["/b", 3]]));
  const head = Buffer.alloc(4);
  head.writeUInt32LE(index.length);
  const files = unpack(new Uint8Array(Buffer.concat([head, index, Buffer.from("hiyou")])));
  assert.deepEqual([...files].map(([p, d]) => [p, text(d)]), [["/a", "hi"], ["/b", "you"]]);
});

const decoder = new URL("../../build/gba-tools/out/unxz.wasm", import.meta.url);
const packed = (b) => new Uint8Array(execFileSync("xz", ["--check=crc32", "-c"], { input: b }));

test("a packed file is restored", { skip: !fs.existsSync(decoder) }, async () => {
  const module = await WebAssembly.compile(fs.readFileSync(decoder));
  const plain = new Uint8Array(3000000).map((_, i) => (i * i) >> 7);
  assert.deepEqual(await unxz(module, packed(plain), plain.length), plain);
});

test("a damaged packed file is refused", { skip: !fs.existsSync(decoder) }, async () => {
  const module = await WebAssembly.compile(fs.readFileSync(decoder));
  const bad = packed(bytes("hello ".repeat(9) + "world"));
  bad[30] ^= 1;
  await assert.rejects(unxz(module, bad, 59), (e) => e.reason === "network");
});

const source = { repos: [{ prefix: "lib/", base: "https://x/lib/" }, { prefix: "", base: "https://x/main/" }], files: [["lib/a b.c", sha("A")], ["m.c", sha("M")]] };

test("source files are fetched from their repository and checked", async () => {
  const asked = [];
  const files = await fetchSource(source, { fetch: async (u) => { asked.push(u); return answer(u.includes("lib") ? "A" : "M"); }, wait: async () => {} });
  assert.deepEqual(asked.sort(), ["https://x/lib/a%20b.c", "https://x/main/m.c"]);
  assert.equal(text(files.get("/w/lib/a b.c")), "A");
});

test("a source file that differs is refused", async () => {
  await assert.rejects(fetchSource(source, { fetch: async () => answer("changed"), wait: async () => {} }), (e) => e instanceof BuildError && e.reason === "source");
});

test("a missing source file is refused without retrying", async () => {
  let n = 0;
  await assert.rejects(fetchSource({ ...source, files: [source.files[0]] }, { fetch: async () => { n++; return answer("", 404); }, wait: async () => {} }), (e) => e.reason === "source");
  assert.equal(n, 1);
});

test("a dropped connection is retried, then reported", async () => {
  let n = 0;
  const flaky = async (u) => { if (n++ < 2) throw new TypeError("network"); return answer(u.includes("lib") ? "A" : "M"); };
  assert.equal((await fetchSource(source, { fetch: flaky, wait: async () => {} })).size, 2);
  await assert.rejects(fetchSource(source, { fetch: async () => { throw new TypeError("network"); }, wait: async () => {} }), (e) => e.reason === "network");
});

test("a rate limit is reported as one", async () => {
  await assert.rejects(fetchSource(source, { fetch: async () => answer("", 429), wait: async () => {} }), (e) => e.reason === "busy");
});

test("compile steps run together and everything else in order", () => {
  const s = (tool) => ({ tool });
  const phases = toJobs([s("cc1"), s("as"), s("cc1plus"), s("as"), s("ar"), s("cc1"), s("as"), s("ld")]);
  assert.deepEqual(phases.map((p) => p.length), [2, 1, 1, 1]);
});

const step = (tool, out) => ({ tool, cwd: "/w", args: [], out: [out] });
const fakeWorker = (seen, broken) => () => {
  const w = { files: new Map(), terminate() { seen.ended = (seen.ended || 0) + 1; } };
  w.postMessage = (m) => queueMicrotask(() => {
    if (m.init) return w.onmessage({ data: { ready: true } });
    if (m.files) { for (const [p, d] of m.files) w.files.set(p, d); return; }
    if (broken) return w.onmessage({ data: { error: "out of memory" } });
    seen.runs = [...(seen.runs || []), [m.job.at(-1).out[0], [...w.files.keys()].sort()]];
    w.onmessage({ data: { done: [[m.job.at(-1).out[0], bytes("x")]] } });
  });
  seen.made = (seen.made || 0) + 1;
  return w;
};
const plan = [step("cc1", "/t1"), step("as", "/1.o"), step("cc1", "/t2"), step("as", "/2.o"), step("cc1", "/t3"), step("as", "/3.o"), step("ld", "/out")];

test("later phases see what earlier ones made", async () => {
  const seen = {}, steps = [];
  const files = await runPlan(plan, new Map([["/src", bytes("s")]]), { workers: 2, spawn: fakeWorker(seen), onStep: (n, all) => steps.push([n, all]) });
  assert.ok(files.has("/out"));
  assert.deepEqual(seen.runs.at(-1), ["/out", ["/1.o", "/2.o", "/3.o", "/src"]]);
  assert.deepEqual(steps.at(-1), [4, 4]);
  assert.equal(seen.ended, seen.made);
});

test("a failed tool stops the build and every worker", async () => {
  const seen = {};
  await assert.rejects(runPlan(plan, new Map(), { workers: 2, spawn: fakeWorker(seen, true), onStep() {} }), (e) => e.reason === "build");
  assert.equal(seen.ended, seen.made);
});

test("phones and small computers get fewer workers", () => {
  assert.equal(pickWorkers({ hardwareConcurrency: 10 }), 4);
  assert.equal(pickWorkers({ hardwareConcurrency: 4 }), 2);
  assert.equal(pickWorkers({ hardwareConcurrency: 10, deviceMemory: 4 }), 2);
  assert.equal(pickWorkers({ hardwareConcurrency: 8, deviceMemory: 2 }), 1);
  assert.equal(pickWorkers({ hardwareConcurrency: 6, maxTouchPoints: 5 }), 1);
  assert.equal(pickWorkers({}), 1);
});

test("a tool that cannot start is reported", { timeout: 5000 }, async (t) => {
  t.mock.method(WebAssembly, "instantiate", async () => { throw new RangeError("out of memory"); });
  const factory = ({ instantiateWasm }) => new Promise((ok) => instantiateWasm({}, () => ok({})));
  const job = [{ tool: "ar", args: [], cwd: "/w", out: [] }];
  await assert.rejects(Promise.race([
    runJob({ ar: { factory, module: null } }, job, new Map()),
    new Promise((ok) => setTimeout(ok, 1000)),
  ]), /out of memory/);
});
