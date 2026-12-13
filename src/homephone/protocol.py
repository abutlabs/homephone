"""Messages between devices and the ringing server.

Everything is JSON over one WebSocket per device (``/ws``). Audio never goes
through this server: it flows over WebRTC, through LiveKit ("livekit") or
straight between the two ends ("p2p", used by the C phone). For p2p the server
only relays one SDP offer and one answer ("signal").

Server -> device
  challenge   {nonce}                         first message on connect
  welcome     {household, households, mock, livekit_url, stun_urls}
  error       {message}
  calling     {call_id, to, media, [room, url, token]}  you placed a call
                                              (livekit: join the room now)
  ring        {call_id, from, room}           your household is being called
  join        {call_id, media, offer, [room, url, token]}  you answered
  answered    {call_id, by, media, offer}     someone picked up your call
  signal      {call_id, sdp_type, sdp}        (p2p) the far end's offer/answer;
              "offer": true means you create the WebRTC offer
  stop_ring   {call_id, reason}               answered elsewhere / cancelled
  ended       {call_id, reason}               call is over
  phones      {phones: [...]}                 (web, dev) live phone states
  mock_hook   {off_hook}                      (mock phones, dev) lift / hang up

Device -> server
  hello       {kind: phone|web, media, ...}   see server.app for fields;
              media lists "livekit" and/or "p2p" (default livekit),
              phones may say crypto: "ed25519" (default sr25519)
  call        {to}                            ring a household
  answer      {call_id}
  hangup      {call_id}
  signal      {call_id, sdp_type, sdp}        (p2p) our offer or answer
  status      {state, off_hook, audio_level}  (phones) for the dev dashboard
  mock_hook   {address, off_hook}             (web, dev) drive a mock phone
"""

from __future__ import annotations

import json
from typing import Any


def encode(type_: str, **fields: Any) -> str:
    return json.dumps({"type": type_, **fields})


def decode(raw: str | bytes) -> dict[str, Any]:
    msg = json.loads(raw)
    if not isinstance(msg, dict) or "type" not in msg:
        raise ValueError("message must be an object with a type")
    return msg
