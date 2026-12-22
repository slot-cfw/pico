import http from "node:http";
import fs from "node:fs";
import path from "node:path";
import { createHash } from "node:crypto";
import { spawn } from "node:child_process";

const [root, fault, secs, ...command] = process.argv.slice(2);
const types = { js: "text/javascript", mjs: "text/javascript", html: "text/html", json: "application/json", css: "text/css", svg: "image/svg+xml", png: "image/png", txt: "text/plain" };
const drive = (fault) => {
  const post = (m) => fetch("/report", { method: "POST", body: JSON.stringify(m) });
  const real = window.fetch;
  let github = 0;
  window.fetch = (u, o) => {
    const at = String(u);
    if (at.includes("githubusercontent")) {
      github++;
      if (fault === "busy") return Promise.resolve(new Response("", { status: 429 }));
      if (fault === "source") return Promise.resolve(new Response("changed"));
      if (fault === "once" && github === 5) return Promise.reject(new TypeError("dropped"));
    }
    if (fault === "network" && at.endsWith("cc1.bin")) return Promise.reject(new TypeError("offline"));
    return real(u, o);
  };
  const box = document.querySelector("#gba-builder");
  const begun = performance.now();
  const seen = [];
  const look = async () => {
    const label = box.dataset.state + ": " + box.querySelector('[data-builder="status"]').textContent;
    if (seen.at(-1) !== label) seen.push(label);
    if (!["done", "failed"].includes(box.dataset.state)) return;
    watch.disconnect();
    const save = box.querySelector('[data-builder="save"]');
    if (box.dataset.state === "done") await real("/file", { method: "POST", body: await (await real(save.href)).blob() });
    post({ state: box.dataset.state, problem: box.querySelector('[data-builder="problem"]').textContent, seen, github, name: save.download, seconds: +((performance.now() - begun) / 1000).toFixed(1), agent: navigator.userAgent, cores: navigator.hardwareConcurrency });
  };
  const watch = new MutationObserver(look);
  watch.observe(box, { attributes: true, subtree: true, childList: true, characterData: true });
  const go = () => (box.dataset.state === "ready" ? box.querySelector('[data-builder="make"]').click() : setTimeout(go, 50));
  go();
};
let file = "none", child;
const finish = (code, text) => { console.log(text); child?.kill(); setTimeout(() => process.exit(code), 300); };
const server = http.createServer((q, s) => {
  if (q.method === "POST") {
    const parts = [];
    q.on("data", (d) => parts.push(d));
    q.on("end", () => {
      s.end();
      const body = Buffer.concat(parts);
      if (q.url === "/file") file = `${body.length} bytes ${createHash("sha256").update(body).digest("hex").slice(0, 16)}`;
      else {
        const report = JSON.parse(body);
        const wanted = ["none", "once"].includes(fault) ? "done" : "failed";
        finish(report.state === wanted ? 0 : 1, JSON.stringify({ ...report, file }, null, 1));
      }
    });
    return;
  }
  let p = path.join(root, path.normalize(decodeURIComponent(new URL(q.url, "http://x").pathname)));
  if (fs.existsSync(p) && fs.statSync(p).isDirectory()) p = path.join(p, "index.html");
  if (!fs.existsSync(p)) { s.statusCode = 404; return s.end(); }
  let body = fs.readFileSync(p);
  if (p.endsWith(".html")) body = Buffer.concat([body, Buffer.from(`<script type="module">(${drive})(${JSON.stringify(fault)})</script>`)]);
  s.writeHead(200, { "content-type": types[p.split(".").pop()] ?? "application/octet-stream", "content-length": body.length });
  s.end(body);
});
server.listen(0, "127.0.0.1", () => {
  const url = `http://127.0.0.1:${server.address().port}/builder/`;
  const [exe, ...args] = command.map((a) => a.replace("URL", url));
  child = spawn(exe, args, { stdio: "ignore" });
});
setTimeout(() => finish(1, "nothing after " + secs + " seconds"), +secs * 1000);
