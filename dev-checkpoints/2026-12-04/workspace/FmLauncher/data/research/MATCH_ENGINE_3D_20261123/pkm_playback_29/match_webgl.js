"use strict";

const webglTurf = [[.154, .344, .227], [.169, .372, .248]];
const webglLines = [.75, .84, .74];
const webglKits = [[.83, .23, .19], [.21, .59, .86]];
const webglKeeperKits = [[.24, .83, .49], [.76, .38, .91]];
const webglRefereeKit = [.97, .78, .16];
const webglWhite = [.96, .96, .91];
const keeperEventKinds = {
  EVENT_GOALIE_CATCH_BALL: "catch", EVENT_GOALKEEPER_HELD: "catch",
  EVENT_GOOD_SAVE_HELD: "catch", EVENT_GREAT_SAVE_HELD: "catch",
  EVENT_GOALKEEPER_PUNCH: "punch", EVENT_GOALKEEPER_PARRY: "parry", EVENT_GOALKEEPER_BLOCK: "parry",
  EVENT_GOALKEEPER_TIPPED_WIDE: "parry", EVENT_GOALKEEPER_TIPPED_OVER: "parry",
  EVENT_GOOD_SAVE_NOT_HELD: "parry", EVENT_GREAT_SAVE_NOT_HELD: "parry",
  EVENT_GOOD_SAVE_TIPPED_OVER: "parry", EVENT_GOOD_SAVE_TIPPED_WIDE: "parry",
  EVENT_GREAT_SAVE_TIPPED_OVER: "parry", EVENT_GREAT_SAVE_TIPPED_WIDE: "parry",
  EVENT_GOALKEEPER_GOES_FORWARD: "rush", EVENT_KEEPER_DIVES_TO_NO_AVAIL: "miss"
};
const distributionEvent = symbol => ["EVENT_TAKE_THROW_IN", "EVENT_TAKE_THROW_IN_NO_DEST", "EVENT_TAKE_GOAL_KICK", "EVENT_GOALKEEPER_CLEARANCE_FROM_HELD"].includes(symbol);
const crossEvent = symbol => /^EVENT_CROSS_(?:IT|HIGH_|LOW_|TO_PLAYER)/.test(symbol);
const dribbleEvent = symbol => symbol.startsWith("EVENT_RUN_WITH_BALL");

function matchClock(activeTick) {
  const seconds = Math.floor(activeTick * 60 / 320);
  return Math.floor(seconds / 60) + ":" + String(seconds % 60).padStart(2, "0");
}

function collectMatchIncidents(frame, history) {
  const tags = {
    22: "injury", 23: "injury", 27: "sub", 28: "subs", 53: "corner", 54: "throwIn", 55: "goalKick",
    56: "offside", 57: "freeKick", 58: "penaltyKick", 181: "red", 182: "red", 183: "secondYellow", 184: "red",
    185: "yellow", 191: "goal", 192: "disallowed", 194: "fullTime", 429: "disallowed",
    433: "halfTime", 434: "after90", 435: "extraHalfTime", 438: "injury", 589: "foul", 674: "indirect",
    711: "sub", 712: "sub",
    742: "foul", 743: "foul"
  };
  for (const event of [frame.commentary, ...(frame.recent_contacts ?? []), ...(frame.incidents ?? [])]) {
    if (!event) continue;
    const kind = tags[event.id] ?? (event.id >= 168 && event.id <= 180 ? "foul" : null);
    if (!kind) continue;
    const actor = frame.players.find(player => player.actor === event.actor);
    const other = frame.players.find(player => player.actor === event.secondary_actor);
    const name = player => player?.name || (player?.shirt_number ? viewerText("Nr ") + player.shirt_number : "");
    const primary = event.actor_name || name(actor);
    const secondary = event.secondary_name || name(other);
    const side = event.side_raw === 0 || event.side_raw === 1 ? event.side_raw : null;
    const key = [kind, event.tick, side, event.actor ?? primary, event.secondary_actor ?? secondary].join("/");
    if (!history.has(key)) {
      const clockTick = event.active_tick ?? (event.tick === frame.requested_display_tick ? frame.active_tick : null);
      const clock = clockTick === null ? null : matchClock(clockTick);
      history.set(key, {kind, tick: event.tick, side, primary, secondary, clock});
    }
  }
}

function matchBroadcastState(frame, history) {
  const names = [frame.team_names?.[0] || viewerText("Gospodarze"), frame.team_names?.[1] || viewerText("Goście")];
  const goals = [[], []];
  for (const goal of frame.goals ?? []) {
    const identity = goal.name || (goal.shirt_number ? viewerText("Nr ") + goal.shirt_number : viewerText("Strzelec nieodczytany"));
    const type = goal.kind === "own" ? viewerText(" (sam.)") : goal.kind === "penalty" ? viewerText(" (k.)") : "";
    goals[goal.side].push(identity + " " + goal.minute + "′" + type);
  }
  const missingGoals = frame.score.map((score, side) => score - goals[side].length);
  const incidents = [...history.values()].filter(event => event.tick <= frame.requested_display_tick)
    .sort((a, b) => b.tick - a.tick).slice(0, 32);
  return {names, score: frame.score, shootout: frame.shootout ?? null, clock: matchClock(frame.active_tick),
    goals, missingGoals, incidents};
}

function interpolatePosition(start, end, fraction) {
  return start.map((value, axis) => value + (end[axis] - value) * fraction);
}

