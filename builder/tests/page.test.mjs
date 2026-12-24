import test from "node:test";
import assert from "node:assert/strict";

const settle = () => new Promise((done) => setTimeout(done, 20));

function openPage(t) {
  const parts = new Map(), listeners = {}, locks = [], fetches = [];
  const element = () => ({
    dataset: {},
    listeners: {},
    addEventListener(name, run) { this.listeners[name] = run; },
    append() {},
    focus() {},
  });
  const root = element();
  root.querySelector = (name) => parts.get(name) ?? parts.set(name, element()).get(name);
  const put = (name, value) => {
    const before = Object.getOwnPropertyDescriptor(globalThis, name);
    Object.defineProperty(globalThis, name, { value, configurable: true, writable: true });
    t.after(() => (before ? Object.defineProperty(globalThis, name, before) : delete globalThis[name]));
  };
  const document = {
    visibilityState: "visible",
    querySelector: () => root,
    createElement: element,
    addEventListener: (name, run) => { listeners[name] = run; },
  };
  put("document", document);
  put("Worker", class {});
  put("navigator", {
    wakeLock: {
      request: () => new Promise((grant) => locks.push({
        grant() {
          this.lock = { released: false, async release() { this.released = true; } };
          grant(this.lock);
        },
      })),
    },
  });
  put("fetch", () => new Promise((_, fail) => fetches.push(() => fail(new Error("offline")))));
  t.mock.method(console, "error", () => {});
  return { root, document, locks, fetches, make: () => parts.get('[data-builder="make"]').listeners.click(), look: () => listeners.visibilitychange() };
}

test("a screen lock that arrives after the build has ended is let go", async (t) => {
  const page = openPage(t);
  await import("../page/main.mjs?late");
  const build = page.make();
  page.fetches[0]();
  await build;
  assert.equal(page.root.dataset.state, "failed");
  page.locks[0].grant();
  await settle();
  assert.ok(page.locks[0].lock.released);
});

test("two requests at once leave no lock behind", async (t) => {
  const page = openPage(t);
  await import("../page/main.mjs?twice");
  const build = page.make();
  page.look();
  for (const request of page.locks) request.grant();
  await settle();
  assert.equal(page.locks.filter(({ lock }) => !lock.released).length, 1);
  page.fetches[0]();
  await build;
  assert.ok(page.locks.every(({ lock }) => lock.released));
});

test("a lock the browser dropped is asked for again", async (t) => {
  const page = openPage(t);
  await import("../page/main.mjs?again");
  const build = page.make();
  page.locks[0].grant();
  await settle();
  page.locks[0].lock.released = true;
  page.look();
  assert.equal(page.locks.length, 2);
  page.locks[1].grant();
  page.fetches[0]();
  await build;
  await settle();
  assert.ok(page.locks[1].lock.released);
});
