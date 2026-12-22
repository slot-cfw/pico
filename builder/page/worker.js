const files = new Map();
let tools;
onmessage = async ({ data }) => {
  try {
    if (data.pack) return postMessage({ done: [...unpack(await unxz(data.unxz, data.pack, data.size))] });
    if (data.init) {
      tools = {};
      for (const [name, { script, module }] of Object.entries(data.init)) {
        importScripts(script);
        tools[name] = { factory: createTool, module };
      }
      return postMessage({ ready: true });
    }
    if (data.files) {
      for (const [path, bytes] of data.files) files.set(path, bytes);
      return;
    }
    postMessage({ done: await runJob(tools, data.job, files) });
  } catch (e) {
    postMessage({ error: String(e?.message ?? e), reason: e?.reason });
  }
};