function interpolateMatchFrame(start, end, fraction, before, after) {
  if (!end || !start || fraction <= 0) return start;
  if (fraction >= 1) return end;
  const ticks = end.requested_display_tick - start.requested_display_tick;
  if (ticks < 1 || ticks > 2 || end.pitch_width !== start.pitch_width ||
      end.pitch_length !== start.pitch_length || end.score.some((score, i) => start.score[i] !== score) ||
      end.team_names?.some((name, side) => name !== start.team_names?.[side])) return start;

  let ball = Math.hypot(end.ball_xyz[0] - start.ball_xyz[0], end.ball_xyz[1] - start.ball_xyz[1]) < 120
    ? interpolatePosition(start.ball_xyz, end.ball_xyz, fraction) : start.ball_xyz;
  if (ball !== start.ball_xyz) ball = smoothNativeBallHeight(before, start, end, after, fraction, ball);
  const next = new Map(end.players.map(player => [player.actor, player]));
  return {
    ...start,
    animation_tick: start.requested_display_tick + ticks * fraction,
    referee: start.referee && end.referee
      ? {...start.referee, xyz: interpolatePosition(start.referee.xyz, end.referee.xyz, fraction)}
      : start.referee,
    ball_xyz: ball,
    players: start.players.map(player => {
      const target = next.get(player.actor);
      const dx = target ? target.xyz[0] - player.xyz[0] : 0;
      const dy = target ? target.xyz[1] - player.xyz[1] : 0;
      const distance = Math.hypot(dx, dy);
      if (!player.on_pitch || !target?.on_pitch || target.side !== player.side ||
          distance > 40) return player;
      const startFacing = Number.isInteger(player.facing_raw) ? player.facing_raw * Math.PI / 180 : Math.atan2(dx, dy);
      const endFacing = Number.isInteger(target.facing_raw) ? target.facing_raw * Math.PI / 180 : startFacing;
      const turn = Math.atan2(Math.sin(endFacing - startFacing), Math.cos(endFacing - startFacing));
      return {...player, direction: startFacing + turn * fraction, moving: distance > .1, speed_per_tick: distance / ticks,
        xyz: interpolatePosition(player.xyz, target.xyz, fraction)};
    })
  };
}

function findReplayContacts(frames) {
  const byTick = new Map();
  const contactEvents = new Map();
  for (const frame of frames) {
    const tick = frame.requested_display_tick;
    if (!byTick.has(tick)) byTick.set(tick, frame);
    for (const event of [frame.commentary, ...(frame.recent_contacts ?? [])]) {
      if (event?.symbol === "EVENT_HEAD_IT" ||
          (event?.actor !== undefined &&
            (Object.hasOwn(keeperEventKinds, event.symbol) || distributionEvent(event.symbol) || crossEvent(event.symbol) || dribbleEvent(event.symbol ?? "") ||
             ["EVENT_PASS_SHORT_FORWARD", "EVENT_PASS_SHORT_RIGHT", "EVENT_DEFAULT_SHOT",
              "EVENT_SHOT_MADE_SURE", "EVENT_SHOT_LOW_DRIVE", "EVENT_SHOT_LOW_DRIVE_WET", "EVENT_SHOT_FROM_DISTANCE_LOW_DRIVE",
              "EVENT_SHOT_FROM_DISTANCE_HIGH_DRIVE"].includes(event.symbol)))) {
        contactEvents.set(event.index, event);
      }
    }
  }
  const contacts = [];
  for (const event of contactEvents.values()) {
    const tick = event.tick;
    if (distributionEvent(event.symbol)) {
      const contact = distributionContact(event, byTick);
      if (contact) contacts.push(contact);
      continue;
    }
    if (Object.hasOwn(keeperEventKinds, event.symbol)) {
      const contact = keeperContact(event, byTick);
      if (contact) contacts.push(contact);
      continue;
    }
    if (crossEvent(event.symbol) || dribbleEvent(event.symbol)) {
      const contact = attackingContact(event, byTick);
      if (contact) contacts.push(contact);
      continue;
    }
    const atContact = byTick.get(tick);
    const before = byTick.get(tick - 1);
    const after = byTick.get(tick + 1);
    if (!before || !atContact || !after || ![0, 1].includes(event.side_raw)) continue;
    const [x, y, z] = atContact.ball_xyz;
    const incoming = [x - before.ball_xyz[0], y - before.ball_xyz[1]];
    const outgoing = [after.ball_xyz[0] - x, after.ball_xyz[1] - y];
    const header = event.symbol === "EVENT_HEAD_IT";
    const shot = event.symbol === "EVENT_DEFAULT_SHOT" || event.symbol.startsWith("EVENT_SHOT_");
    const beforeSpeed = Math.hypot(...incoming);
    const afterSpeed = Math.hypot(...outgoing);
    if (header) {
      const dot = incoming[0] * outgoing[0] + incoming[1] * outgoing[1];
      if (z < .2 || beforeSpeed * afterSpeed < 20 || dot > beforeSpeed * afterSpeed * .92) continue;
    } else if (z > (shot ? .45 : .2) || afterSpeed < Math.max(shot ? 16 : 6, beforeSpeed + 3)) continue;
    const candidates = atContact.players.filter(player => player.on_pitch && player.side === event.side_raw &&
      (event.actor === undefined || event.actor === player.actor) &&
      Math.hypot(player.xyz[0] - x, player.xyz[1] - y) <= (header ? 6 : shot ? 12 : 8));
    if (candidates.length === 1) {
      contacts.push({actor: candidates[0].actor, time: atContact.capture_ms, tick:tick, eventTick:tick,
        kind: header ? "header" : shot ? "shot" : "pass", ball: [...atContact.ball_xyz], direction: Math.atan2(outgoing[0], outgoing[1])});
    }
  }
  return contacts;
}

