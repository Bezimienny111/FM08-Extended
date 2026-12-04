import * as THREE from "three";

const vector = (x, y, z) => new THREE.Vector3(x, y, z);

export function parseBvh(text) {
  const sections = text.split(/\bMOTION\s+/);
  const tokens = sections[0].match(/\S+/g);
  const joints = new Map();
  let cursor = 0;
  let channels = 0;
  function expect(token) {
    if (tokens[cursor++] !== token) throw new Error("Invalid CMU BVH hierarchy: " + token);
  }
  function joint(type, parent) {
    const end = type === "End";
    const name = tokens[cursor++];
    if (end && name !== "Site") throw new Error("Invalid CMU BVH endpoint");
    expect("{");
    expect("OFFSET");
    const offset = vector(...tokens.slice(cursor, cursor += 3).map(Number));
    const item = {parent, offset, start:channels, order:[]};
    if (!end) {
      expect("CHANNELS");
      const count = Number(tokens[cursor++]);
      item.order = tokens.slice(cursor, cursor += count);
      channels += count;
      joints.set(name, item);
      while (tokens[cursor] !== "}") joint(tokens[cursor++], item);
    } else {
      parent.tip = offset;
    }
    expect("}");
  }
  expect("HIERARCHY");
  expect("ROOT");
  joint("ROOT", null);
  const lines = sections[1].trim().split(/\r?\n/);
  const count = Number(lines.shift().split(":")[1]);
  const step = Number(lines.shift().split(":")[1]);
  const rows = lines.map(line => line.trim().split(/\s+/).map(Number));
  if (rows.length !== count || !Number.isFinite(step) || step <= 0 ||
      rows.some(row => row.length !== channels || !row.every(Number.isFinite))) {
    throw new Error("Invalid CMU BVH motion");
  }
  function pose(index) {
    const row = rows[index];
    const world = new Map();
    for (const [name, item] of joints) {
      const position = item.offset.clone();
      const rotation = new THREE.Quaternion();
      for (const [i, channel] of item.order.entries()) {
        const value = row[item.start + i];
        const axis = channel[0].toLowerCase();
        if (channel.endsWith("position")) position[axis] += value;
        else rotation.multiply(new THREE.Quaternion().setFromAxisAngle(
          vector(axis === "x" ? 1 : 0, axis === "y" ? 1 : 0, axis === "z" ? 1 : 0),
          THREE.MathUtils.degToRad(value)));
      }
      const parent = world.get(item.parent);
      if (parent) {
        position.applyQuaternion(parent.rotation).add(parent.position);
        rotation.premultiply(parent.rotation);
      }
      world.set(item, {position, rotation});
      world.set(name, {position, rotation});
    }
    return world;
  }
  return {joints, count, step, pose};
}

export function toeTip(capture, pose, side) {
  const name = side + "ToeBase";
  const source = pose.get(name);
  return capture.joints.get(name).tip.clone().applyQuaternion(source.rotation).add(source.position);
}

const bindings = [
  ["body", "Hips"],
  ["left_thigh", "LeftUpLeg", "LeftLeg", "left_knee"],
  ["left_knee", "LeftLeg", "LeftFoot", "left_ankle"],
  ["left_ankle", "LeftFoot", "LeftToeBase"],
  ["right_thigh", "RightUpLeg", "RightLeg", "right_knee"],
  ["right_knee", "RightLeg", "RightFoot", "right_ankle"],
  ["right_ankle", "RightFoot", "RightToeBase"],
  ["middle", "Spine1"],
  ["left_shoulder", "LeftArm", "LeftForeArm", "left_elbow"],
  ["left_elbow", "LeftForeArm", "LeftHand"],
  ["right_shoulder", "RightArm", "RightForeArm", "right_elbow"],
  ["right_elbow", "RightForeArm", "RightHand"],
  ["neck", "Head"]
];

const forward = vector(0, 0, 1);
const frontOfBoot = vector(0, -.04, .16);

function frame(direction) {
  const y = direction.clone().normalize();
  const reference = Math.abs(y.dot(forward)) > .85 ? vector(0, 1, 0) : forward;
  const x = y.clone().cross(reference).normalize();
  const z = x.clone().cross(y).normalize();
  return new THREE.Quaternion().setFromRotationMatrix(new THREE.Matrix4().makeBasis(x, y, z));
}

