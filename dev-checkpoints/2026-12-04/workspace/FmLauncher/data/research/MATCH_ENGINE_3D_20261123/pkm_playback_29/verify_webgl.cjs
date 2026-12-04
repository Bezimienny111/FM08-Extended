/* Browser regression for the real replay. Run with Node 22+ and installed Chromium. */
const assert = require("node:assert/strict");
const fs = require("node:fs");
const http = require("node:http");
const path = require("node:path");
const {spawn} = require("node:child_process");
const vm = require("node:vm");

const folder = __dirname;
const fixture = path.join(folder, "replay-live-v2-motion-20261129-141631833.json");
const rolesFixture = path.join(folder, "WEBGL_LIVE_ROLES_SAMPLE.json");
const contactsFixture = path.join(folder, "WEBGL_NATIVE_CONTACTS_REPLAY_V2.json");
const shotFixture = fs.readdirSync(folder).find(name => /^WEBGL_NATIVE_SHOT_1191_\d+\.json$/.test(name));
const keeperFixtures = [
  {file: "WEBGL_NATIVE_KEEPER_1836_533216321.json", tick: 34573, kind: "parry"},
  {file: "WEBGL_NATIVE_KEEPER_1923_533216321.json", tick: 35749, kind: "catch"}
];
const files = {
  "/": ["replay_3d.html", "text/html; charset=utf-8"],
  "/match_webgl.js": ["match_webgl.js", "text/javascript; charset=utf-8"]
};
const wait = ms => new Promise(resolve => setTimeout(resolve, ms));

async function until(read) {
  for (let attempt = 0; attempt < 80; attempt++) {
    const value = await read();
    if (value) return value;
    await wait(100);
  }
  throw new Error("Browser verification timed out");
}