function attackingContact(event, frames) {
  const tick = event.tick;
  const exact = frames.get(tick);
  const before = frames.get(tick - 1) ?? frames.get(tick - 2);
  const after = frames.get(tick + 1) ?? frames.get(tick + 2);
  const cross = crossEvent(event.symbol);
  const base = exact ?? before;
  if (!base || !after || (!before && !cross) || after.capture_ms - base.capture_ms > 360) return null;
  const actorAt = frame => frame?.players.find(player =>
    player.actor === event.actor && player.side === event.side_raw && player.on_pitch);
  const player = actorAt(base);
  const delta = (a, b) => [b[0] - a[0], b[1] - a[1]];
  if (!player || base.ball_xyz[2] > .25 || Math.hypot(...delta(base.ball_xyz, player.xyz)) > (cross ? 13 : 17)) return null;
  const outgoing = delta(base.ball_xyz, after.ball_xyz);
  const speed = Math.hypot(...outgoing) / (after.requested_display_tick - base.requested_display_tick);
  if (cross) {
    const following = frames.get(after.requested_display_tick + 1) ?? frames.get(after.requested_display_tick + 2);
    const last = actorAt(after);
    if (!following || !last || speed < 14 ||
        Math.hypot(...delta(after.ball_xyz, following.ball_xyz)) < 10 ||
        Math.hypot(...delta(after.ball_xyz, last.xyz)) < 17 ||
        (event.symbol.includes("_HIGH_") && following.ball_xyz[2] <= base.ball_xyz[2] + .08)) return null;
  } else {
    const first = actorAt(before);
    const last = actorAt(after);
    if (!exact || !first || !last || after.ball_xyz[2] > .25 ||
        Math.hypot(...delta(before.ball_xyz, first.xyz)) > 18 ||
        Math.hypot(...delta(after.ball_xyz, last.xyz)) > 18) return null;
    const holder = after.ball_holder ?? after.ball_owner_actor;
    const movement = delta(first.xyz, last.xyz);
    const travel = delta(before.ball_xyz, after.ball_xyz);
    const distance = Math.hypot(...movement);
    if ((holder != null && holder !== event.actor) || distance < 2 || speed < 1 ||
        movement[0] * travel[0] + movement[1] * travel[1] < .75 * distance * Math.hypot(...travel)) return null;
    outgoing[0] = movement[0];
    outgoing[1] = movement[1];
  }
  const fraction = (tick - base.requested_display_tick) / (after.requested_display_tick - base.requested_display_tick);
  const time = base.capture_ms + fraction * (after.capture_ms - base.capture_ms);
  return {actor: event.actor, tick, time, kind: cross ? "cross" : "dribble", direction: Math.atan2(...outgoing)};
}

function keeperContact(event, frames) {
  const tick = event.tick;
  const kind = keeperEventKinds[event.symbol];
  const exact = frames.get(tick);
  const before = frames.get(tick - 1) ?? frames.get(tick - 2);
  const after = frames.get(tick + 1) ?? frames.get(tick + 2);
  if (!before || !after) return null;
  const center = exact ?? after;
  const keeper = center.players.find(player => player.actor === event.actor &&
    player.side === event.side_raw && player.on_pitch && player.goalkeeper);
  if (!keeper) return null;

  const distance = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);
  const holder = frame => frame.ball_holder ?? frame.ball_owner_actor;
  if (kind === "catch") {
    if (holder(center) !== event.actor && holder(after) !== event.actor) return null;
  } else if (kind === "rush") {
    const previousKeeper = before.players.find(player => player.actor === event.actor);
    if (!previousKeeper || distance(previousKeeper.xyz, keeper.xyz) < 1) return null;
  } else {
    if (holder(after) === event.actor || distance(center.ball_xyz, keeper.xyz) > (kind === "miss" ? 70 : 45)) return null;
    const next = frames.get(after.requested_display_tick + 1) ?? frames.get(after.requested_display_tick + 2);
    if (kind !== "miss" && !next) return null;
    if (kind !== "miss" && distance(next.ball_xyz, keeper.xyz) <= distance(after.ball_xyz, keeper.xyz) &&
        distance(center.ball_xyz, keeper.xyz) >= distance(after.ball_xyz, keeper.xyz)) return null;
  }
  const directionFrom = kind === "catch" ? before.ball_xyz : center.ball_xyz;
  const ratio = (tick - before.requested_display_tick) / (after.requested_display_tick - before.requested_display_tick);
  const time = exact?.capture_ms ?? before.capture_ms + ratio * (after.capture_ms - before.capture_ms);
  if (after.capture_ms - before.capture_ms > 480) return null;
  return {actor: event.actor, time, tick, kind, ball: [...center.ball_xyz], direction: Math.atan2(directionFrom[0] - keeper.xyz[0], directionFrom[1] - keeper.xyz[1])};
}


class MatchAlerts {
  constructor() { this.reset(); }
  reset() { this.floor = null; this.tick = null; this.seen = new Set(); }
  update(events, tick) {
    if (this.tick === null || tick < this.tick) {
      this.reset(); this.floor = tick; this.tick = tick; return null;
    }
    this.tick = tick;
    const priority = {goal: 10, disallowed: 9, red: 8, secondYellow: 8, penaltyKick: 7,
      yellow: 6, injury: 5, sub: 4, subs: 4, halfTime: 3, fullTime: 3};
    const fresh = events.filter(event => event.tick > this.floor && event.tick <= tick && event.tick >= tick - 16
      && priority[event.kind] && !this.seen.has(JSON.stringify(event)));
    for (const event of fresh) this.seen.add(JSON.stringify(event));
    return fresh.sort((a,b) => b.tick-a.tick || priority[b.kind]-priority[a.kind])[0] ?? null;
  }
}

class LiveMatchBuffer {
  static delayTicks = 8;
  static idleMs = 450;

  constructor() {
    this.clear();
  }

  clear() {
    this.frames = [];
    this.presented = null;
    this.stream = null;
    this.lastAdvance = 0;
    this.contacts = [];
    this.contactsDirty = true;
  }

  push(frame, stream, receivedAt) {
    this.contactsDirty = true;
    let previous = this.frames.at(-1);
    const tick = frame.requested_display_tick;
    const reset = !previous || this.stream !== stream ||
      tick < previous.requested_display_tick ||
      frame.team_names?.some((name, side) => name !== previous.team_names?.[side]);
    if (reset) {
      this.clear();
      this.stream = stream;
      previous = undefined;
    }

    // FM can skip stopped play. Drop interpolation history without resetting the match.
    if (previous && tick - previous.requested_display_tick > LiveMatchBuffer.delayTicks) {
      this.frames = [];
      this.presented = null;
      previous = undefined;
    }

    if (previous && tick === previous.requested_display_tick) {
      const events = new Map();
      for (const event of [...(previous.recent_contacts ?? []), previous.commentary,
        ...(frame.recent_contacts ?? []), frame.commentary]) {
        if (event) events.set(event.index, event);
      }
      this.frames[this.frames.length - 1] = {
        ...frame, capture_ms: previous.capture_ms, recent_contacts: [...events.values()]
      };
    } else {
      this.frames.push({...frame, capture_ms: receivedAt});
      this.lastAdvance = receivedAt;
      if (this.frames.length > 64) this.frames.shift();
    }
    return reset;
  }

