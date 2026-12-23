import asyncio
import base64
import shutil
import subprocess
import sys
import tempfile
import threading
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from playwright.async_api import async_playwright

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
MEDIA = ROOT / "site" / "docs" / "media"
OUT = ROOT / ".github" / "resources"
SHOTS = ["systems", "insert", "states"]
PAGES = 4


class Quiet(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


class Server(ThreadingHTTPServer):
    request_queue_size = 128


def frames(clip, folder, keep, size):
    folder.mkdir()
    subprocess.run([
        "ffmpeg", "-v", "error", "-i", str(MEDIA / f"{clip}.mp4"),
        "-vf", rf"select=not(mod(n\,{keep})),scale={size}:flags=neighbor",
        "-fps_mode", "vfr", str(folder / "%04d.png"),
    ], check=True)
    return sorted(folder.glob("*.png"))


def encode(pictures, delay, quality, out):
    subprocess.run([
        "img2webp", "-loop", "0", "-lossy", "-q", str(quality), "-m", "4", "-d", str(delay),
        *map(str, pictures), "-o", str(out),
    ], check=True)
    print(out.relative_to(ROOT), f"{out.stat().st_size / 1e6:.1f} MB")


async def capture(browser, url, pictures, shots):
    page = await browser.new_page(viewport={"width": 960, "height": 600}, device_scale_factor=2)
    await page.goto(url, wait_until="networkidle")
    await page.evaluate((HERE / "hero.js").read_text(), (HERE / "hero.css").read_text())
    await page.evaluate("document.fonts.ready")
    if not await page.evaluate("ready()"):
        sys.exit("the page's styles or fonts did not load")
    for picture in pictures:
        data = base64.b64encode(picture.read_bytes()).decode()
        await page.evaluate("src => paint(src)", f"data:image/png;base64,{data}")
        await page.locator(".hx").screenshot(path=str(shots / picture.name), omit_background=True)


async def hero(work, limit):
    pictures = frames("main", work / "main", 3, "768:1152")[:limit]
    shots = work / "shots"
    shots.mkdir()
    handler = partial(Quiet, directory=str(shutil.copytree(ROOT / "site" / "public", work / "site")))
    server = Server(("127.0.0.1", 0), handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    async with async_playwright() as p:
        browser = await p.chromium.launch(channel="chrome")
        url = f"http://127.0.0.1:{server.server_port}/"
        await asyncio.gather(*(capture(browser, url, pictures[i::PAGES], shots) for i in range(PAGES)))
        await browser.close()
    server.shutdown()
    encode(sorted(shots.glob("*.png")), 50, 80, OUT / "hero.webp")


def main():
    limit = int(sys.argv[1]) if len(sys.argv) > 1 else None
    (OUT / "screenshots").mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        for clip in SHOTS if limit is None else []:
            encode(frames(clip, work / clip, 2, "512:768"), 33, 80, OUT / "screenshots" / f"{clip}.webp")
        asyncio.run(hero(work, limit))


main()