export function retargetKick(capture, nodes, spec) {
  const {id, side, impact, swingFrame} = spec;
  const first = impact - 48;
  const last = impact + 36;
  if (first < 0 || last >= capture.count) throw new Error("CMU kick window outside capture");
  const map = bindings.map(([name, source, child, targetChild]) => {
    const node = nodes.get(name);
    const parent = node.parent;
    const absolute = node.getWorldQuaternion(new THREE.Quaternion());
    let alignment = absolute.clone();
    if (child) {
      const sourceDirection = capture.joints.get(child).offset;
      let targetDirection;
      if (targetChild) {
        targetDirection = nodes.get(targetChild).getWorldPosition(vector()).sub(node.getWorldPosition(vector()));
      } else if (name.endsWith("_ankle")) {
        targetDirection = frontOfBoot;
      } else {
        targetDirection = node.getWorldPosition(vector()).sub(parent.getWorldPosition(vector()));
      }
      alignment = frame(sourceDirection).multiply(frame(targetDirection).invert()).multiply(absolute);
    }
    return {node, parent, source, alignment, values:[], previous:null,
      parentRest:parent.getWorldQuaternion(new THREE.Quaternion())};
  });
  const foot = side.toLowerCase() + "_ankle";
  const localToe = frontOfBoot.clone().applyQuaternion(nodes.get(foot).getWorldQuaternion(new THREE.Quaternion()).invert());
  const unit = .84 / (capture.joints.get(side + "Leg").offset.length() +
    capture.joints.get(side + "Foot").offset.length());
  const getPose = capture.pose;
  const start = getPose(swingFrame - 3);
  const end = getPose(swingFrame + 3);
  const travel = toeTip(capture, end, side).sub(toeTip(capture, start, side));
  const orient = new THREE.Quaternion().setFromAxisAngle(vector(0, 1, 0), -Math.atan2(travel.x, travel.z));
  const times = [], height = [];
  const ground = Math.min(...[first, impact, last].flatMap(i => {
    const pose = getPose(i);
    return ["Left", "Right"].map(leg => toeTip(capture, pose, leg).y);
  }));
  const hipsAtImpact = getPose(impact).get("Hips").position.y;
  const stand = (hipsAtImpact - ground) * unit;
  for (let i = first; i <= last; i++) {
    const sample = getPose(i);
    const worlds = new Map();
    times.push((i - first) * capture.step);
    // FM owns horizontal travel. Source hips only contribute vertical movement.
    height.push(stand + (sample.get("Hips").position.y - hipsAtImpact) * unit);
    for (const entry of map) {
      const world = orient.clone().multiply(sample.get(entry.source).rotation).multiply(entry.alignment);
      const parent = worlds.get(entry.parent) ?? entry.parentRest;
      const local = parent.clone().invert().multiply(world).normalize();
      if (entry.previous && local.dot(entry.previous) < 0) local.set(-local.x, -local.y, -local.z, -local.w);
      entry.values.push(...local.toArray());
      entry.previous = local;
      worlds.set(entry.node, world);
    }
  }
  const tracks = map.map(({node, values}) => new THREE.QuaternionKeyframeTrack(node.name + ".quaternion", times, values));
  // A calibrated shoe marker gives a measurable registration against the recorded ball.
  return {
    clip: new THREE.AnimationClip("CMU " + id, times.at(-1), tracks),
    seconds: 48 * capture.step,
    impact, foot, localToe,
    height: new THREE.NumberKeyframeTrack(".position[y]", times, height).createInterpolant()
  };
}

// Keep the support leg and both segment lengths. The replay shot supplies the contact target.
export function registerBoot(boot, shift) {
  const shin = boot.parent;
  const thigh = shin.parent;
  const a = thigh.getWorldPosition(vector());
  const b = shin.getWorldPosition(vector());
  const c = boot.getWorldPosition(vector());
  const upper = a.distanceTo(b);
  const lower = b.distanceTo(c);
  const direction = c.clone().add(shift).sub(a);
  const distance = THREE.MathUtils.clamp(direction.length(), Math.abs(upper - lower) + .001, upper + lower - .001);
  direction.normalize();
  const along = (upper * upper + distance * distance - lower * lower) / (2 * distance);
  const bend = b.clone().sub(a);
  bend.addScaledVector(direction, -bend.dot(direction));
  if (bend.lengthSq() < 1e-10) bend.crossVectors(direction, Math.abs(direction.y) > .8 ? forward : vector(0, 1, 0));
  bend.normalize();
  const knee = a.clone().addScaledVector(direction, along)
    .addScaledVector(bend, Math.sqrt(Math.max(0, upper * upper - along * along)));
  const ankle = a.clone().addScaledVector(direction, distance);
  const rotation = boot.getWorldQuaternion(new THREE.Quaternion());
  function orient(node, from, to) {
    const swing = new THREE.Quaternion().setFromUnitVectors(from.normalize(), to.normalize());
    const world = node.getWorldQuaternion(new THREE.Quaternion()).premultiply(swing);
    const parent = node.parent.getWorldQuaternion(new THREE.Quaternion()).invert();
    node.quaternion.copy(parent.multiply(world));
  }
  orient(thigh, b.clone().sub(a), knee.clone().sub(a));
  const movedKnee = shin.getWorldPosition(vector());
  orient(shin, boot.getWorldPosition(vector()).sub(movedKnee), ankle.sub(movedKnee));
  boot.quaternion.copy(shin.getWorldQuaternion(new THREE.Quaternion()).invert().multiply(rotation));
}