  read(now) {
    const latest = this.frames.at(-1);
    if (!latest) return null;
    const paused = now - this.lastAdvance >= LiveMatchBuffer.idleMs;
    const cutoff = latest.requested_display_tick - LiveMatchBuffer.delayTicks;
    const target = paused ? latest : this.frames.findLast(frame => frame.requested_display_tick <= cutoff);
    if (!this.presented || (target && target.requested_display_tick >= this.presented.requested_display_tick)) {
      this.presented = target ?? this.frames[0];
    }
    if (this.contactsDirty) {
      this.contacts = findReplayContacts(this.frames);
      this.contactsDirty = false;
    }
    const contacts = this.contacts;
    return {frame: this.presented, paused, contacts: paused
      ? contacts.filter(contact => Math.abs(contact.tick - this.presented.requested_display_tick) <= 1)
      : contacts};
  }
}

function createMatchWebGL(canvas) {
  const gl = canvas.getContext("webgl", {alpha: false, antialias: true});
  if (!gl) throw new Error("WebGL jest niedostępny w tym oknie.");
  const program = gl.createProgram();

  function attach(type, source) {
    const shader = gl.createShader(type);
    gl.shaderSource(shader, source);
    gl.compileShader(shader);
    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader));
    gl.attachShader(program, shader);
    gl.deleteShader(shader);
  }

  attach(gl.VERTEX_SHADER, `
    attribute vec3 position;
    attribute vec3 color;
    varying vec3 shade;
    uniform vec2 scale;
    uniform vec2 center;
    uniform vec2 orbit;
    uniform vec2 tilt;
    void main() {
      // Camera handedness follows the native horizontal pitch.
      vec2 relative = position.xy - center;
      float horizontal = -relative.x * orbit.x - relative.y * orbit.y;
      float down = -relative.x * orbit.y + relative.y * orbit.x;
      float depth = down * tilt.x + position.z * tilt.y;
      float vertical = position.z * tilt.x - down * tilt.y;
      gl_Position = vec4(horizontal * scale.x, vertical * scale.y, -depth * 0.5, 1.0 - depth / 2.8);
      shade = color;
    }`);
  attach(gl.FRAGMENT_SHADER, `
    precision mediump float;
    varying vec3 shade;
    void main() { gl_FragColor = vec4(shade, 1.0); }`);
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  gl.enable(gl.DEPTH_TEST);
  gl.clearColor(.068, .111, .141, 1);
  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
  for (const [index, name] of ["position", "color"].entries()) {
    const attribute = gl.getAttribLocation(program, name);
    gl.enableVertexAttribArray(attribute);
    gl.vertexAttribPointer(attribute, 3, gl.FLOAT, false, 24, index * 12);
  }
  const scale = gl.getUniformLocation(program, "scale");
  const centerUniform = gl.getUniformLocation(program, "center");
  const orbit = gl.getUniformLocation(program, "orbit");
  const tilt = gl.getUniformLocation(program, "tilt");
  const goalBallState = {};
  let pitchVertices = [];
  let pitchSize = "";

  function render(frame, yaw, angle, time, contacts, zoom = 1, center = [0, 0]) {
    const pixelRatio = Math.min(2, window.devicePixelRatio || 1);
    const width = Math.max(1, Math.round(canvas.clientWidth * pixelRatio));
    const height = Math.max(1, Math.round(canvas.clientHeight * pixelRatio));
    if (canvas.width !== width || canvas.height !== height) {
      canvas.width = width;
      canvas.height = height;
    }
    gl.viewport(0, 0, width, height);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    if (!frame) { goalBallState.key = null; return; }
    const cosYaw = Math.cos(yaw), sinYaw = Math.sin(yaw);
    const cosTilt = Math.cos(angle), sinTilt = Math.sin(angle);
    const halfWidth = frame.pitch_width / frame.pitch_length / 2;
    let maxX = 0, maxY = 0;
    for (const x of [-halfWidth, halfWidth]) {
      for (const y of [-.5, .5]) {
        const across = -x * cosYaw - y * sinYaw;
        const down = -x * sinYaw + y * cosYaw;
        const perspective = 1 / (1 - down * cosTilt / 2.8);
        maxX = Math.max(maxX, Math.abs(across * perspective));
        maxY = Math.max(maxY, Math.abs(down * sinTilt * perspective));
      }
    }
    const fieldScale = Math.min(width * .9 / maxX, height * .8 / maxY) * zoom;
    gl.uniform2f(scale, fieldScale / width, fieldScale / height);
    gl.uniform2f(centerUniform, ...center);
    gl.uniform2f(orbit, cosYaw, sinYaw);
    gl.uniform2f(tilt, cosTilt, sinTilt);

    const dimensions = frame.pitch_width + "/" + frame.pitch_length;
    if (pitchSize !== dimensions) {
      pitchVertices = makeWebGLPitch(frame.pitch_width, frame.pitch_length);
      pitchSize = dimensions;
    }
    const vertices = pitchVertices.concat(makeWebGLBenchPlayers(frame),makeWebGLWarmups(frame));
    for (const actor of frame.players) {
      if (actor.on_pitch) addWebGLPlayer(vertices, frame, actor, time, contacts.get(actor.actor));
    }
    if (frame.referee) addWebGLPlayer(vertices, frame, {...frame.referee, actor: 0}, time, null, true);

    for (const assistant of webglAssistantActors(frame)) {
      addWebGLPlayer(vertices,frame,assistant,time,null,true);
      const [ax,ay]=webglFieldPoint(assistant.xyz,frame);
      const facing=assistant.facing_raw*Math.PI/180;
      webglAssistantFlag(vertices,ax+.004*Math.cos(facing),ay-.004*Math.sin(facing),frame.pitch_length,9/frame.pitch_length);
    }
    const displayedBall = webglGoalBall(frame,goalBallState);
    const [x, y] = webglFieldPoint(displayedBall, frame);
    const ballRadius = webglGoal.ballRadius/frame.pitch_length;
    const z = Math.max(0, displayedBall[2]) / (.02 * frame.pitch_length) + ballRadius;
    const shadow = .0048;
    webglQuad(vertices, [x-shadow,y,.0004], [x,y-shadow,.0004],
      [x+shadow,y,.0004], [x,y+shadow,.0004], [.08,.19,.12]);
    addWebGLOctahedron(vertices, x, y, z, ballRadius, webglWhite);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(vertices), gl.DYNAMIC_DRAW);
    gl.drawArrays(gl.TRIANGLES, 0, vertices.length / 6);
    return {
      project(x, y, z) {
        const dx = x - center[0], dy = y - center[1];
        const across = -dx * cosYaw - dy * sinYaw;
        const down = -dx * sinYaw + dy * cosYaw;
        const perspective = 1 - (down * cosTilt + z * sinTilt) / 2.8;
        const nx = across * fieldScale / width / perspective;
        const ny = (z * cosTilt - down * sinTilt) * fieldScale / height / perspective;
        return [(nx + 1) * canvas.clientWidth / 2, (1 - ny) * canvas.clientHeight / 2];
      },
      drag(dx, dy) {
        const horizontal = 2 * dx * width / (canvas.clientWidth * fieldScale);
        const down = 2 * dy * height / (canvas.clientHeight * fieldScale * sinTilt);
        return [horizontal * cosYaw + down * sinYaw, horizontal * sinYaw - down * cosYaw];
      }
    };
  }

  return render;
}

