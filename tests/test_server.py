import json

import pytest
from fastapi.testclient import TestClient

from homephone.identity import DeviceIdentity
from homephone.server.app import create_app


def recv(ws):
    return json.loads(ws.receive_text())


def recv_type(ws, type_):
    """Receive until a message of this type arrives (skipping dashboard updates)."""
    for _ in range(20):
        msg = recv(ws)
        if msg["type"] == type_:
            return msg
    raise AssertionError(f"no {type_}")


def hello_web(ws, household="laptop", key="test-key"):
    ch = recv(ws)
    ws.send_text(json.dumps({"type": "hello", "kind": "web", "key": key, "household": household, "name": "Laptop"}))
    return recv(ws)


def hello_phone(ws, ident, **extra):
    ch = recv(ws)
    ws.send_text(json.dumps({
        "type": "hello", "kind": "phone", "name": ident.name, "address": ident.address,
        "signature": ident.sign_hello(ch["nonce"]), **extra,
    }))
    return recv(ws)


@pytest.fixture
def client(config, directory):
    return TestClient(create_app(config, directory))


def test_health_and_index(client):
    assert client.get("/api/health").json()["ok"] is True
    assert "Homephone" in client.get("/").text
    assert client.get("/static/app.js").status_code == 200
    assert client.get("/static/../app.py").status_code == 404


def test_web_needs_key(client):
    with client.websocket_connect("/ws") as ws:
        assert hello_web(ws, key="wrong")["type"] == "error"


def test_phone_signature_checked(client, phone_ident):
    with client.websocket_connect("/ws") as ws:
        recv(ws)
        ws.send_text(json.dumps({"type": "hello", "kind": "phone", "address": phone_ident.address, "signature": "0x00"}))
        assert recv(ws)["type"] == "error"


def test_unknown_phone_rejected_without_auto_enroll(client):
    with client.websocket_connect("/ws") as ws:
        msg = hello_phone(ws, DeviceIdentity.generate(), household="home")
        assert msg["type"] == "error" and "enroll" in msg["message"]


def test_auto_enroll(config, directory):
    config.auto_enroll = True
    client = TestClient(create_app(config, directory))
    new = DeviceIdentity.generate("Attic phone")
    with client.websocket_connect("/ws") as ws:
        msg = hello_phone(ws, new, household="grandma")
        assert msg["type"] == "welcome" and msg["household"] == "grandma"
    assert directory.household_of(new.address).id == "grandma"


def test_phone_calls_laptop_and_laptop_answers(client, phone_ident):
    with client.websocket_connect("/ws") as laptop, client.websocket_connect("/ws") as phone:
        assert hello_web(laptop)["type"] == "welcome"
        assert hello_phone(phone, phone_ident)["household"] == "home"

        phone.send_text(json.dumps({"type": "call", "to": "laptop"}))
        calling = recv_type(phone, "calling")
        assert calling["url"] == "ws://livekit.test:7880" and calling["token"]
        ring = recv_type(laptop, "ring")
        assert ring["call_id"] == calling["call_id"]
        assert ring["from"] == {"household": "home", "name": "Kitchen phone"}

        laptop.send_text(json.dumps({"type": "answer", "call_id": ring["call_id"]}))
        join = recv_type(laptop, "join")
        assert join["room"] == calling["room"] and join["token"] != calling["token"]
        assert recv_type(phone, "answered")["by"] == "Laptop"

        phone.send_text(json.dumps({"type": "hangup", "call_id": ring["call_id"]}))
        assert recv_type(laptop, "ended")["reason"] == "hung_up"


def test_whole_household_rings_and_first_pickup_wins(client):
    with client.websocket_connect("/ws") as caller, \
         client.websocket_connect("/ws") as a, client.websocket_connect("/ws") as b:
        hello_web(caller, household="laptop")
        hello_web(a, household="family")
        hello_web(b, household="family")
        caller.send_text(json.dumps({"type": "call", "to": "family"}))
        call_id = recv_type(caller, "calling")["call_id"]
        assert recv_type(a, "ring")["call_id"] == call_id
        assert recv_type(b, "ring")["call_id"] == call_id
        b.send_text(json.dumps({"type": "answer", "call_id": call_id}))
        recv_type(b, "join")
        assert recv_type(a, "stop_ring")["reason"] == "answered_elsewhere"
        # A late pickup on the other phone gets told it is taken.
        a.send_text(json.dumps({"type": "answer", "call_id": call_id}))
        assert recv_type(a, "stop_ring")["call_id"] == call_id


