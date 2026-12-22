const files = new Map();
let tools, engine;
onmessage = async ({ data }) => {
  try {
    if (data.init) {
      tools = {};
      for (const [name, { script, module }] of Object.entries(data.init)) {
        importScripts(script);
        tools[name] = { factory: createTool, module };
      }
      engine = await import("./engine.mjs");
      return postMessage({ ready: true });
    }
    if (data.files) {
      for (const [path, bytes] of data.files) files.set(path, bytes);
      return;
    }
    postMessage({ done: await engine.runJob(tools, data.job, files) });
  } catch (e) {
    postMessage({ error: String(e?.message ?? e) });
  }
};