function webglFieldPoint([x, y], frame) {
  return [(x - frame.pitch_width / 2) / frame.pitch_length, (y - frame.pitch_length / 2) / frame.pitch_length];
}


// Presentation-only geometry in the same display units as native XY.
const webglGoal = {halfMouth:40, bar:27, depth:35, ballRadius:1.1};

function webglAssistantActors(frame) {
  // shortcut: officials are visual guides; replace with validated native assistant slots when available.
  return [-1, 1].map((half, index) => {
    const keeper=frame.players.find(p=>p.on_pitch && p.goalkeeper && Math.sign(p.xyz[1]-frame.pitch_length/2)===half);
    const defenders = frame.players.filter(p => p.on_pitch && (!keeper || p.side===keeper.side))
      .map(p => p.xyz[1]).sort((a, b) => half * (b - a));
    const line = defenders[Math.min(1, defenders.length - 1)] ?? frame.pitch_length / 2;
    const target = half < 0 ? Math.min(line, frame.ball_xyz[1]) : Math.max(line, frame.ball_xyz[1]);
    const y = Math.max(half < 0 ? 0 : frame.pitch_length / 2,
      Math.min(half < 0 ? frame.pitch_length / 2 : frame.pitch_length - 1, target));
    return {actor: -1-index, assistant:true, side:index, on_pitch:true,
      xyz:[index === 0 ? -12 : frame.pitch_width+12, y, 0], facing_raw:index === 0 ? 90 : 270};
  });
}



function webglUnusedReserves(frame) {
  return frame.players.filter(p=>!p.on_pitch && p.lineup_state_raw===8);
}

function webglWarmupActors(frame) {
  // shortcut: warming is presentation-only; native unused-reserve identity is not a native warmup instruction.
  const result=[], tick=frame.animation_tick??frame.requested_display_tick;
  for(const side of [0,1]) for(const [index,player] of webglUnusedReserves(frame).filter(p=>p.side===side).slice(0,3).entries()) {
    const phase=(tick+index*17)*Math.PI*2/120;
    const speed=Math.cos(phase)*55*Math.PI*2/120;
    result.push({actor:-101-side*10-index,source_actor:player.actor,side,on_pitch:true,
      xyz:[-38-index*6,frame.pitch_length*(side===0?.22:.78)+55*Math.sin(phase),0],
      facing_raw:speed>=0?0:180,moving:Math.abs(speed)>.12,speed_per_tick:Math.abs(speed),
      visualKit:frame.team_colours?.[side]??webglKits[side]});
  }
  return result;
}

function webglBenchPlayers(frame) {
  const warming=new Set(webglWarmupActors(frame).map(p=>p.source_actor));
  return webglUnusedReserves(frame).filter(p=>!warming.has(p.actor));
}

function makeWebGLWarmups(frame) {
  const out=[],tick=frame.animation_tick??frame.requested_display_tick;
  for(const actor of webglWarmupActors(frame)) {
    const begin=out.length,[x,y]=webglFieldPoint(actor.xyz,frame),scale=18/frame.pitch_length/.022;
    addWebGLPlayer(out,frame,actor,tick*60/320*1000,null);
    for(let i=begin;i<out.length;i+=6){out[i]=x+(out[i]-x)*scale;out[i+1]=y+(out[i+1]-y)*scale;out[i+2]*=scale;}
  }
  return out;
}

function webglMedicalTeam(out,width,length) {
  const x=-width/length/2-72/length;
  const white=[.92,.94,.93],green=[.14,.42,.33],skin=[.66,.47,.33];
  const box=(dx,dy,z,w,d,h,color)=>webglBox(out,x+dx/length,dy/length,z/length,w/length,d/length,h/length,0,color);
  for(const y of [-12,12]) {
    box(0,y,8,3.8,5.5,7.3,green);
    addWebGLOctahedron(out,x,y/length,17.4/length,2/length,skin);
    for(const limb of [-1,1]) {
      box(0,y+limb*1.6,1,1.8,1.8,7.3,white);
      box(1,y+limb*1.6,0,3.5,2.1,1.2,[.08,.09,.10]);
      box(0,y+limb*3.4,8.5,1.6,1.6,6.6,green);
    }
    box(2,y,12, .5,3.2,1.2,white);box(2,y,11.1,.5,1.2,3.0,white);
  }
  // A parked empty stretcher and first-aid bag, without an invented injury/dispatch event.
  box(-4,0,1,8,18,1.7,[.25,.30,.31]);box(-4,0,2.7,6,16,1.2,[.82,.38,.12]);
  for(const side of [-1,1]) box(-4,side*10,1.5,1,5,1,[.65,.69,.70]);
  box(6,0,.2,4,5,4,[.85,.88,.87]);box(8.1,0,1.5,.4,3.0,.8,[.12,.42,.33]);
  box(8.1,0,.7,.4,.8,2.4,[.12,.42,.33]);
}

