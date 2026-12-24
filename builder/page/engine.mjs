export class BuildError extends Error {
  constructor(reason, detail) {
    super(detail);
    this.reason = reason;
  }
}

export const TOOLS = ["cc1", "cc1plus", "as", "ld", "ar", "objcopy", "bin2s", "grit", "ndstool"];

export async function sha256(bytes) {
  const digest = new Uint8Array(await crypto.subtle.digest("SHA-256", bytes));
  return [...digest].map((x) => x.toString(16).padStart(2, "0")).join("");
}

export async function unxz(module, packed, size) {
  const { exports } = await WebAssembly.instantiate(module);
  const { memory, unxz: run, __heap_base: base } = exports;
  const from = base.value, to = from + packed.length;
  const missing = to + size - memory.buffer.byteLength;
  if (missing > 0) memory.grow(Math.ceil(missing / 65536));
  new Uint8Array(memory.buffer).set(packed, from);
  if (run(from, packed.length, to, size) !== size) throw new BuildError("network", "the tools did not download correctly");
  return new Uint8Array(memory.buffer, to, size);
}

export function unpack(pack) {
  const size = new DataView(pack.buffer, pack.byteOffset).getUint32(0, true);
  const files = new Map();
  let at = 4 + size;
  for (const [path, length] of JSON.parse(new TextDecoder().decode(pack.subarray(4, at)))) {
    files.set(path, pack.slice(at, at + length));
    at += length;
  }
  return files;
}

export function editsFromPatch(patch) {
  const edits = [];
  let file, op, line, inside = false;
  for (const l of patch.split("\n")) {
    const hunk = /^@@ -(\d+)(?:,(\d+))? \+/.exec(l);
    if (l.startsWith("diff --git ")) {
      file = { path: l.slice(l.lastIndexOf(" b/") + 3), isNew: false, ops: [] };
      edits.push(file);
      inside = false;
    } else if (hunk) {
      line = hunk[2] === "0" ? +hunk[1] : +hunk[1] - 1;
      op = null;
      inside = true;
    } else if (!inside) {
      if (l.startsWith("new file")) file.isNew = true;
    } else if (l.startsWith(" ")) {
      line++;
      op = null;
    } else if (l.startsWith("-") || l.startsWith("+")) {
      if (!op) file.ops.push((op = { at: line, del: 0, ins: [] }));
      if (l[0] === "-") { op.del++; line++; } else op.ins.push(l.slice(1));
    }
  }
  return edits;
}

export function applyEdit(bytes, edit) {
  const lines = edit.isNew ? [""] : new TextDecoder().decode(bytes).split("\n");
  for (const op of [...edit.ops].reverse()) lines.splice(op.at, op.del, ...op.ins);
  return new TextEncoder().encode(lines.join("\n"));
}

const pause = (ms) => new Promise((done) => setTimeout(done, ms));

export async function fetchSource(source, { fetch: get = (u) => fetch(u), wait = pause, onStep = () => {}, together = 16 } = {}) {
  const files = new Map();
  const left = [...source.files];
  let done = 0;
  const one = async ([path, want]) => {
    const repo = source.repos.find((r) => path.startsWith(r.prefix));
    const url = repo.base + path.slice(repo.prefix.length).split("/").map(encodeURIComponent).join("/");
    for (let tries = 0; ; tries++) {
      let reason = "network", detail;
      try {
        const answer = await get(url);
        if (answer.ok) {
          const bytes = new Uint8Array(await answer.arrayBuffer());
          if ((await sha256(bytes)) !== want) throw new BuildError("source", `${path} is not the expected file`);
          files.set("/w/" + path, bytes);
          onStep(++done, source.files.length);
          return;
        }
        detail = `${answer.status} ${path}`;
        if (answer.status === 429 || answer.status === 403) reason = "busy";
        else if (answer.status < 500) throw new BuildError("source", detail);
      } catch (e) {
        if (e instanceof BuildError) throw e;
        detail = `${e.message} ${path}`;
      }
      if (tries === 4) throw new BuildError(reason, detail);
      await wait(500 * 2 ** tries);
    }
  };
  let failed = false;
  await Promise.all(Array.from({ length: together }, async () => {
    while (left.length && !failed) await one(left.shift()).catch((e) => { failed = true; throw e; });
  }));
  return files;
}

export function toJobs(plan) {
  const phases = [];
  let batch = null;
  for (let i = 0; i < plan.length; i++) {
    if (plan[i].tool.startsWith("cc1") && plan[i + 1]?.tool === "as") {
      if (!batch) phases.push((batch = []));
      batch.push([plan[i], plan[++i]]);
    } else {
      batch = null;
      phases.push([[plan[i]]]);
    }
  }
  return phases;
}

