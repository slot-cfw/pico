(style) => {
  const device = document.querySelector(".hero-device .device");
  const cart = document.querySelector(".doc-cart img").cloneNode();
  const defs = document.querySelector(".device-defs");
  device.querySelector("video").remove();
  document.head.insertAdjacentHTML("beforeend", `<style>${style}</style>`);
  const root = document.createElement("div");
  root.innerHTML = `<div class="hx"><div class="hx-glow"></div>
    <div class="hx-copy"><div class="hx-name">slot. <span class="edition">pico</span></div>
    <div class="hx-tag">A bespoke, cart-centric frontend<br>for the DS Pico Flashcart.</div></div>
    <div class="hx-device"></div>
    <div class="hx-bar"><div class="doc-stage-bar"></div><div class="doc-cart"></div><div class="doc-stage-front"></div></div></div>`;
  root.querySelector(".hx-device").append(device);
  root.querySelector(".doc-cart").append(cart);
  document.body.replaceChildren(defs, root);
  const shell = { "--shell-light": "#dbe9f2", "--shell-base": "#a8c4d8", "--shell-shade": "#6d8ba1", "--btn": "#d0dae3", "--btn-hi": "#edf3f8", "--etch": "rgba(0,0,0,.44)" };
  for (const [name, value] of Object.entries(shell)) document.documentElement.style.setProperty(name, value);
  document.documentElement.style.background = document.body.style.background = "transparent";
  const screens = [...device.querySelectorAll("canvas")].map((c) => c.getContext("2d"));
  window.ready = () =>
    getComputedStyle(root.querySelector(".doc-stage-bar")).position === "absolute" &&
    getComputedStyle(root.querySelector(".doc-stage-front")).backgroundImage !== "none" &&
    getComputedStyle(root.querySelector(".edition")).fontWeight === "300" &&
    cart.naturalWidth > 0 &&
    [...document.fonts].some((font) => font.status === "loaded");
  window.paint = async (src) => {
    const frame = new Image();
    frame.src = src;
    await frame.decode();
    screens.forEach((s, half) => s.drawImage(frame, 0, half * 576, 768, 576, 0, 0, 768, 576));
    await new Promise((done) => requestAnimationFrame(() => requestAnimationFrame(done)));
  };
}