function webglBenchStructure(out,width,length,side,row=0) {
  const x=-width/length/2-(72+row*28)/length, y=(side===0?-1:1)*100/length;
  webglBox(out,x,y,0,20/length,155/length,7/length,0,[.16,.22,.28]);
  webglBox(out,x-8/length,y,0,3/length,155/length,12/length,0,[.19,.25,.31]);
  // Open frame keeps the seated figures visible from the broadcast camera.
  webglBox(out,x-8/length,y,22/length,1.4/length,160/length,1.4/length,0,[.31,.38,.43]);
  for(const end of [-1,1]) {
    webglBox(out,x-8/length,y+end*79/length,0,1.4/length,1.4/length,22/length,0,[.31,.38,.43]);
    webglBox(out,x,y+end*79/length,22/length,23/length,1.4/length,1.4/length,0,[.31,.38,.43]);
  }
  for(let i=0;i<12;i++) {
    const seatY=y+(i-5.5)*12/length;
    webglBox(out,x,seatY,7/length,13/length,9/length,2/length,0,[.28,.43,.58]);
    webglBox(out,x-5.5/length,seatY,9/length,1.2/length,8/length,6/length,0,[.25,.39,.53]);
  }
}

function makeWebGLBenchPlayers(frame) {
  const out=[], next=[0,0], length=frame.pitch_length;
  for(const player of webglBenchPlayers(frame)) {
    const side=player.side, index=next[side]++, row=Math.floor(index/12), slot=index%12;
    if(row>0 && slot===0) webglBenchStructure(out,frame.pitch_width,length,side,row);
    const x=-frame.pitch_width/length/2-(72+28*row)/length;
    const y=((side===0?-1:1)*100+(slot-5.5)*12)/length;
    const kit=frame.team_colours?.[side]??webglKits[side], shorts=[.10,.13,.17],skin=[.66,.47,.33];
    const box=(dx,dy,z,w,d,h,color)=>webglBox(out,x+dx/length,y+dy/length,z/length,w/length,d/length,h/length,0,color);
    box(0,0,9,4,5,2,shorts); box(-.5,0,11,3.8,5.5,6.2,kit);
    // Bench backs are on -X; faces, knees and feet point +X toward the pitch.
    box(-.3,0,17.2,3.4,3.6,3.8,skin);
    box(1.8,0,18.4,1.1,.8,1.2,skin);
    for(const eye of [-1,1])box(1.51,eye*.75,19.7,.18,.38,.38,[.07,.06,.05]);
    for(const limb of [-1,1]) {
      box(3,limb*1.6,9,7,2.1,2.1,shorts);
      box(6.1,limb*1.6,1.3,1.8,1.8,7.7,kit);
      box(7.5,limb*1.6,.1,4,2.2,1.5,[.08,.09,.10]);
      box(0,limb*3.4,11.3,2,1.6,4.7,kit);
      box(3.1,limb*3.4,10.6,4.6,1.5,1.5,skin);
    }
  }
  return out;
}

function webglGaitStep(state,actor,tick) {
  const previous=state.gaitSample;
  const dt=previous?tick-previous.tick:0;
  const distance=previous?Math.hypot(actor.xyz[0]-previous.xyz[0],actor.xyz[1]-previous.xyz[1]):0;
  const continuous=previous && dt>=0 && dt<=3 && distance<120;
  if(!continuous){state.gaitPhase=0;state.gaitSpeed=0;}
  const measured=continuous && dt>0 ? distance/dt : 0;
  const target=actor.moving===false ? 0 : actor.speed_per_tick??measured;
  if(dt>0 && continuous) state.gaitSpeed+=(target-state.gaitSpeed)*(1-Math.exp(-dt*2));
  if(continuous && dt>0 && distance>.15)state.gaitHeading=Math.atan2(actor.xyz[0]-previous.xyz[0],actor.xyz[1]-previous.xyz[1]);
  if(!continuous)state.gaitHeading=undefined;
  state.gaitSample={tick,xyz:[...actor.xyz]};
  return {distance:continuous?distance:0, speed:state.gaitSpeed??0, dt:continuous?dt:0,
    heading:state.gaitHeading,continuous:!!continuous};
}

function webglGoalBall(frame, state) {
  const raw = frame.ball_xyz;
  const tick = frame.animation_tick ?? frame.requested_display_tick;
  const key = [frame.pitch_width, frame.pitch_length, ...(frame.team_names ?? []), ...(frame.club_uids ?? [])].join('/');
  const valid = state.key === key && tick >= state.tick && tick-state.tick <= 6 &&
    Math.hypot(raw[0]-state.raw[0], raw[1]-state.raw[1]) < frame.pitch_length / 3;
  if (!valid) state.trap = null;
  if (valid && !state.trap) {
    for (const side of [-1, 1]) {
      const line = side < 0 ? 0 : frame.pitch_length-1;
      const from = (state.raw[1]-line)*side, to = (raw[1]-line)*side;
      if (from <= 0 && to > 0) {
        const fraction = -from/(to-from);
        const x = state.raw[0]+(raw[0]-state.raw[0])*fraction-frame.pitch_width/2;
        const z = state.raw[2]+(raw[2]-state.raw[2])*fraction;
        if (Math.abs(x) < webglGoal.halfMouth-webglGoal.ballRadius && z >= 0 && z < webglGoal.bar*.02)
          state.trap = {side, line};
      }
    }
  }
  if (state.trap && (raw[1]-state.trap.line)*state.trap.side <= 0) state.trap = null;
  state.key=key; state.tick=tick; state.raw=[...raw];
  if (!state.trap) return raw;
  const {side,line}=state.trap, r=webglGoal.ballRadius;
  // Only constrain the rendered ball after an observed mouth crossing; never write to FM or its samples.
  return [Math.max(frame.pitch_width/2-webglGoal.halfMouth+r,
      Math.min(frame.pitch_width/2+webglGoal.halfMouth-r,raw[0])),
    line+side*Math.min(webglGoal.depth-r,Math.max(r,(raw[1]-line)*side)),
    Math.max(0,Math.min((webglGoal.bar-2*r)*.02,raw[2]))];
}

function webglAssistantFlag(out, x, y, length, gripZ=0) {
  const scale=1/length;
  webglBox(out,x,y,gripZ-7*scale,.35*scale,.35*scale,8*scale,0,[.18,.19,.20]);
  for (let col=0;col<2;col++) for(let row=0;row<2;row++)
    webglBox(out,x+(col+.5)*2*scale,y,gripZ+(-7+row*2)*scale,2*scale,.3*scale,2*scale,0,
      (row+col)%2 ? [1,.35,.04] : [1,.91,.12]);
}

function webglTriangle(out, a, b, c, rgb) {
  out.push(...a, ...rgb, ...b, ...rgb, ...c, ...rgb);
}