def test_call_nobody_home(client):
    with client.websocket_connect("/ws") as laptop:
        hello_web(laptop)
        laptop.send_text(json.dumps({"type": "call", "to": "home"}))  # phone not connected
        assert recv_type(laptop, "ended")["reason"] == "unavailable"


async def test_decline_from_only_device_ends_call(config, directory, phone_ident):
    # A real server on one event loop. TestClient runs each websocket on its own
    # loop thread, so a ring sent from the laptop's handler to the phone's socket
    # never wakes the phone's handler, and this test used to hang.
    import asyncio

    import uvicorn
    import websockets

    from .test_end_to_end import free_port, wait_for

    port = free_port()
    server = uvicorn.Server(uvicorn.Config(create_app(config, directory), port=port, log_level="warning"))
    task = asyncio.create_task(server.serve())
    await wait_for(lambda: server.started)

    async def until(ws, type_):
        for _ in range(20):
            msg = json.loads(await asyncio.wait_for(ws.recv(), 5))
            if msg["type"] == type_:
                return msg
        raise AssertionError(f"no {type_}")

    url = f"ws://127.0.0.1:{port}/ws"
    try:
        async with websockets.connect(url) as laptop, websockets.connect(url) as phone:
            await until(laptop, "challenge")
            await laptop.send(json.dumps({"type": "hello", "kind": "web", "key": "test-key", "household": "laptop", "name": "Laptop"}))
            await until(laptop, "welcome")
            ch = await until(phone, "challenge")
            await phone.send(json.dumps({
                "type": "hello", "kind": "phone", "name": phone_ident.name, "address": phone_ident.address,
                "signature": phone_ident.sign_hello(ch["nonce"]),
            }))
            await until(phone, "welcome")
            await laptop.send(json.dumps({"type": "call", "to": "home"}))
            ring = await until(phone, "ring")
            await phone.send(json.dumps({"type": "hangup", "call_id": ring["call_id"]}))
            assert (await until(laptop, "ended"))["reason"] == "declined"
    finally:
        server.should_exit = True
        await task


def test_mock_hook_forwarded_to_mock_phone(client, phone_ident):
    with client.websocket_connect("/ws") as laptop, client.websocket_connect("/ws") as phone:
        hello_web(laptop)
        hello_phone(phone, phone_ident, mock=True)
        phones = recv_type(laptop, "phones")["phones"]
        while not phones:
            phones = recv_type(laptop, "phones")["phones"]
        assert phones[0]["mock"] is True
        laptop.send_text(json.dumps({"type": "mock_hook", "address": phone_ident.address, "off_hook": True}))
        assert recv_type(phone, "mock_hook")["off_hook"] is True


# ---- peer-to-peer calls (the C phone) -----------------------------------------

class Ed25519Phone:
    """Signs like the C phone: an ed25519 Polkadot account."""

    def __init__(self, name="C phone"):
        from substrateinterface import Keypair, KeypairType

        self.name = name
        self.kp = Keypair.create_from_mnemonic(
            Keypair.generate_mnemonic(), ss58_format=0, crypto_type=KeypairType.ED25519
        )
        self.address = self.kp.ss58_address

    def hello(self, ws, **extra):
        ch = recv(ws)
        sig = "0x" + self.kp.sign(b"homephone-hello:" + ch["nonce"].encode()).hex()
        ws.send_text(json.dumps({
            "type": "hello", "kind": "phone", "name": self.name, "address": self.address,
            "crypto": "ed25519", "signature": sig, "media": ["p2p"], "program": "c 0.1.0", **extra,
        }))
        return recv(ws)


def hello_web_p2p(ws, household="laptop"):
    recv(ws)
    ws.send_text(json.dumps({"type": "hello", "kind": "web", "key": "test-key", "household": household,
                             "name": "Laptop", "media": ["livekit", "p2p"]}))
    return recv(ws)


