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