function testCapture() {
  const context = vm.createContext({});
  vm.runInContext(fs.readFileSync(path.join(folder, "viewer_ui.js"), "utf8"), context);
  const browserScript = fs.readFileSync(path.join(folder, files["/"][0]), "utf8");
  vm.runInContext(fs.readFileSync(path.join(folder, files["/match_webgl.js"][0]), "utf8"), context);
  vm.runInContext(browserScript.match(/<script>([\s\S]+?)<\/script>/)[1], context);
  const frames = context.validateCapture(JSON.parse(fs.readFileSync(fixture, "utf8")));
  const contacts = context.findReplayContacts(frames);
  assert.equal(contacts.length, 1);
  assert.equal(contacts[0].tick, 634);
  assert.equal(contacts[0].actor, 93836272);
  const before = frames.find(frame => frame.requested_display_tick === 634);
  const after = frames.find(frame => frame.requested_display_tick === 635);
  const pose = context.interpolateMatchFrame(before, after, .5);
  assert.deepEqual(Array.from(pose.ball_xyz), [268, 393.5, .5]);
  assert.equal(pose.players.filter(player => player.on_pitch).length, 22);
  assert.equal(context.interpolateMatchFrame(after, before, .5), after);
  assert.equal(context.findReplayContacts(frames.filter(frame => frame.requested_display_tick !== 634)).length, 0);
  const header = contacts[0];
  const winner = before.players.find(player => player.actor === header.actor);
  const opponent = before.players.find(player => player.actor !== header.actor && player.on_pitch &&
    player.xyz[0] === before.ball_xyz[0] && player.xyz[1] === before.ball_xyz[1]);
  assert.ok(winner && opponent);
  function maxMeshHeight(player, offset) {
    const vertices = [];
    context.addWebGLPlayer(vertices, before, player, header.time + 150 * offset, {...header, offset});
    return Math.max(...vertices.filter((_, index) => index % 6 === 2));
  }
  const poseHeight = {before: maxMeshHeight(winner, -1), contact: maxMeshHeight(winner, 0),
    after: maxMeshHeight(winner, 1), opponent: maxMeshHeight(opponent, 0)};
  assert.ok(poseHeight.contact > poseHeight.before);
  assert.equal(poseHeight.before, poseHeight.after);
  assert.equal(poseHeight.opponent, poseHeight.before);
  function verifyBufferedContact(source, tick, actor, kind) {
    const queue = vm.runInContext("new LiveMatchBuffer()", context);
    for (const frame of source.filter(frame => frame.requested_display_tick >= tick - 8 &&
        frame.requested_display_tick <= tick + 8)) {
      queue.push(frame, "capture-check", frame.requested_display_tick * 100);
      queue.read(frame.requested_display_tick * 100);
    }
    const present = queue.read((tick + 8) * 100);
    assert.equal(present.frame.requested_display_tick, tick);
    assert.ok(present.contacts.some(contact => contact.tick === tick && contact.actor === actor && contact.kind === kind));
    return {tick, actor, kind, nativeTickWhenShown: tick + 8};
  }
  const bufferedHeader = verifyBufferedContact(frames, 634, header.actor, "header");
  const pitch = context.makeWebGLPitch(730, 1140);
  const netPoints = [];
  for (let i = 0; i < pitch.length; i += 6) {
    if (pitch[i + 3] === .59 && pitch[i + 4] === .68 && pitch[i + 5] === .64)
      netPoints.push(pitch.slice(i, i + 3));
  }
  assert.ok(netPoints.some(([, y, z]) => y < -.5 && z > 0));
  assert.ok(netPoints.some(([, y, z]) => y > .5 && z > 0));
  const passes = [];
  let buffering = null;
  if (fs.existsSync(contactsFixture)) {
    const newFrames = context.validateCapture(JSON.parse(fs.readFileSync(contactsFixture, "utf8")));
    const matched = context.findReplayContacts(newFrames);
    assert.deepEqual(Array.from(matched, contact => [contact.kind, contact.tick, contact.actor]),
      [["header", 634, 93836272], ["pass", 715, 93723952], ["pass", 754, 93733312]]);
    for (const contact of matched.filter(contact => contact.kind === "pass")) {
      const frame = newFrames.find(frame => frame.requested_display_tick === contact.tick);
      const actor = frame.players.find(player => player.actor === contact.actor);
      const bystander = frame.players.find(player => player.on_pitch && player.actor !== contact.actor);
      const normal = [], kicking = [], other = [], otherDuringKick = [];
      context.addWebGLPlayer(normal, frame, {...actor, direction: contact.direction}, contact.time, null);
      context.addWebGLPlayer(kicking, frame, actor, contact.time, {...contact, offset: 0});
      context.addWebGLPlayer(other, frame, bystander, contact.time, null);
      context.addWebGLPlayer(otherDuringKick, frame, bystander, contact.time, {...contact, offset: 0});
      assert.notDeepEqual(kicking, normal);
      assert.deepEqual(otherDuringKick, other);
      passes.push(contact);
    }
    const buffer = context.liveBuffer = vm.runInContext("new LiveMatchBuffer()", context);
    const byTick = new Map(newFrames.map(frame => [frame.requested_display_tick, frame]));
    const event = newFrames.find(frame => frame.commentary?.tick === 715).commentary;
    for (let tick = 706; tick <= 723; tick++) {
      const frame = {...byTick.get(tick), commentary: null, recent_contacts: tick >= 720 ? [event] : []};
      buffer.push(frame, "first-match", tick * 100);
      const view = buffer.read(tick * 100);
      if (tick === 720) assert.equal(view.frame.requested_display_tick, 712);
    }
    const atContact = buffer.read(72300);
    assert.equal(atContact.frame.requested_display_tick, 715);
    assert.deepEqual(Array.from(atContact.contacts, event => event.tick), [715]);
    const paused = buffer.read(72800);
    assert.equal(paused.paused, true);
    assert.equal(paused.frame.requested_display_tick, 723);
    assert.equal(paused.contacts.length, 0);
    buffer.push({...byTick.get(724), commentary: null}, "first-match", 72900);
    assert.equal(buffer.read(72900).frame.requested_display_tick, 723);
    assert.equal(buffer.push({...byTick.get(712), commentary: null}, "first-match", 73000), true);
    assert.equal(buffer.read(73000).frame.requested_display_tick, 712);
    assert.equal(buffer.read(73000).contacts.length, 0);
    assert.equal(buffer.push({...byTick.get(713), commentary: null}, "other-match", 73100), true);
    assert.equal(buffer.read(73100).frame.requested_display_tick, 713);
    assert.equal(buffer.push({...byTick.get(754), commentary: null}, "other-match", 73200), false);
    assert.equal(buffer.read(73200).contacts.length, 0);
    buffering = {nativeContactTick: 715, metadataArrivedAt: 720, shownAtNativeTick: 723,
      pauseTick: 723, seeksReset: true, sameTeamStreamChangeReset: true};
  }
  let verifiedShot = null;
  if (shotFixture) {
    const capture = JSON.parse(fs.readFileSync(path.join(folder, shotFixture), "utf8"));
    const shotFrames = context.validateCapture(capture);
    const shot = context.findReplayContacts(shotFrames).find(contact => contact.tick === capture.target_event.tick);
    assert.ok(shot && shot.kind === "shot" && shot.actor === capture.target_event.actor);
    const position = (tick) => shotFrames.find(frame => frame.requested_display_tick === tick);
    const first = position(shot.tick - 1);
    const contact = position(shot.tick);
    const afterShot = position(shot.tick + 1);
    const actor = contact.players.find(player => player.actor === shot.actor);
    assert.ok(actor.on_pitch);
    const distance = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
    const normal = [], striking = [], released = [];
    context.addWebGLPlayer(normal, contact, {...actor, direction: shot.direction}, shot.time, null);
    context.addWebGLPlayer(striking, contact, actor, shot.time, {...shot, offset: 0});
    context.addWebGLPlayer(released, contact, {...actor, direction: shot.direction}, shot.time + 150, {...shot, offset: 1});
    assert.notDeepEqual(normal, striking);
    assert.deepEqual(normal, released);
    verifiedShot = {...shot, ballBefore: first.ball_xyz, ballAtContact: contact.ball_xyz, ballAfter: afterShot.ball_xyz,
      actorToBall: distance(actor.xyz, contact.ball_xyz),
      incoming: distance(first.ball_xyz, contact.ball_xyz), outgoing: distance(contact.ball_xyz, afterShot.ball_xyz)};
    assert.ok(verifiedShot.outgoing > 20 * verifiedShot.incoming);
    verifiedShot.buffered = verifyBufferedContact(shotFrames, shot.tick, shot.actor, "shot");
  }
  const verifiedKeepers = keeperFixtures.map(({file, tick, kind}) => {
    const capture = JSON.parse(fs.readFileSync(path.join(folder, file), "utf8"));
    const recorded = context.validateCapture(capture);
    const contact = context.findReplayContacts(recorded).find(pose => pose.tick === tick);
    assert.equal(contact?.kind, kind);
    assert.equal(contact.actor, capture.target_event.actor);
    const frame = recorded.find(frame => frame.capture_ms >= contact.time);
    const goalkeeper = frame.players.find(player => player.actor === contact.actor);
    assert.equal(goalkeeper.name, "Gordon");
    const resting = [], active = [];
    context.addWebGLPlayer(resting, frame, {...goalkeeper, direction: contact.direction}, contact.time, null);
    context.addWebGLPlayer(active, frame, goalkeeper, contact.time, {...contact, offset: 0});
    assert.notDeepEqual(active, resting);
    const unverified = recorded.map(frame => ({
      ...frame, ball_holder: null, ball_owner_actor: null,
      players: frame.players.map(actor => actor.actor === contact.actor ? {...actor, goalkeeper: false} : actor)
    }));
    assert.ok(!context.findReplayContacts(unverified).some(item => item.tick === tick));
    if (kind === "catch") {
      assert.ok(!context.findReplayContacts(recorded.map(frame => ({...frame, ball_owner_actor: null})))
        .some(item => item.tick === tick));
    }
    return {...contact, name: goalkeeper.name, exactNativeSample: frame.requested_display_tick === tick};
  });
  const attacking = [
    [keeperFixtures[0].file, 34551, "dribble", "Arca"],
    [keeperFixtures[1].file, 35737, "cross", "Emeghara"],
    [shotFixture, 24653, "cross", null]
  ].map(([file, tick, kind, name]) => {
    const recorded = context.validateCapture(JSON.parse(fs.readFileSync(path.join(folder, file), "utf8")));
    const contact = context.findReplayContacts(recorded).find(action => action.tick === tick);
    assert.equal(contact?.kind, kind);
    const frame = recorded.find(frame => frame.capture_ms >= contact.time);
    const actor = frame.players.find(player => player.actor === contact.actor);
    if (name) assert.equal(actor.name, name);
    const neutral = [], gesture = [];
    context.addWebGLPlayer(neutral, frame, actor, contact.time, null);
    context.addWebGLPlayer(gesture, frame, actor, contact.time, {...contact, offset: 0});
    assert.notDeepEqual(neutral, gesture);
    const altered = recorded.map(frame => ({...frame, players: frame.players.map(player =>
      player.actor === contact.actor ? {...player, xyz: [0, 0, .5]} : player)}));
    assert.ok(!context.findReplayContacts(altered).some(item => item.tick === tick));
    return {kind, tick, actor: contact.actor, name};
  });
  const broadcast = testBroadcast(context);
  return {frames: frames.length, contact: header, passes, buffering, bufferedHeader, ballMidpoint: pose.ball_xyz, poseHeight,
    netVertices: netPoints.length, verifiedShot, verifiedKeepers, attacking, broadcast};
}

