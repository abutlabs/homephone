"""Ringing the phone's own bell through the AG1171 line chip (RM and F/R pins).

Same cadence as the C phone (phone-c/core/hp_line.c) and scripts/linetest.py:
25 Hz for 1 s, then 4 s quiet. RM is high only while ringing, at most 1 s in 5
(the datasheet allows a third), and drops 50 ms after F/R returns high.
Ringing stops at once if the handset is lifted (ring trip).

Guard, as in the C phone: a ring burst is skipped if RM has been high for more
than a third of the last 10 s, so restarting the ringer in a loop can't drive
RM past the datasheet's limit.
"""

from __future__ import annotations

import threading
import time
from typing import Callable

from .audio import Ringer

RING_HZ = 25
RING_ON = 1.0
RING_OFF = 4.0
RM_HOLD = 0.05
GUARD_WINDOW = 10.0
GUARD_MAX = GUARD_WINDOW / 3


class LineRinger(Ringer):
    def __init__(self, rm_pin: int = 27, fr_pin: int = 22,
                 off_hook: Callable[[], bool] | None = None, rm=None, fr=None):
        if rm is None or fr is None:
            from gpiozero import DigitalOutputDevice  # imported here so tests run without a Pi

            rm = DigitalOutputDevice(rm_pin, initial_value=False)
            fr = DigitalOutputDevice(fr_pin, initial_value=True)
        self.rm, self.fr = rm, fr
        self.rm.off()
        self.fr.on()
        self.off_hook = off_hook or (lambda: False)
        self.ringing = False
        self._stop = threading.Event()
        self._thread: threading.Thread | None = None
        self._bursts: list[tuple[float, float]] = []  # (start, end) of RM high

    def _duty(self, now: float) -> float:
        lo = now - GUARD_WINDOW
        self._bursts = [(a, b) for a, b in self._bursts if b > lo]
        return sum(min(b, now) - max(a, lo) for a, b in self._bursts)

    def start(self) -> None:
        if self._thread and self._thread.is_alive():
            return
        self._stop.clear()
        self.ringing = True
        self._thread = threading.Thread(target=self._run, name="ringer", daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop.set()
        if self._thread:
            self._thread.join(timeout=1)
            self._thread = None
        self._idle()
        self.ringing = False

    def close(self) -> None:
        self.stop()
        for dev in (self.rm, self.fr):
            close = getattr(dev, "close", None)
            if close:
                close()

    def _idle(self) -> None:
        self.fr.on()
        time.sleep(RM_HOLD)
        self.rm.off()

    def _quit(self) -> bool:
        return self._stop.is_set() or self.off_hook()

    def _run(self) -> None:
        half = 1 / (2 * RING_HZ)
        try:
            while not self._quit():
                begin = time.monotonic()
                if self._duty(begin) + RING_ON + RM_HOLD <= GUARD_MAX:
                    self.rm.on()
                    end = begin + RING_ON
                    while time.monotonic() < end and not self._quit():
                        self.fr.toggle()
                        time.sleep(half)
                    self._idle()
                    self._bursts.append((begin, time.monotonic()))
                end = time.monotonic() + RING_OFF
                while time.monotonic() < end and not self._quit():
                    time.sleep(0.01)
        finally:
            self._idle()
