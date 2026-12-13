// Homephone laptop test phone.
// Talks to the ringing server over a WebSocket. Call audio goes through
// LiveKit, or peer to peer (plain WebRTC) when the phone only does that
// (the C phone): then the page swaps one SDP offer and answer with it.
(() => {
  const params = new URLSearchParams(location.search);
  const KEY = params.get("key") || "";
  const HOUSEHOLD = params.get("household") || "laptop";
  const NAME = params.get("name") || "Laptop";

  const $ = (id) => document.getElementById(id);
  const ui = {
    me: $("me"), conn: $("conn"), state: $("call-state"), answer: $("answer"),
    decline: $("decline"), hangup: $("hangup"), mute: $("mute"), meters: $("meters"),
    lvlLocal: $("lvl-local"), lvlRemote: $("lvl-remote"), audio: $("audio"),
    households: $("households"), phones: $("phones"), unlock: $("unlock"),
    unlockBox: $("unlock-box"),
  };
  ui.me.textContent = HOUSEHOLD;

  let ws = null;
  let households = [];
  let call = null;      // {id, role: "caller"|"callee", state}
  let room = null;
  let meterTimer = null;
  let stunUrls = [];
  let p2p = null;       // {pc, stream, ready, meters} during a peer-to-peer call

  function send(type, fields = {}) {
    if (ws && ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify({ type, ...fields }));
  }

  // ---- UI -----------------------------------------------------------------
  function setState(text, ringing = false) {
    ui.state.textContent = text;
    ui.state.classList.toggle("ringing", ringing);
  }

  function render() {
    const s = call ? call.state : "idle";
    ui.answer.hidden = s !== "ringing";
    ui.decline.hidden = s !== "ringing";
    ui.hangup.hidden = !["calling", "in_call", "joining"].includes(s);
    ui.mute.hidden = s !== "in_call";
    ui.meters.hidden = s !== "in_call";
    for (const b of ui.households.querySelectorAll("button")) b.disabled = !!call;
  }

  function renderHouseholds() {
    ui.households.innerHTML = "";
    const others = households.filter((h) => h.id !== HOUSEHOLD);
    if (!others.length) {
      ui.households.innerHTML = '<li class="empty">No other households yet. Start a phone.</li>';
      return;
    }
    for (const h of others) {
      const li = document.createElement("li");
      li.innerHTML = `<span>${esc(h.name)} <span class="meta">${esc(h.id)}</span></span>`;
      const b = document.createElement("button");
      b.textContent = "Call";
      b.className = "primary";
      b.onclick = () => placeCall(h.id);
      li.appendChild(b);
      ui.households.appendChild(li);
    }
    render();
  }

  function renderPhones(phones) {
    ui.phones.innerHTML = "";
    if (!phones.length) {
      ui.phones.innerHTML = '<li class="empty">No phones connected.</li>';
      return;
    }
    for (const p of phones) {
      const li = document.createElement("li");
      const hears = p.state === "in_call" ? ` · hears <meter min="0" max="0.2" value="${p.audio_level || 0}"></meter>` : "";
      const prog = p.program ? ` · ${esc(p.program)}` : "";
      li.innerHTML = `<span>${esc(p.name)} <span class="meta">${esc(p.household)}${prog} · ${esc(p.state || "?")}` +
        `${p.off_hook ? " · handset up" : ""}${hears}</span></span>`;
      if (p.mock) {
        const b = document.createElement("button");
        b.textContent = p.off_hook ? "Hang up phone" : "Lift handset";
        b.onclick = () => send("mock_hook", { address: p.address, off_hook: !p.off_hook });
        li.appendChild(b);
      }
      ui.phones.appendChild(li);
    }
    // Refresh the household list too: phones may have created new households.
  }

  function esc(s) {
    return String(s ?? "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
  }

  // ---- calls --------------------------------------------------------------
  function placeCall(to) {
    if (call) return;
    call = { id: null, role: "caller", state: "dialing" };
    setState(`Calling ${to}…`);
    render();
    send("call", { to });
  }

  async function joinRoom(url, token) {
    const LK = window.LivekitClient;
    room = new LK.Room({ audioCaptureDefaults: { echoCancellation: true, noiseSuppression: true } });
    room.on(LK.RoomEvent.TrackSubscribed, (track) => {
      if (track.kind === LK.Track.Kind.Audio) ui.audio.appendChild(track.attach());
    });
    room.on(LK.RoomEvent.Disconnected, () => { room = null; });
    await room.connect(url, token);
    await room.localParticipant.setMicrophoneEnabled(true);
    meterTimer = setInterval(() => {
      if (!room) return;
      ui.lvlLocal.value = room.localParticipant.audioLevel || 0;
      let remote = 0;
      for (const p of room.remoteParticipants.values()) remote = Math.max(remote, p.audioLevel || 0);
      ui.lvlRemote.value = remote;
    }, 200);
  }

  // ---- peer-to-peer calls (the C phone) -------------------------------------
  const gathered = (pc) => new Promise((res) => {
    if (pc.iceGatheringState === "complete") return res();
    const done = () => pc.iceGatheringState === "complete" && res();
    pc.addEventListener("icegatheringstatechange", done);
    setTimeout(res, 5000); // send what we have if a STUN server is slow
  });

  function levelMeter(stream) {
    const ctx = new AudioContext();
    const an = ctx.createAnalyser();
    an.fftSize = 1024;
    ctx.createMediaStreamSource(stream).connect(an);
    const buf = new Float32Array(an.fftSize);
    return {
      ctx,
      level() {
        an.getFloatTimeDomainData(buf);
        let sum = 0;
        for (const v of buf) sum += v * v;
        return Math.sqrt(sum / buf.length);
      },
    };
  }

  function startP2P(offerer) {
    const state = { pc: null, stream: null, meters: [], peak: 0 };
    p2p = state;
    state.ready = (async () => {
      const pc = new RTCPeerConnection({ iceServers: stunUrls.map((u) => ({ urls: u })) });
      state.pc = pc;
      state.stream = await navigator.mediaDevices.getUserMedia({
        audio: { echoCancellation: true, noiseSuppression: true },
      });
      for (const t of state.stream.getAudioTracks()) pc.addTrack(t, state.stream);
      const local = levelMeter(state.stream);
      state.meters.push(local);
      pc.ontrack = (e) => {
        if (e.track.kind !== "audio") return;
        const stream = new MediaStream([e.track]);
        const a = document.createElement("audio");
        a.autoplay = true;
        a.srcObject = stream;
        ui.audio.appendChild(a);
        const remote = levelMeter(stream);
        state.meters.push(remote);
        state.remote = remote;
      };
      pc.onconnectionstatechange = () => {
        if (pc.connectionState === "failed" && p2p === state && call) {
          send("hangup", { call_id: call.id });
          endLocal("Call audio failed to connect");
        }
      };
      meterTimer = setInterval(() => {
        ui.lvlLocal.value = local.level();
        const r = state.remote ? state.remote.level() : 0;
        state.peak = Math.max(state.peak, r);
        ui.lvlRemote.value = r;
        window.hpRemotePeak = state.peak; // for the automated tests
      }, 200);
      if (offerer) {
        await pc.setLocalDescription(await pc.createOffer());
        await gathered(pc);
        send("signal", { call_id: call.id, sdp_type: "offer", sdp: pc.localDescription.sdp });
      }
    })();
    return state.ready;
  }

  async function onSignal(msg) {
    const state = p2p;
    if (!state || !call || call.id !== msg.call_id) return;
    await state.ready;
    const pc = state.pc;
    await pc.setRemoteDescription({ type: msg.sdp_type, sdp: msg.sdp });
    if (msg.sdp_type === "offer") {
      await pc.setLocalDescription(await pc.createAnswer());
      await gathered(pc);
      send("signal", { call_id: call.id, sdp_type: "answer", sdp: pc.localDescription.sdp });
    }
  }

  function stopP2P() {
    if (!p2p) return;
    const state = p2p;
    p2p = null;
    if (state.pc) state.pc.close();
    if (state.stream) state.stream.getTracks().forEach((t) => t.stop());
    for (const m of state.meters) m.ctx.close();
  }

  async function leaveRoom() {
    clearInterval(meterTimer);
    meterTimer = null;
    stopP2P();
    if (room) {
      const r = room;
      room = null;
      await r.disconnect();
    }
    ui.audio.innerHTML = "";
  }

  async function endLocal(text) {
    Tones.stop();
    await leaveRoom();
    call = null;
    setState(text);
    render();
  }

  async function onMessage(msg) {
    switch (msg.type) {
      case "welcome":
        households = msg.households || [];
        stunUrls = msg.stun_urls || [];
        ui.conn.textContent = "online";
        ui.conn.classList.add("on");
        renderHouseholds();
        break;
      case "phones": {
        renderPhones(msg.phones || []);
        const ids = new Set(households.map((h) => h.id));
        let changed = false;
        for (const p of msg.phones || []) {
          if (!ids.has(p.household)) { households.push({ id: p.household, name: p.household }); changed = true; }
        }
        if (changed) renderHouseholds();
        break;
      }
      case "calling":
        if (!call) { send("hangup", { call_id: msg.call_id }); break; }
        call.id = msg.call_id;
        call.state = "calling";
        Tones.ringback();
        render();
        if (msg.media !== "p2p") await joinRoom(msg.url, msg.token);
        break;
      case "answered":
        if (!call || call.id !== msg.call_id) break;
        Tones.stop();
        call.state = "in_call";
        setState(`In a call with ${msg.by}`);
        render();
        if (msg.media === "p2p") await startP2P(msg.offer);
        break;
      case "signal":
        await onSignal(msg);
        break;
      case "ring":
        if (call) { send("hangup", { call_id: msg.call_id }); break; }
        call = { id: msg.call_id, role: "callee", state: "ringing", from: msg.from };
        setState(`${msg.from.name} (${msg.from.household}) is calling…`, true);
        Tones.ring();
        render();
        break;
      case "join":
        if (!call || call.id !== msg.call_id) break;
        call.state = "joining";
        render();
        if (msg.media === "p2p") await startP2P(msg.offer);
        else await joinRoom(msg.url, msg.token);
        call.state = "in_call";
        setState(`In a call with ${call.from.name}`);
        render();
        break;
      case "stop_ring":
        if (call && call.id === msg.call_id) await endLocal(msg.reason === "answered_elsewhere" ? "Answered on another phone" : "Missed call");
        break;
      case "ended":
        if (call && (call.id === msg.call_id || !call.id)) {
          const reasons = { hung_up: "Call ended", no_answer: "No answer", unavailable: "Nobody is online there", declined: "Declined", no_such_household: "No such household" };
          await endLocal(reasons[msg.reason] || "Call ended");
        }
        break;
      case "error":
        setState(`Error: ${msg.message}`);
        break;
    }
  }

  ui.answer.onclick = () => { Tones.stop(); send("answer", { call_id: call.id }); };
  ui.decline.onclick = () => { send("hangup", { call_id: call.id }); endLocal("Declined"); };
  ui.hangup.onclick = () => { if (call && call.id) send("hangup", { call_id: call.id }); endLocal("Call ended"); };
  ui.mute.onclick = async () => {
    if (p2p && p2p.stream) {
      const t = p2p.stream.getAudioTracks()[0];
      t.enabled = !t.enabled;
      ui.mute.textContent = t.enabled ? "Mute" : "Unmute";
      return;
    }
    if (!room) return;
    const on = room.localParticipant.isMicrophoneEnabled;
    await room.localParticipant.setMicrophoneEnabled(!on);
    ui.mute.textContent = on ? "Unmute" : "Mute";
  };
  ui.unlock.onclick = async () => {
    Tones.unlock();
    try {
      // Ask for the microphone now, so answering a call is instant.
      const s = await navigator.mediaDevices.getUserMedia({ audio: true });
      s.getTracks().forEach((t) => t.stop());
    } catch (e) { setState("Microphone blocked: allow it in the address bar"); }
    ui.unlockBox.hidden = true;
  };

  // ---- connection -----------------------------------------------------------
  function connect() {
    const proto = location.protocol === "https:" ? "wss" : "ws";
    ws = new WebSocket(`${proto}://${location.host}/ws`);
    ws.onmessage = async (ev) => {
      const msg = JSON.parse(ev.data);
      if (msg.type === "challenge") {
        send("hello", { kind: "web", key: KEY, household: HOUSEHOLD, name: NAME, media: ["livekit", "p2p"] });
        return;
      }
      try { await onMessage(msg); } catch (e) { console.error(e); setState(`Error: ${e.message}`); }
    };
    ws.onclose = () => {
      ui.conn.textContent = "offline";
      ui.conn.classList.remove("on");
      if (call) endLocal("Connection lost");
      setTimeout(connect, 2000);
    };
  }

  if (!KEY) setState("Open the link the server printed (it includes ?key=…)");
  render();
  connect();
})();