function testBroadcast(context) {
  const goalFile = fs.readdirSync(folder).find(name => /^WEBGL_NATIVE_SHOT_1254_\d+\.json$/.test(name));
  const frames = context.validateCapture(JSON.parse(fs.readFileSync(path.join(folder, goalFile), "utf8")));
  const history = new Map();
  for (const frame of frames) context.collectMatchIncidents(frame, history);
  const before = context.matchBroadcastState(frames.find(frame => frame.requested_display_tick === 25478), history);
  const after = context.matchBroadcastState(frames.find(frame => frame.requested_display_tick === 25480), history);
  assert.deepEqual(before.score, [1, 0]);
  assert.ok(!before.incidents.some(event => event.kind === "goal"));
  assert.deepEqual(after.score, [2, 0]);
  assert.ok(after.incidents.some(event => event.kind === "goal" && event.tick === 25479));
  assert.deepEqual(Array.from(after.missingGoals), [2, 0]);
  const foulFile = path.join(folder, "replay-live-20261129-141334351.json");
  const foulFrames = JSON.parse(fs.readFileSync(foulFile, "utf8")).frames;
  const foulHistory = new Map();
  for (const frame of foulFrames) context.collectMatchIncidents(frame, foulHistory);
  const fouls = [...foulHistory.values()].filter(event => event.kind === "foul");
  assert.equal(fouls.length, 1);
  assert.equal(fouls[0].tick, 72);

  const frame = frames.find(frame => frame.requested_display_tick === 25480);
  const stats = {condition: 82, rating: 7, goals: 1, shots: 3, on_target: 2, fouls: 1, pass_attempts: 15, passes: 12};
  const model = {...frame, goals: [{side: 0, minute: 41, kind: "penalty", name: "Test A"},
    {side: 0, minute: 71, kind: "own", name: "Test B"}],
  players: frame.players.map((player, index) => index === 0 ? {...player, stats} : player),
  shootout: [4, 3], club_uids: [685, 679], recent_contacts: [
    {id: 27, index: 1, tick: 25475, active_tick: 22400, side_raw: 0, actor_name: "Test C", secondary_name: "Test D"},
    {id: 185, index: 2, tick: 25476, active_tick: 22460, side_raw: 1, actor_name: "Test E"},
    {id: 183, index: 3, tick: 25478, active_tick: 22500, side_raw: 1, actor_name: "Test E"}
  ]};
  const input = {format: "fm08-display-capture-v2", exe_sha256: "157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d",
    frame_count: 1, frames: [model]};
  const checked = context.validateCapture(input)[0];
  assert.deepEqual(checked.players[0].stats, stats);
  context.collectMatchIncidents(checked, history);
  context.collectMatchIncidents(checked, history);
  const state = context.matchBroadcastState(checked, history);
  assert.deepEqual(Array.from(state.goals[0]), ["Test A 41′ (k.)", "Test B 71′ (sam.)"]);
  assert.deepEqual(state.shootout, [4, 3]);
  const sub = state.incidents.find(event => event.kind === "sub");
  assert.equal(sub.primary, "Test C");
  assert.equal(sub.secondary, "Test D");
  assert.equal(sub.clock, "70:00");
  assert.equal(state.incidents.filter(event => event.kind === "yellow").length, 1);
  assert.equal(state.incidents.filter(event => event.kind === "secondYellow").length, 1);
  assert.throws(() => context.validateCapture({...input, frames: [{...model, score: [1, 0]}]}), /strzelców/);
  assert.throws(() => context.validateCapture({...input, frames: [{...model, club_uids: ["../test", 679]}]}), /klubów/);
  assert.throws(() => context.validateCapture({...input, frames: [{...model,
    players: [{...model.players[0], stats: {...stats, condition: 102}}, ...model.players.slice(1)]}]}), /statystyki/);
  return {nativeGoalTick: 25479, nativeFoulTick: 72, fixtureScoreBefore: before.score, fixtureScoreAfter: after.score,
    syntheticGoalsShootoutAndCardTransitions: true, nativeRewindNoFutureEvents: true};
}