function webglQuad(out, a, b, c, d, rgb) {
  webglTriangle(out, a, b, c, rgb);
  webglTriangle(out, a, c, d, rgb);
}

function webglLine(out, ax, ay, bx, by) {
  const factor = .0008 / Math.hypot(bx - ax, by - ay);
  const dx = (by - ay) * factor;
  const dy = (ax - bx) * factor;
  const z = .0002;
  webglQuad(out, [ax+dx,ay+dy,z], [bx+dx,by+dy,z], [bx-dx,by-dy,z], [ax-dx,ay-dy,z], webglLines);
}

function webglOutline(out, points) {
  for (let i = 1; i < points.length; i++) webglLine(out, ...points[i-1], ...points[i]);
}

function webglNetPanel(out, origin, across, down, columns, rows) {
  const cord = [.59, .68, .64];
  const point = (u, v) => origin.map((value, axis) => value + across[axis] * u + down[axis] * v);
  for (let i = 0; i <= columns; i++) {
    const u = i / columns;
    webglQuad(out, point(u - .007, 0), point(u + .007, 0), point(u + .007, 1), point(u - .007, 1), cord);
  }
  for (let i = 0; i <= rows; i++) {
    const v = i / rows;
    webglQuad(out, point(0, v - .014), point(1, v - .014), point(1, v + .014), point(0, v + .014), cord);
  }
}

function makeWebGLPitch(width, length) {
  const out = [];
  const half = width / length / 2;
  const start = -.5;
  const end = .5 - 1 / length;
  // Cached, single-mesh surroundings: runoff, walkway, technical areas and benches.
  const runoff = 55/length, border = 95/length;
  webglQuad(out,[-half-border,start-border,-.0006],[half+border,start-border,-.0006],
    [half+border,end+border,-.0006],[-half-border,end+border,-.0006],[.21,.23,.23]);
  webglQuad(out,[-half-runoff,start-runoff,-.0003],[half+runoff,start-runoff,-.0003],
    [half+runoff,end+runoff,-.0003],[-half-runoff,end+runoff,-.0003],[.13,.29,.19]);
  for(const side of [-1,1]) {
    const near=side*18/length, far=side*120/length;
    webglOutline(out,[[-half-30/length,near],[-half-30/length,far],[-half-5/length,far],[-half-5/length,near]]);
    webglBenchStructure(out,width,length,side<0?0:1);
  }
  for(const x of [-half,half]) for(const y of [start,end]) {
    const flagX=x+Math.sign(x)*2/length;
    webglBox(out,flagX,y,0,.4/length,.4/length,15/length,0,webglWhite);
    webglBox(out,flagX+2/length,y,11/length,4/length,.3/length,4/length,0,[1,.85,.1]);
  }
  for (let i = 0; i < 12; i++) {
    const y = start + (end - start) * i / 12;
    const nextY = start + (end - start) * (i + 1) / 12;
    webglQuad(out, [-half,y,0], [half,y,0], [half,nextY,0], [-half,nextY,0], webglTurf[i % 2]);
  }
  webglOutline(out, [[-half,start], [half,start], [half,end], [-half,end], [-half,start]]);
  webglLine(out, -half, 0, half, 0);
  webglOutline(out, Array.from({length: 49}, (_, i) => {
    const radians = i * Math.PI / 24;
    return [.085 * Math.cos(radians), .085 * Math.sin(radians)];
  }));
  webglMedicalTeam(out,width,length);
  const mouth = webglGoal.halfMouth / length;
  const bar = webglGoal.bar / length;
  for (const side of [-1, 1]) {
    const line = side < 0 ? start : end;
    for (const [halfWidth, depth] of [[.19,.15], [.087,.05]]) {
      const inside = line - depth * side;
      webglOutline(out, [[-halfWidth,line], [-halfWidth,inside], [halfWidth,inside], [halfWidth,line]]);
    }
    webglBox(out, 0, line, bar, mouth * 2, .002, .002, 0, webglWhite);
    for (const x of [-mouth, mouth]) webglBox(out, x, line, 0, .002, .002, bar, 0, webglWhite);
    const depth = webglGoal.depth / length * side;
    webglNetPanel(out, [-mouth, line + depth, bar], [2 * mouth, 0, 0], [0, 0, -bar], 8, 3);
    webglNetPanel(out, [-mouth, line, bar], [2 * mouth, 0, 0], [0, depth, 0], 8, 3);
    for (const x of [-mouth, mouth]) {
      webglNetPanel(out, [x, line, bar], [0, depth, 0], [0, 0, -bar], 3, 3);
    }
  }
  return out;
}

function webglBox(out, x, y, z, width, length, height, angle, rgb) {
  const c = Math.cos(angle);
  const s = Math.sin(angle);
  const points = [[-1,-1], [1,-1], [1,1], [-1,1]].map(([u, v]) => [
    x + u * width/2 * c + v * length/2 * s, y - u * width/2 * s + v * length/2 * c, z
  ]);
  const top = points.map(([px, py]) => [px, py, z + height]);
  webglQuad(out, ...top, rgb);
  for (let i = 0; i < 4; i++) {
    const next = (i + 1) % 4;
    const light = [.76, .90, .98, .84][i];
    webglQuad(out, points[i], points[next], top[next], top[i], rgb.map(value => value * light));
  }
}

function addWebGLOctahedron(out, x, y, z, radius, rgb) {
  const middle = [[x+radius,y,z], [x,y+radius,z], [x-radius,y,z], [x,y-radius,z]];
  for (let i = 0; i < 4; i++) {
    const next = (i+1) % 4;
    const light = [.96,.85,.92,.78][i];
    webglTriangle(out, [x,y,z+radius], middle[i], middle[next], rgb.map(value => value * light));
    webglTriangle(out, [x,y,z-radius], middle[i], middle[next], rgb.map(value => value * light * .83));
  }
}