def test_ed25519_phone_signature(client, directory):
    c_phone = Ed25519Phone()
    directory.enroll("home", c_phone.address, c_phone.name)
    with client.websocket_connect("/ws") as ws:
        assert c_phone.hello(ws)["type"] == "welcome"
    with client.websocket_connect("/ws") as ws:  # an sr25519 claim for an ed25519 key fails
        recv(ws)
        sig = "0x" + c_phone.kp.sign(b"homephone-hello:x").hex()
        ws.send_text(json.dumps({"type": "hello", "kind": "phone", "address": c_phone.address, "signature": sig}))
        assert recv(ws)["type"] == "error"


def test_laptop_calls_c_phone_peer_to_peer(client, directory):
    c_phone = Ed25519Phone()
    directory.enroll("home", c_phone.address, c_phone.name)
    with client.websocket_connect("/ws") as laptop, client.websocket_connect("/ws") as phone:
        assert hello_web_p2p(laptop)["type"] == "welcome"
        assert c_phone.hello(phone)["type"] == "welcome"
        laptop.send_text(json.dumps({"type": "call", "to": "home"}))
        calling = recv_type(laptop, "calling")
        assert calling["media"] == "p2p" and "token" not in calling
        ring = recv_type(phone, "ring")
        phone.send_text(json.dumps({"type": "answer", "call_id": ring["call_id"]}))
        join = recv_type(phone, "join")
        answered = recv_type(laptop, "answered")
        # The C phone (p2p only) makes the offer; the browser answers.
        assert join["media"] == "p2p" and join["offer"] is True and "token" not in join
        assert answered["media"] == "p2p" and answered["offer"] is False
        phone.send_text(json.dumps({"type": "signal", "call_id": ring["call_id"], "sdp_type": "offer", "sdp": "v=0 offer"}))
        sig = recv_type(laptop, "signal")
        assert sig["sdp"] == "v=0 offer" and sig["sdp_type"] == "offer"
        laptop.send_text(json.dumps({"type": "signal", "call_id": ring["call_id"], "sdp_type": "answer", "sdp": "v=0 answer"}))
        assert recv_type(phone, "signal")["sdp"] == "v=0 answer"
        # Bad signals are refused.
        laptop.send_text(json.dumps({"type": "signal", "call_id": "nope", "sdp_type": "answer", "sdp": "x"}))
        assert recv_type(laptop, "error")["message"] == "unexpected signal"


def test_c_phone_calls_laptop(client, directory):
    c_phone = Ed25519Phone()
    directory.enroll("home", c_phone.address, c_phone.name)
    with client.websocket_connect("/ws") as laptop, client.websocket_connect("/ws") as phone:
        hello_web_p2p(laptop)
        c_phone.hello(phone)
        phone.send_text(json.dumps({"type": "call", "to": "laptop"}))
        assert recv_type(phone, "calling")["media"] == "p2p"
        ring = recv_type(laptop, "ring")
        laptop.send_text(json.dumps({"type": "answer", "call_id": ring["call_id"]}))
        assert recv_type(laptop, "join")["offer"] is False
        assert recv_type(phone, "answered")["offer"] is True


def test_livekit_only_device_not_rung_for_p2p_caller(client, directory, phone_ident):
    """The Python phone (LiveKit only) and the C phone (p2p only) in one household:
    a call from the C phone's side can only reach devices that speak p2p."""
    c_phone = Ed25519Phone()
    directory.enroll("laptop", c_phone.address, c_phone.name)
    with client.websocket_connect("/ws") as py_phone, client.websocket_connect("/ws") as phone:
        hello_phone(py_phone, phone_ident)
        c_phone.hello(phone)
        phone.send_text(json.dumps({"type": "call", "to": "home"}))
        assert recv_type(phone, "ended")["reason"] == "unavailable"


def test_python_phone_and_laptop_still_use_livekit(client, phone_ident):
    with client.websocket_connect("/ws") as laptop, client.websocket_connect("/ws") as phone:
        hello_web_p2p(laptop)
        hello_phone(phone, phone_ident)
        laptop.send_text(json.dumps({"type": "call", "to": "home"}))
        calling = recv_type(laptop, "calling")
        assert calling["media"] == "livekit" and calling["token"]