async function openProtocol(wsUrl) {
  const ws = new WebSocket(wsUrl);
  await new Promise((resolve, reject) => { ws.onopen = resolve; ws.onerror = reject; });
  const pending = new Map();
  const exceptions = [];
  let id = 0;
  ws.onmessage = message => {
    const reply = JSON.parse(message.data);
    if (reply.method === "Runtime.exceptionThrown") exceptions.push(reply.params.exceptionDetails.text);
    const request = pending.get(reply.id);
    if (!request) return;
    pending.delete(reply.id);
    if (reply.error) request.reject(new Error(reply.error.message));
    else request.resolve(reply.result);
  };
  function send(method, params = {}) {
    return new Promise((resolve, reject) => {
      const requestId = ++id;
      pending.set(requestId, {resolve, reject});
      ws.send(JSON.stringify({id: requestId, method, params}));
    });
  }
  return {ws, send, exceptions};
}

async function replayFixtureServer() {
  const hasNativePass = fs.existsSync(contactsFixture);
  const source = JSON.parse(fs.readFileSync(hasNativePass ? contactsFixture : fixture, "utf8"));
  const delayedPass = hasNativePass
    ? source.frames.find(frame => frame.commentary?.tick === 715).commentary
    : null;
  const ticks = new Map();
  for (const frame of source.frames) {
    const tick = frame.requested_display_tick;
    const first = delayedPass ? 706 : 629;
    if (tick >= first && tick <= first + 50 && !ticks.has(tick)) {
      ticks.set(tick, delayedPass
        ? {...frame, commentary: null, recent_contacts: tick >= 720 ? [delayedPass] : []}
        : frame);
    }
  }
  const sample = [...ticks.values()];
  let delivered = 0;
  let leftMatch = false;
  const server = http.createServer((request, response) => {
    if (request.url === "/live/frame") {
      const frame = sample[Math.min(delivered, sample.length - 1)];
      const value = leftMatch ? {state: "waiting", detail: "The active screen is not the match screen"} :
        {state: "live", revision: ++delivered, capture: {...source, frame_count: 1, frames: [frame]}};
      response.setHeader("Content-Type", "application/json");
      response.end(JSON.stringify(value));
      return;
    }
    const file = files[request.url.replace(/^\/live\//, "/")];
    if (!file) {
      response.writeHead(404).end();
      return;
    }
    response.setHeader("Content-Type", file[1]);
    const body = fs.readFileSync(path.join(folder, file[0]), "utf8");
    response.end(request.url === "/live/" ? body.replace("<body>", '<body data-live="true">') : body);
  });
  await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
  return {
    url: "http://127.0.0.1:" + server.address().port + "/",
    delivered: () => delivered,
    expectedContact: delayedPass?.tick,
    leaveMatch: () => { leftMatch = true; },
    close: () => server.close()
  };
}

async function withBrowser(executable, evidence, url, verify) {
  const profile = path.join(evidence, "chromium");
  const child = spawn(executable, [
    "--headless=new", "--no-first-run", "--no-default-browser-check", "--disable-background-networking",
    "--enable-unsafe-swiftshader", "--use-angle=swiftshader", "--remote-debugging-port=0",
    "--window-size=1280,900", "--user-data-dir=" + profile, url
  ], {stdio: "ignore", windowsHide: true});
  let protocol;
  try {
    const portInfo = path.join(profile, "DevToolsActivePort");
    const port = await until(() => fs.existsSync(portInfo) && fs.readFileSync(portInfo, "utf8").split(/\r?\n/)[0]);
    const target = await until(async () => {
      const pages = await (await fetch("http://127.0.0.1:" + port + "/json/list")).json();
      return pages.find(page => page.type === "page" && page.url === url);
    });
    protocol = await openProtocol(target.webSocketDebuggerUrl);
    const {send} = protocol;
    await send("Runtime.enable");
    const evaluate = async (expression, returnByValue = true) => {
      const result = await send("Runtime.evaluate", {expression, returnByValue});
      if (result.exceptionDetails) throw new Error(result.exceptionDetails.exception?.description || result.exceptionDetails.text);
      return returnByValue ? result.result.value : result.result.objectId;
    };
    await until(() => evaluate('document.readyState === "complete" && !!document.getElementById("file")'));
    await verify(send, evaluate, protocol.exceptions);
  } finally {
    if (protocol) {
      await Promise.race([protocol.send("Browser.close"), wait(1000)]).catch(() => {});
      protocol.ws.close();
    }
    if (child.exitCode === null) child.kill();
  }
}

async function testBrowser(executable, evidence, capture) {
  const fixtureServer = await replayFixtureServer();
  try {
    await withBrowser(executable, evidence, fixtureServer.url, async (send, evaluate, exceptions) => {
      const objectId = await evaluate('document.getElementById("file")', false);
      await send("DOM.setFileInputFiles", {files: [fixture], objectId});
      const statusExpression = 'document.getElementById("status").textContent';
      const status = await until(async () => {
        const text = await evaluate(statusExpression);
        return /Middlesbrough.*Man City.*22/.test(text) && text;
      });

      const pixels = await evaluate(`(() => {
        const canvas = document.getElementById("stage");
        const gl = canvas.getContext("webgl");
        document.getElementById("angle").dispatchEvent(new Event("input"));
        const w = gl.drawingBufferWidth;
        const h = gl.drawingBufferHeight;
        const rgba = new Uint8Array(w * h * 4);
        gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, rgba);
        let turf = 0, home = 0, away = 0;
        for (let i = 0; i < rgba.length; i += 4) {
          const [r, g, b] = [rgba[i], rgba[i + 1], rgba[i + 2]];
          if (g > r + 28 && g > b + 14) turf++;
          if (r > g + 65 && r > b + 55) home++;
          if (b > g + 30 && g > r + 40) away++;
        }
        return {turf, home, away, glError: gl.getError(), version: gl.getParameter(gl.VERSION),
          headerIndex: Number([...document.getElementById("events").options].find(option => option.text.includes("EVENT_HEAD_IT")).dataset.index)};
      })()`);
      assert.equal(pixels.glError, 0);
      assert.ok(pixels.turf > 1000 && pixels.home > 25 && pixels.away > 25);
      const zoom = await evaluate(`(() => {
        const control = document.getElementById("zoom");
        const gl = document.getElementById("stage").getContext("webgl");
        function turfAt(percent) {
          control.value = percent;
          control.dispatchEvent(new Event("input"));
          const w = gl.drawingBufferWidth, h = gl.drawingBufferHeight;
          const rgba = new Uint8Array(w*h*4);
          gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, rgba);
          let area = 0;
          for (let i = 0; i < rgba.length; i += 4)
            if (rgba[i+1] > rgba[i] + 28 && rgba[i+1] > rgba[i+2] + 14) area++;
          return area;
        }
        const small = turfAt(75), large = turfAt(160);
        const readout = document.getElementById("zoom-value").value;
        const normal = turfAt(100);
        return {small, large, normal, readout};
      })()`);
      assert.equal(zoom.readout, "160%");
      assert.equal(zoom.normal, pixels.turf);
      assert.ok(zoom.large > zoom.normal && zoom.small < zoom.normal);
      const orientation = await evaluate(`(() => {
        const canvas = document.createElement("canvas");
        canvas.style.cssText = "position:absolute;left:-900px;width:850px;height:600px";
        document.body.append(canvas);
        const render = createMatchWebGL(canvas);
        const gl = canvas.getContext("webgl");
        const redPlayer = {on_pitch: true, actor: 1, side: 0, xyz: [525, 855, 0]};
        const frame = {pitch_width: 700, pitch_length: 1140, players: [redPlayer], ball_xyz: [0, 0, 0]};
        render(frame, -Math.PI/2, .66, 0, new Map());
        const w = gl.drawingBufferWidth;
        const h = gl.drawingBufferHeight;
        const rgba = new Uint8Array(w * h * 4);
        gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, rgba);
        let x = 0, y = 0, count = 0;
        for (let i = 0; i < w * h; i++) {
          const p = i * 4;
          if (rgba[p] > rgba[p+1] + 65 && rgba[p] > rgba[p+2] + 55) {
            x += i % w;
            y += Math.floor(i / w);
            count++;
          }
        }
        return {count, screenX: x / count / w, screenY: 1 - y / count / h};
      })()`);
      assert.ok(orientation.count > 4 && orientation.screenX > .5 && orientation.screenY > .5,
        JSON.stringify(orientation));
      const seek = index => evaluate(`(() => {
        const input = document.getElementById("seek");
        input.value = ${index};
        input.dispatchEvent(new Event("input"));
        return ${statusExpression};
      })()`);
      const before = await seek(pixels.headerIndex - 1);
      assert.match(before, /takt odczytu 633/);
      await evaluate('document.getElementById("play").click()');
      const after = await until(async () => {
        const text = await evaluate(statusExpression);
        return /takt odczytu 634\b/.test(text) && text;
      });
      await evaluate('document.getElementById("play").click()');
      await seek(pixels.headerIndex);
      const screenshot = await send("Page.captureScreenshot", {format: "png"});
      fs.writeFileSync(path.join(evidence, "REPLAY.png"), Buffer.from(screenshot.data, "base64"), {flag: "wx"});
      let roleColors = null;
      if (fs.existsSync(rolesFixture)) {
        await send("DOM.setFileInputFiles", {files: [rolesFixture], objectId});
        roleColors = await until(async () => {
          const colors = await evaluate(`(() => {
            const gl = document.getElementById("stage").getContext("webgl");
            const control = document.getElementById("zoom");
            control.value = "115";
            control.dispatchEvent(new Event("input"));
            const w=gl.drawingBufferWidth, h=gl.drawingBufferHeight;
            const rgba = new Uint8Array(w*h*4);
            gl.readPixels(0, 0, w, h, gl.RGBA, gl.UNSIGNED_BYTE, rgba);
            let referee=0, homeKeeper=0, awayKeeper=0;
            for (let i=0; i<rgba.length; i+=4) {
              const [r,g,b] = [rgba[i],rgba[i+1],rgba[i+2]];
              if (r>g+14 && g>120 && g>b+76) referee++;
              if (g>133 && g>r+54 && b>72 && g>b+38) homeKeeper++;
              if (b>150 && r>120 && b>g+52 && r>g+40) awayKeeper++;
            }
            return {referee, homeKeeper, awayKeeper, error: gl.getError()};
          })()`);
          return colors.referee > 0 && colors.homeKeeper > 0 && colors.awayKeeper > 0 && colors;
        });
        assert.equal(roleColors.error, 0);
        const rolesImage = await send("Page.captureScreenshot", {format: "png"});
        fs.writeFileSync(path.join(evidence, "MATCH_ROLES.png"), Buffer.from(rolesImage.data, "base64"), {flag: "wx"});
      }
      let passReplay = null;
      if (fs.existsSync(contactsFixture)) {
        await send("DOM.setFileInputFiles", {files: [contactsFixture], objectId});
        passReplay = await until(async () => {
          const text = await evaluate(`(() => {
            const events = document.getElementById("events");
            const pass = [...events.options].find(option => option.text.includes("715 · EVENT_PASS_SHORT_FORWARD"));
            if (!pass) return "";
            events.value = pass.value;
            events.dispatchEvent(new Event("change"));
            return document.getElementById("status").textContent;
          })()`);
          return text.includes("takt odczytu 715") && text;
        });
        const passImage = await send("Page.captureScreenshot", {format: "png"});
        fs.writeFileSync(path.join(evidence, "PASS_CONTACT.png"), Buffer.from(passImage.data, "base64"), {flag: "wx"});
      }
      let shotReplay = null;
      if (shotFixture) {
        await send("DOM.setFileInputFiles", {files: [path.join(folder, shotFixture)], objectId});
        shotReplay = await until(async () => {
          const text = await evaluate(`(() => {
            const events = document.getElementById("events");
            const shot = [...events.options].find(option => option.text.includes("24668 · EVENT_DEFAULT_SHOT"));
            if (!shot) return "";
            events.value = shot.value;
            events.dispatchEvent(new Event("change"));
            return document.getElementById("status").textContent;
          })()`);
          return text.includes("takt odczytu 24668") && text;
        });
        const shotImage = await send("Page.captureScreenshot", {format: "png"});
        fs.writeFileSync(path.join(evidence, "SHOT_CONTACT.png"), Buffer.from(shotImage.data, "base64"), {flag: "wx"});
      }
      await installMotionProbe(evaluate);
      const keeperPoses = [];
      for (const {file, tick, kind} of keeperFixtures) {
        await send("DOM.setFileInputFiles", {files: [path.join(folder, file)], objectId});
        const pose = await until(async () => evaluate(`(() => {
          const events = document.getElementById("events");
          const keeper = [...events.options].find(option => option.text.startsWith("Takt " + ${tick} + " · "));
          if (!keeper) return null;
          events.value = keeper.value;
          events.dispatchEvent(new Event("change"));
          return Object.values(window.webglRenderedContacts).find(pose => pose.tick === ${tick}) ?? null;
        })()`));
        assert.equal(pose.kind, kind);
        assert.equal(pose.offset, 0);
        const image = await send("Page.captureScreenshot", {format: "png"});
        fs.writeFileSync(path.join(evidence, kind.toUpperCase() + ".png"), Buffer.from(image.data, "base64"), {flag: "wx"});
        keeperPoses.push(pose);
      }
      const cameraControls = await evaluate(`(() => {
        const follow = document.getElementById("follow-ball");
        const names = document.getElementById("show-names");
        const stage = document.getElementById("stage");
        const zoom = document.getElementById("zoom");
        zoom.value = "100";
        zoom.dispatchEvent(new Event("input"));
        const visible = () => [...document.querySelectorAll(".player-label:not([hidden])")];
        const position = () => visible().find(node => node.textContent === "Gordon")?.style.transform;
        const initial = position();
        const withLabels = visible().length;
        follow.click();
        const following = position();
        stage.dispatchEvent(new KeyboardEvent("keydown", {key: "ArrowRight"}));
        const panned = position();
        const manual = !follow.checked;
        document.getElementById("reset-camera").click();
        const centered = position();
        names.click();
        const hidden = visible().length;
        names.click();
        return {initial, following, panned, manual, centered, hidden, withLabels, restored: visible().length};
      })()`);
      assert.ok(cameraControls.initial && cameraControls.following && cameraControls.panned);
      assert.notEqual(cameraControls.following, cameraControls.initial);
      assert.notEqual(cameraControls.panned, cameraControls.following);
      assert.equal(cameraControls.centered, cameraControls.initial);
      assert.equal(cameraControls.hidden, 0);
      assert.equal(cameraControls.restored, cameraControls.withLabels);
      assert.equal(cameraControls.withLabels, 19);
      assert.ok(cameraControls.manual);
      const drag = await evaluate(`(() => {
        const stage = document.getElementById("stage").getBoundingClientRect();
        const label = [...document.querySelectorAll(".player-label")].find(node => node.textContent === "Gordon");
        window.pointerEvents = [];
        for (const type of ["pointerdown", "pointermove", "pointerup", "lostpointercapture"]) {
          document.addEventListener(type, event => window.pointerEvents.push([type, event.target.id, event.buttons]));
        }
        return {x: (stage.left + stage.right) / 2, y: (stage.top + stage.bottom) / 2,
          before: label.style.transform};
      })()`);
      await send("Page.bringToFront");
      await send("Input.dispatchMouseEvent", {type: "mouseMoved", x: drag.x, y: drag.y});
      await send("Input.dispatchMouseEvent", {type: "mousePressed", x: drag.x, y: drag.y, button: "left", buttons: 1, clickCount: 1});
      await send("Input.dispatchMouseEvent", {type: "mouseMoved", x: drag.x + 55, y: drag.y + 22, buttons: 1});
      await wait(150);
      await send("Input.dispatchMouseEvent", {type: "mouseReleased", x: drag.x + 55, y: drag.y + 22, button: "left", clickCount: 1});
      const dragged = await evaluate(`[...document.querySelectorAll(".player-label")].find(node => node.textContent === "Gordon").style.transform`);
      assert.notEqual(dragged, drag.before, JSON.stringify(await evaluate("window.pointerEvents")));
      cameraControls.dragged = dragged;
      await send("Page.navigate", {url: fixtureServer.url + "live/"});
      await until(() => fixtureServer.delivered() >= 5);
      const live = await until(async () => {
        const text = await evaluate(statusExpression);
        return /Middlesbrough.*Man City.*22/.test(text) && text.includes("na żywo") && text;
      });
      await installMotionProbe(evaluate);
      const simulatedMotion = await until(async () => {
        const samples = await evaluate("window.webglMotionSamples");
        return new Set(samples.map(sample => sample.hash)).size >= 2 && samples;
      });
      let renderedContact = null;
      if (fixtureServer.expectedContact) {
        renderedContact = await until(async () => {
          const poses = await evaluate("Object.values(window.webglRenderedContacts)");
          return poses.find(pose => pose.tick === fixtureServer.expectedContact &&
            Math.abs(pose.frameTick - pose.tick) <= 1);
        });
        assert.equal(renderedContact.kind, "pass");
      }
      fixtureServer.leaveMatch();
      const waiting = await until(async () => {
        const text = await evaluate(statusExpression);
        return text.includes("aktywny widok boiska") && text;
      });
      assert.deepEqual(exceptions, []);
      const result = {capture, status, pixels, orientation, zoom, roleColors, passReplay, shotReplay, keeperPoses, cameraControls, before, after,
        simulatedLive: {live, delivered: fixtureServer.delivered(), waiting, renderedSamples: simulatedMotion,
          renderedContact},
        pageErrors: exceptions};
      fs.writeFileSync(path.join(evidence, "RESULT.json"), JSON.stringify(result, null, 2) + "\n", {flag: "wx"});
      console.log(JSON.stringify({evidence, ...result}));
    });
  } finally {
    fixtureServer.close();
  }
}

async function installMotionProbe(evaluate) {
  await evaluate(`(() => {
    const previous = WebGLRenderingContext.prototype.drawArrays;
    const samples = window.webglMotionSamples = [];
    const drawPlayer = window.addWebGLPlayer;
    const contacts = window.webglRenderedContacts = {};
    window.addWebGLPlayer = function (vertices, frame, player, time, contact, ...rest) {
      if (contact?.actor === player.actor && Math.abs(contact.offset) <= .5) {
        const key = contact.tick + "/" + contact.actor;
        if (!contacts[key] || Math.abs(contact.offset) < Math.abs(contacts[key].offset)) {
          contacts[key] = {tick: contact.tick, actor: player.actor, kind: contact.kind,
            frameTick: frame.requested_display_tick, offset: contact.offset};
        }
      }
      return drawPlayer(vertices, frame, player, time, contact, ...rest);
    };
    let last = -Infinity;
    WebGLRenderingContext.prototype.drawArrays = function (...args) {
      previous.apply(this, args);
      const now = performance.now();
      if (samples.length >= 40 || this.canvas.id !== "stage" || now - last < 175) return;
      last = now;
      const w = this.drawingBufferWidth, h = this.drawingBufferHeight;
      const pixels = new Uint8Array(w * h * 4);
      this.readPixels(0, 0, w, h, this.RGBA, this.UNSIGNED_BYTE, pixels);
      let hash = 2166136261, turf = 0, home = 0, away = 0;
      for (let i = 0; i < pixels.length; i += 4) {
        const [r, g, b] = [pixels[i], pixels[i + 1], pixels[i + 2]];
        hash = Math.imul(hash ^ (r << 16 | g << 8 | b), 16777619);
        if (g > r + 28 && g > b + 14) turf++;
        if (r > g + 65 && r > b + 55) home++;
        if (b > g + 30 && g > r + 40) away++;
      }
      if (turf > 1000 && home > 25 && away > 25)
        samples.push({ms: Math.round(now), vertices: args[2], hash: hash >>> 0, turf, home, away, error: this.getError()});
    };
  })()`);
}

async function nativePacket(url) {
  const response = await fetch(new URL("frame", url), {signal: AbortSignal.timeout(1000), redirect: "error"});
  if (!response.ok) throw new Error("Live bridge HTTP " + response.status);
  const packet = await response.json();
  if (packet.state !== "live") return {state: packet.state, detail: packet.detail};
  const frame = packet.capture.frames[0];
  return {state: packet.state, revision: packet.revision, displayTick: frame.requested_display_tick,
    teams: frame.team_names, players: frame.players.filter(player => player.on_pitch).length,
    ball: frame.ball_xyz};
}

async function verifyNative(executable, evidence, url) {
  assert.ok(url.protocol === "http:" && url.hostname === "127.0.0.1" && Number(url.port) >= 1024 &&
    !url.username && !url.password && /^\/[A-Za-z0-9_-]{24,64}\/$/.test(url.pathname) && !url.search && !url.hash);
  const waitDeadline = performance.now() + 180000;
  const expectedContact = Number(process.env.FM08_WEBGL_EXPECT_CONTACT_TICK || 0);
  assert.ok(Number.isInteger(expectedContact) && expectedContact >= 0);
  let priorTick;
  let live;
  console.log("Waiting for the real FM pitch and advancing native ticks (up to three minutes).");
  while (performance.now() < waitDeadline) {
    const packet = await nativePacket(url);
    if (expectedContact && packet.state === "live" && packet.displayTick > expectedContact) {
      throw new Error("Expected contact was already played before the browser probe started.");
    }
    if (packet.state === "live" && packet.players > 0 && priorTick !== undefined && packet.displayTick > priorTick &&
        (!expectedContact || packet.displayTick >= expectedContact - 27)) {
      live = packet;
      break;
    }
    priorTick = packet.displayTick;
    await wait(600);
  }
  if (!live) {
    fs.writeFileSync(path.join(evidence, "WAITING.json"),
      JSON.stringify({condition: "No moving native match during the observation", observedLastTick: priorTick}) + "\n", {flag: "wx"});
    console.log("Native motion was unavailable during this observation. Evidence: " + evidence);
    return;
  }
  await withBrowser(executable, evidence, url.href, async (send, evaluate, exceptions) => {
    await until(() => evaluate('document.getElementById("stage").dataset.renderer === "webgl"'));
    await installMotionProbe(evaluate);
    const packets = [];
    for (let i = 0; i < (expectedContact ? 14 : 8); i++) {
      packets.push(await nativePacket(url));
      await wait(520);
    }
    const samples = await evaluate("window.webglMotionSamples");
    const contacts = await evaluate("Object.values(window.webglRenderedContacts)");
    const status = await evaluate('document.getElementById("status").textContent');
    const moving = packets.filter(packet => packet.state === "live" && packet.players > 0);
    assert.ok(status.includes("na żywo"), status);
    assert.ok(moving.length >= 6 && moving.at(-1).displayTick > moving[0].displayTick);
    assert.ok(new Set(moving.map(packet => packet.displayTick)).size >= 3);
    assert.ok(new Set(samples.map(sample => sample.hash)).size >= 3);
    assert.ok(samples.every(sample => sample.error === 0 && sample.vertices > 0));
    if (expectedContact) {
      assert.ok(contacts.some(contact => contact.tick === expectedContact &&
        Math.abs(contact.frameTick - expectedContact) <= 1), JSON.stringify(contacts));
    }
    assert.deepEqual(exceptions, []);
    const screenshot = await send("Page.captureScreenshot", {format: "png"});
    fs.writeFileSync(path.join(evidence, "LIVE.png"), Buffer.from(screenshot.data, "base64"), {flag: "wx"});
    const result = {evidence, status, packets, samples, contacts, pageErrors: exceptions};
    fs.writeFileSync(path.join(evidence, "LIVE_RESULT.json"), JSON.stringify(result, null, 2) + "\n", {flag: "wx"});
    console.log(JSON.stringify(result));
  });
}

if (process.argv[2] === "--offline") {
  console.log(JSON.stringify(testCapture()));
  process.exit(0);
}
const nativeUrl = process.argv[2] === "--live" ? new URL(process.argv[3]) : null;
const chromium = process.argv[nativeUrl ? 4 : 2] || "C:/Program Files/Google/Chrome/Application/chrome.exe";
const evidence = path.join(folder, "webgl-verification-" + Date.now());
fs.mkdirSync(evidence);
const verification = nativeUrl ? verifyNative(chromium, evidence, nativeUrl) : testBrowser(chromium, evidence, testCapture());
verification.catch(error => {
  console.error(error);
  process.exitCode = 1;
});
