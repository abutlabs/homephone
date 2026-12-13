"""The C phone (phone-c/) in a real call with the laptop page in headless Chrome.

Runs the real ringing server, the homephone-c binary with mock hardware, and
the laptop test page. Audio goes peer to peer: the C phone's pretend
microphone sends pips, Chrome's fake microphone sends beeps, and each side
checks that it hears the other.

Needs the built binary (HOMEPHONE_C_BIN, or build-c/homephone-c) and Chrome
(HOMEPHONE_CHROME); skipped otherwise.
"""

from __future__ import annotations

import asyncio
import json
import os
import re
import shutil
import subprocess
import tempfile
import urllib.request
from pathlib import Path

import pytest
import uvicorn
import websockets

from homephone.server.app import create_app

from .chrome_caller import find_chrome
from .test_end_to_end import free_port, wait_for

ROOT = Path(__file__).resolve().parents[1]
C_BIN = os.environ.get("HOMEPHONE_C_BIN") or str(ROOT / "build-c" / "homephone-c")

pytestmark = pytest.mark.skipif(
    not Path(C_BIN).exists() or not find_chrome(), reason="needs the homephone-c binary and Chrome"
)


class Page:
    """The laptop test page in a throwaway headless Chrome, driven over DevTools."""

    def __init__(self, url: str):
        self.url = url
        self.profile = tempfile.mkdtemp(prefix="homephone-chrome-")
        self.proc = None
        self.ws = None
        self._id = 0

    async def start(self):
        self.proc = subprocess.Popen(
            [
                find_chrome(), "--headless=new", "--no-sandbox", "--remote-debugging-port=0",
                f"--user-data-dir={self.profile}", "--no-first-run", "--disable-extensions",
                "--autoplay-policy=no-user-gesture-required",
                "--use-fake-device-for-media-stream", "--use-fake-ui-for-media-stream",
                "--disable-features=WebRtcHideLocalIpsWithMdns",
                self.url,
            ],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        )
        port_file = Path(self.profile) / "DevToolsActivePort"
        for _ in range(100):
            if port_file.exists() and port_file.read_text().strip():
                break
            await asyncio.sleep(0.1)
        port = int(port_file.read_text().split()[0])
        pages = json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}/json/list"))
        target = next(p["webSocketDebuggerUrl"] for p in pages if p["type"] == "page")
        self.ws = await websockets.connect(target, max_size=None)

    async def eval(self, expr: str):
        self._id += 1
        i = self._id
        await self.ws.send(json.dumps({"id": i, "method": "Runtime.evaluate", "params": {
            "expression": expr, "awaitPromise": True, "returnByValue": True}}))
        while True:
            reply = json.loads(await self.ws.recv())
            if reply.get("id") == i:
                return reply["result"]["result"].get("value")

    async def until(self, expr: str, timeout: float = 15.0):
        for _ in range(int(timeout / 0.2)):
            v = await self.eval(expr)
            if v:
                return v
            await asyncio.sleep(0.2)
        raise AssertionError(f"timed out waiting for: {expr}")

    async def close(self):
        if self.ws:
            await self.ws.close()
        if self.proc:
            self.proc.terminate()
            self.proc.wait(5)
        shutil.rmtree(self.profile, ignore_errors=True)


class CPhone:
    def __init__(self, url: str, *extra: str):
        self.url, self.extra = url, extra
        self.home = tempfile.mkdtemp(prefix="homephone-c-")
        self.lines: list[str] = []

    async def start(self):
        env = {**os.environ, "HOME": self.home, "HOMEPHONE_STUN": ""}
        self.proc = await asyncio.create_subprocess_exec(
            C_BIN, "--mock", "all", "--server", self.url, "--household", "home", "--call", "laptop",
            "--name", "C phone", *self.extra,
            env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
        )
        self.reader = asyncio.create_task(self._read())

    async def _read(self):
        async for raw in self.proc.stderr:
            line = raw.decode(errors="replace").rstrip()
            self.lines.append(line)
            print("[c]", line)

    def saw(self, text: str) -> bool:
        return any(text in line for line in self.lines)

    def peak(self) -> float:
        peaks = [float(m.group(1)) for line in self.lines if (m := re.search(r"peak ([0-9.]+)", line))]
        return max(peaks, default=0.0)

    async def stop(self):
        self.proc.terminate()
        await self.proc.wait()
        self.reader.cancel()
        shutil.rmtree(self.home, ignore_errors=True)


@pytest.fixture
async def server(config, directory):
    config.auto_enroll = True
    config.stun_urls = []  # host candidates only: no internet needed
    port = free_port()
    srv = uvicorn.Server(uvicorn.Config(create_app(config, directory), port=port, log_level="warning"))
    task = asyncio.create_task(srv.serve())
    await wait_for(lambda: srv.started)
    yield port
    srv.should_exit = True
    await task


async def _hear_each_other(page: Page, phone: CPhone):
    await wait_for(lambda: phone.saw("IN CALL: audio connected"), 20)
    # Chrome's fake microphone beeps about once a second; the C phone pips every 2 s.
    await page.until("(window.hpRemotePeak || 0) > 0.02", 15)
    await wait_for(lambda: phone.peak() > 0.02, 15)


async def test_laptop_calls_c_phone(server):
    port = server
    phone = CPhone(f"ws://127.0.0.1:{port}/ws", "--auto-answer", "1")
    page = Page(f"http://127.0.0.1:{port}/?key=test-key&household=laptop")
    await phone.start()
    try:
        await wait_for(lambda: phone.saw("joined household 'home'"), 10)
        await page.start()
        await page.until("document.getElementById('conn').textContent === 'online'")
        await page.eval("document.getElementById('unlock').click()")
        await page.until("[...document.querySelectorAll('#households li')].some(li => li.textContent.includes('home'))")
        await page.eval("[...document.querySelectorAll('#households li')].find(li => li.textContent.includes('home'))"
                        ".querySelector('button').click()")
        await _hear_each_other(page, phone)
        # Hang up from the laptop: the phone goes to busy tone (handset still up).
        await page.eval("document.getElementById('hangup').click()")
        await wait_for(lambda: phone.saw("in_call -> ended"), 5)
    finally:
        await page.close()
        await phone.stop()


async def test_c_phone_calls_laptop(server):
    port = server
    phone = CPhone(f"ws://127.0.0.1:{port}/ws", "--hangup-after", "6")
    page = Page(f"http://127.0.0.1:{port}/?key=test-key&household=laptop")
    await phone.start()
    try:
        await wait_for(lambda: phone.saw("joined household 'home'"), 10)
        await page.start()
        await page.until("document.getElementById('conn').textContent === 'online'")
        await page.eval("document.getElementById('unlock').click()")
        # Lift the mock phone's handset from the dashboard: it rings the laptop after the dial tone.
        await page.until("[...document.querySelectorAll('#phones button')].some(b => b.textContent === 'Lift handset')")
        await page.eval("[...document.querySelectorAll('#phones button')].find(b => b.textContent === 'Lift handset').click()")
        await page.until("!document.getElementById('answer').hidden")
        await page.eval("document.getElementById('answer').click()")
        await _hear_each_other(page, phone)
        # The phone hangs up after 6 s: the page goes back to idle.
        await page.until("document.getElementById('call-state').textContent === 'Call ended'", 15)
    finally:
        await page.close()
        await phone.stop()