function addWebGLPlayer(out, frame, actor, time, contact, referee = false) {
  const [x, y] = webglFieldPoint(actor.xyz, frame);
  const drawingContact = contact?.actor === actor.actor;
  const swing = drawingContact ? Math.max(0, 1 - Math.abs(contact.offset)) : 0;
  const kick = swing * ({shot: .009, cross: .011, pass: .005, dribble: .0035}[contact?.kind] ?? 0);
  const keeperPose = actor.goalkeeper && drawingContact && Object.values(keeperEventKinds).includes(contact.kind) ? contact.kind : null;
  const direction = kick > 0 || keeperPose ? contact.direction : actor.direction ?? (actor.facing_raw || 0) * Math.PI / 180;
  const outfit = actor.visualKit ?? (referee ? webglRefereeKit : (actor.goalkeeper ? webglKeeperKits : webglKits)[actor.side]);
  const stride = actor.moving ? Math.sin(time / 80 + actor.actor) * .0028 : 0;
  const shorts = [.10, .12, .14];
  const skin = [.73, .54, .39];
  const jump = contact?.kind === "header" ? swing * .0035 :
    (keeperPose === "punch" || keeperPose === "catch" ? swing * .002 : 0);
  const diving = keeperPose === "parry" || keeperPose === "miss";
  const lean = diving ? swing * .009 :
    swing * ({shot: .0016, cross: .002, dribble: .0014}[contact?.kind] ?? 0);
  const lowered = diving ? swing * .006 : 0;
  const bodyX = x + lean * Math.sin(direction);
  const bodyY = y + lean * Math.cos(direction);
  webglBox(out, bodyX, bodyY, .010 + jump - lowered, .007, .004, .007, direction, outfit);
  webglBox(out, x, y, .007 + jump, .006, .0038, .003, direction, shorts);
  addWebGLOctahedron(out, bodyX, bodyY, .019 + jump - lowered, .003, skin);
  for (const side of [-1, 1]) {
    const forward = side * stride + (side === 1 ? kick : 0);
    const offsetX = side * .0018 * Math.cos(direction) + forward * Math.sin(direction);
    const offsetY = -side * .0018 * Math.sin(direction) + forward * Math.cos(direction);
    webglBox(out, x + offsetX, y + offsetY, jump, .0022, .0026, .007, direction, outfit);
    const reach = keeperPose ? swing * (diving ? .014 : .007) : 0;
    const armX = side * (.004 * Math.cos(direction) - stride * Math.sin(direction)) + reach * Math.sin(direction);
    const armY = side * (-.004 * Math.sin(direction) - stride * Math.cos(direction)) + reach * Math.cos(direction);
    const armZ = .011 + jump - lowered +
      ((keeperPose === "catch" || keeperPose === "punch" || contact?.kind === "cross") ? swing * .004 : 0);
    webglBox(out, x + armX, y + armY, armZ, .0016, .0021, .005, direction, outfit);
    if (actor.goalkeeper) {
      webglBox(out, x + armX, y + armY, armZ - .0016, .0019, .0022, .0022, direction, webglWhite);
    }
  }
}

function heldBallPresentation(frame) {
  const holder = frame.players.find(player => player.actor === frame.ball_holder && player.on_pitch);
  if (!holder) return null;
  if (holder.goalkeeper && holder.hands_state_raw > 0) return {actor:holder.actor, mode:"keeperHold"};
  if (!holder.goalkeeper && [0x75,0x76,0x77].includes(holder.planned_action_raw)
      && [0x1c2,0x1c3,0x75,0x76,0x77].includes(holder.action_raw)) return {actor:holder.actor, mode:"throwHold"};
  return null;
}

function distributionContact(event, frames) {
  const center=frames.get(event.tick),before=frames.get(event.tick-1),after=frames.get(event.tick+1);
  if(!center || !before || !after || ![0,1].includes(event.side_raw)) return null;
  const actor=center.players.find(p=>p.actor===event.actor && p.side===event.side_raw && p.on_pitch);
  if(!actor) return null;
  const throwing=event.symbol==="EVENT_TAKE_THROW_IN" || event.symbol==="EVENT_TAKE_THROW_IN_NO_DEST";
  if(throwing ? actor.goalkeeper : !actor.goalkeeper) return null;
  const distance=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1]);
  const holder=after.ball_holder ?? after.ball_owner_actor;
  const travel=[after.ball_xyz[0]-center.ball_xyz[0],after.ball_xyz[1]-center.ball_xyz[1]];
  if(holder===actor.actor || distance(center.ball_xyz,actor.xyz)>15 || Math.hypot(...travel)<8 ||
     distance(after.ball_xyz,actor.xyz)<distance(center.ball_xyz,actor.xyz)+5) return null;
  const keeperThrow=!throwing && [actor.action_raw,actor.planned_action_raw].includes(0x7e);
  return {actor:actor.actor,tick:event.tick,time:center.capture_ms,kind:throwing?"throwIn":keeperThrow?"keeperThrow":"keeperKick",
    ball:[...center.ball_xyz],direction:Math.atan2(...travel)};
}

function smoothNativeBallHeight(before, start, end, after, fraction, ball) {
  const points=[before,start,end,after];
  if(points.some(f=>!f || f.ball_xyz[2]<=.04 || (f.ball_holder ?? f.ball_owner_actor))) return ball;
  for(let i=1;i<4;i++) {
    if(points[i].requested_display_tick-points[i-1].requested_display_tick!==1 ||
       points[i].pitch_length!==start.pitch_length || points[i].pitch_width!==start.pitch_width ||
       Math.hypot(points[i].ball_xyz[0]-points[i-1].ball_xyz[0],points[i].ball_xyz[1]-points[i-1].ball_xyz[1])>=120) return ball;
  }
  if(points.slice(1,3).some(f=>[f.commentary,...(f.recent_contacts??[])].some(e=>e?.tick===f.requested_display_tick))) return ball;
  const [zb,z0,z1,za]=points.map(f=>f.ball_xyz[2]);
  const d=z1-z0;
  const tangent=(a,b)=>a*b>0?2*a*b/(a+b):0;
  let m0=tangent(z0-zb,d),m1=tangent(d,za-z1);
  if(d!==0 && (m0+m1)/d>3){const scale=3*d/(m0+m1);m0*=scale;m1*=scale;}
  const t=fraction,t2=t*t,t3=t2*t;
  const z=(2*t3-3*t2+1)*z0+(t3-2*t2+t)*m0+(-2*t3+3*t2)*z1+(t3-t2)*m1;
  return [ball[0],ball[1],Math.min(Math.max(z,Math.min(z0,z1)),Math.max(z0,z1))];
}
