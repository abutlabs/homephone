import time

from homephone.phone import line
from homephone.phone.line import LineRinger


class Pin:
    def __init__(self, value):
        self.value, self.changes = value, 0

    def on(self):
        self.value = True

    def off(self):
        self.value = False

    def toggle(self):
        self.value = not self.value
        self.changes += 1


def test_rings_25hz_and_stops(monkeypatch):
    monkeypatch.setattr(line, "RING_ON", 0.2)
    rm, fr = Pin(False), Pin(True)
    r = LineRinger(rm=rm, fr=fr)
    r.start()
    time.sleep(0.1)
    assert rm.value and r.ringing
    time.sleep(0.15)
    assert 6 <= fr.changes <= 12  # 25 Hz = a toggle every 20 ms for 0.2 s
    r.stop()
    assert not rm.value and fr.value and not r.ringing


def test_ring_trip_when_lifted():
    lifted = {"v": False}
    rm, fr = Pin(False), Pin(True)
    r = LineRinger(rm=rm, fr=fr, off_hook=lambda: lifted["v"])
    r.start()
    time.sleep(0.05)
    lifted["v"] = True
    time.sleep(0.15)
    assert not rm.value and fr.value
    r.stop()


def test_guard_skips_bursts_when_restarted_in_a_loop(monkeypatch):
    monkeypatch.setattr(line, "RING_ON", 0.2)
    monkeypatch.setattr(line, "GUARD_WINDOW", 1.0)
    monkeypatch.setattr(line, "GUARD_MAX", 1.0 / 3)
    rm, fr = Pin(False), Pin(True)
    r = LineRinger(rm=rm, fr=fr)
    high = 0.0
    t_end = time.monotonic() + 1.0
    while time.monotonic() < t_end:  # restart every 50 ms
        r.start()
        for _ in range(5):
            time.sleep(0.01)
            high += 0.01 if rm.value else 0
        r.stop()
    assert high <= 0.45  # a third of 1 s, plus timing slack