export function pickWorkers({ hardwareConcurrency = 1, deviceMemory, maxTouchPoints = 0 }) {
  if (deviceMemory ? deviceMemory < 4 : maxTouchPoints > 1) return 1;
  return Math.max(1, Math.min(deviceMemory === 4 ? 2 : 4, Math.floor(hardwareConcurrency / 2)));
}

const ask = (w, message) => new Promise((ok, no) => {
  w.onmessage = ({ data }) => (data.error ? no(new BuildError(data.reason ?? "build", data.error)) : ok(data.done));
  w.onerror = (e) => no(new BuildError("build", e.message));
  w.postMessage(message);
});

export async function askOnce(worker, message) {
  try {
    return await ask(worker, message);
  } finally {
    worker.terminate();
  }
}

export async function runPlan(plan, files, { workers, spawn, init = {}, onStep }) {
  const phases = toJobs(plan);
  const total = phases.reduce((n, p) => n + p.length, 0);
  const live = new Set();
  let done = 0, failed = false;
  const start = async () => {
    const w = spawn();
    live.add(w);
    await ask(w, { init });
    w.postMessage({ files: [...files] });
    return w;
  };
  const crew = Array.from({ length: workers }, () => null);
  try {
    for (const phase of phases) {
      const queue = [...phase], results = [];
      await Promise.all(crew.map(async (w, i) => {
        while (queue.length && !failed) {
          const job = queue.shift();
          if (!w) crew[i] = w = await start();
          results.push(...(await ask(w, { job })));
          onStep(++done, total);
        }
      }).map((p) => p.catch((e) => { failed = true; throw e; })));
      for (const [path, bytes] of results) files.set(path, bytes);
      for (const w of live) w.postMessage({ files: results });
    }
    return files;
  } finally {
    for (const w of live) w.terminate();
  }
}

const clean = (cwd, path) => new URL("file://" + (path.startsWith("/") ? path : cwd + "/" + path)).pathname;
const parent = (path) => path.slice(0, path.lastIndexOf("/"));

async function runTool({ factory, module }, step, files) {
  let text = "", errors = "", stop;
  const stopped = new Promise((_, no) => { stop = no; });
  const tool = await Promise.race([stopped, factory({
    noInitialRun: true,
    thisProgram: step.tool,
    print: (s) => { text += s + "\n"; },
    printErr: (s) => { errors += s + "\n"; },
    instantiateWasm(imports, ok) {
      WebAssembly.instantiate(module, imports).then((instance) => ok(instance, module)).catch(stop);
      return {};
    },
  })]);
  const { FS } = tool;
  const made = new Set(["", "/", "/tmp"]);
  const mkdir = (dir) => {
    if (made.has(dir)) return;
    mkdir(parent(dir));
    if (!FS.analyzePath(dir).exists) FS.mkdir(dir);
    made.add(dir);
  };
  mkdir("/opt/devkitpro/devkitARM/bin");
  mkdir("/opt/devkitpro/devkitARM/libexec/gcc/arm-none-eabi/14.2.0");
  for (const [path, bytes] of files) {
    mkdir(parent(path));
    FS.close(FS.create(path, 0o644));
    const { node } = FS.lookupPath(path);
    node.contents = bytes;
    node.usedBytes = bytes.length;
  }
  mkdir(step.cwd);
  for (const out of step.out) mkdir(parent(clean(step.cwd, out)));
  FS.chdir(step.cwd);
  let code;
  try {
    code = tool.callMain(step.args);
  } catch (e) {
    if (e?.name !== "ExitStatus") throw new Error(`${step.tool}: ${e?.message ?? e}\n${errors}`);
    code = e.status;
  }
  if (code) throw new Error(`${step.tool} exited ${code}\n${errors}`);
  const outputs = step.out.map((out) => [FS.lookupPath(out).path, new Uint8Array(FS.readFile(out))]);
  if (step.stdout) outputs.push([step.stdout, new TextEncoder().encode(text)]);
  return outputs;
}

export async function runJob(tools, job, files) {
  const local = new Map(files), result = [];
  for (const step of job) {
    if (step.tool === "cp") {
      const copy = [clean(step.cwd, step.args[1]), local.get(clean(step.cwd, step.args[0]))];
      local.set(...copy);
      result.push(copy);
      continue;
    }
    const seen = step.tool === "as" ? [...local].filter(([p]) => !/\.(h|hpp|a|o)$/.test(p)) : local;
    for (const [path, bytes] of await runTool(tools[step.tool], step, seen)) {
      local.set(path, bytes);
      if (!path.startsWith("/tmp/cc")) result.push([path, bytes]);
    }
  }
  return result;
}
