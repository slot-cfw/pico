const REPORT = "https://github.com/slot-cfw/pico/issues";
const MESSAGES = {
  old: "This browser is too old for the Builder. Use an up-to-date Chrome, Edge, Firefox or Safari.",
  network: "The download stopped. Check your internet connection and try again.",
  busy: "GitHub is limiting downloads right now. Wait a while and try again.",
  source: "GBARunner3 on GitHub has changed, so the Builder can't use it.",
  build: "The build failed. Update your browser, close other tabs and try again.",
  result: "The finished file isn't right, so it wasn't saved. Try again.",
};
const SHARE = { tools: 0.25, unpack: 0.05, source: 0.15, build: 0.55 };

const root = document.querySelector("#gba-builder");
const part = (name) => root.querySelector(`[data-builder="${name}"]`);
const [make, save, bar, status, problem] = ["make", "save", "bar", "status", "problem"].map(part);
let lock = null, building = false;

const show = (state) => { root.dataset.state = state; };
const progress = (from, share, label) => {
  const at = Math.round((from + share) * 100);
  bar.value = at;
  bar.textContent = `${at}%`;
  if (status.textContent !== label) status.textContent = label;
};

async function stayAwake() {
  if (!building || document.visibilityState !== "visible") return;
  const fresh = await navigator.wakeLock?.request("screen").catch(() => null);
  if (building && (!lock || lock.released)) lock = fresh;
  else fresh?.release();
}

async function download(url, onBytes) {
  const answer = await fetch(url);
  if (!answer.ok) throw new Error(`${answer.status} ${url}`);
  const parts = [];
  const reader = answer.body.getReader();
  for (let r = await reader.read(); !r.done; r = await reader.read()) {
    parts.push(r.value);
    onBytes(r.value.length);
  }
  return new Uint8Array(await new Blob(parts).arrayBuffer());
}

async function build() {
  const here = new URL("./", import.meta.url);
  let engine, manifest, base, pack, json, unxz, got = 0;
  try {
    manifest = await (await fetch(new URL("manifest.json", here), { cache: "no-cache" })).json();
    base = new URL(manifest.version + "/", here);
    const get = async (name) => {
      const answer = await fetch(new URL(name, base));
      if (!answer.ok) throw new Error(`${answer.status} ${name}`);
      return answer;
    };
    [engine, unxz, pack, ...json] = await Promise.all([
      import(new URL("engine.mjs", base)),
      get("unxz.wasm").then((a) => a.arrayBuffer()).then((b) => WebAssembly.compile(b)),
      download(new URL("pack.xz", base), (n) => {
        got += n;
        progress(0, SHARE.tools * Math.min(1, got / manifest.packed), "Downloading the compiler");
      }),
      ...["plan.json", "edits.json", "source.json"].map((n) => get(n).then((a) => a.json())),
    ]);
  } catch (e) {
    throw Object.assign(e, { reason: "network" });
  }
  const [plan, edits, source] = json;
  const spawn = () => new Worker(new URL("worker.js", base));

  progress(SHARE.tools, 0, "Unpacking the compiler");
  const files = new Map(await engine.askOnce(spawn(), { pack, unxz, size: manifest.size }));
  pack = null;
  const ready = SHARE.tools + SHARE.unpack;

  const fetched = await engine.fetchSource(source, {
    onStep: (n, all) => progress(ready, SHARE.source * n / all, "Downloading GBARunner3"),
  });
  for (const [path, bytes] of fetched) files.set(path, bytes);
  for (const edit of edits) files.set("/w/" + edit.path, engine.applyEdit(files.get("/w/" + edit.path), edit));

  let init;
  try {
    init = Object.fromEntries(await Promise.all(engine.TOOLS.map(async (name) =>
      [name, { script: new URL(`${name}.js`, base).href, module: await WebAssembly.compile(files.get(`${name}.wasm`)) }])));
  } catch (e) {
    throw Object.assign(e, { reason: "build" });
  }
  for (const name of engine.TOOLS) files.delete(`${name}.wasm`);

  await engine.runPlan(plan, files, {
    init,
    workers: engine.pickWorkers(navigator),
    spawn,
    onStep: (n, all) => progress(ready + SHARE.source, SHARE.build * n / all, "Building GBARunner3.nds"),
  });
  const nds = files.get("/w/code/bootstrap/GBARunner3.nds");
  if (!nds || (await engine.sha256(nds)) !== source.expected) throw Object.assign(new Error("unexpected result"), { reason: "result" });
  return nds;
}

function fail(reason) {
  problem.textContent = MESSAGES[reason] ?? MESSAGES.build;
  if (reason === "source") {
    const link = Object.assign(document.createElement("a"), { href: REPORT, textContent: "Report it on GitHub" });
    problem.append(" ", link, ".");
  }
  make.textContent = "Try again";
  show("failed");
}

make.addEventListener("click", async () => {
  building = true;
  progress(0, 0, "Downloading the compiler");
  show("working");
  stayAwake();
  try {
    const nds = await build();
    save.href = URL.createObjectURL(new Blob([nds], { type: "application/octet-stream" }));
    show("done");
    save.focus();
  } catch (e) {
    console.error(e);
    fail(e.reason);
  } finally {
    building = false;
    lock?.release();
    lock = null;
  }
});
document.addEventListener("visibilitychange", stayAwake);

if (typeof Worker === "undefined" || typeof WebAssembly === "undefined" || !globalThis.crypto?.subtle) {
  fail("old");
  make.hidden = true;
} else show("ready");
