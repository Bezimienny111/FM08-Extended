import * as THREE from "three";
import {GLTFLoader} from "three/addons/loaders/GLTFLoader.js";
import {parseBvh, retargetKick, registerBoot} from "./skeletal-contact-preview/cmu-kicks.js";

const resources = "./skeletal-contact-preview/";
const v3 = () => new THREE.Vector3();

function makeGaitCycle(source) {
  // These assets contain one alternating step. Mirror the second step to avoid a pose snap on every loop.
  const steps=Math.max(16,Math.ceil(source.duration*120)), count=steps*2;
  const times=Float32Array.from({length:count+1},(_,i)=>source.duration*i/steps);
  const tracks=source.tracks.filter(t=>!t.name.startsWith("player.")).map(track=>{
    const swapped=track.name.replace(/left_|right_/,side=>side==="left_"?"right_":"left_");
    const opposite=source.tracks.find(t=>t.name===swapped)??track;
    const original=track.createInterpolant(), mirror=opposite.createInterpolant();
    const size=track.getValueSize(), values=new Float32Array((count+1)*size);
    for(let i=0;i<=count;i++) {
      const reflected=i>=steps, local=(reflected?i-steps:i)*source.duration/steps;
      const value=Array.from((reflected?mirror:original).evaluate(local));
      if(reflected) {
        if(track.name.endsWith(".quaternion")){value[1]*=-1;value[2]*=-1;}
        if(track.name.endsWith(".position"))value[0]*=-1;
      }
      values.set(value,i*size);
    }
    if(track.name.endsWith(".quaternion")) {
      const read=i=>new THREE.Quaternion().fromArray(values,i*size).normalize();
      const start=read(0).slerp(read(count),.5), middle=read(steps-1).slerp(read(steps),.5);
      for(let i=0;i<=count;i++) {
        const distance=Math.min(i,count-i,Math.abs(i-steps));
        if(distance>3)continue;
        const target=Math.abs(i-steps)<=3?middle:start;
        read(i).slerp(target,Math.pow(1-distance/3,2)).toArray(values,i*size);
      }
    }else{
      for(let k=0;k<size;k++){const seam=(values[k]+values[count*size+k])*.5;values[k]=values[count*size+k]=seam;}
    }
    const result=track.clone();result.times=times;result.values=values;return result;
  });
  return new THREE.AnimationClip(source.name,source.duration*2,tracks);
}

function clonePlayer(source, color, neutralShorts) {
  const copy = source.clone(true);
  const originals = [], clones = [];
  source.traverse(node => originals.push(node));
  copy.traverse(node => clones.push(node));
  const remap = new Map(originals.map((node, i) => [node, clones[i]]));
  const skeletons = new Map();
  for (const [i, node] of originals.entries()) {
    const target = clones[i];
    if (node.isSkinnedMesh) {
      let skeleton = skeletons.get(node.skeleton);
      if (!skeleton) {
        skeleton = node.skeleton.clone();
        skeleton.bones = node.skeleton.bones.map(bone => remap.get(bone));
        skeletons.set(node.skeleton, skeleton);
      }
      target.bind(skeleton, node.bindMatrix);
    }
    if (target.isMesh) {
      target.frustumCulled = false;
      const material = original => {
        const instance = original.clone();
        if (original.name === "kit") instance.color.setRGB(...color);
        if (original.name === "kit" && neutralShorts) {
          instance.onBeforeCompile = shader => {
            shader.vertexShader = "varying float kitHeight;\n" + shader.vertexShader;
            shader.vertexShader = shader.vertexShader.replace("#include <begin_vertex>", "#include <begin_vertex>\nkitHeight = position.y;");
            shader.fragmentShader = "varying float kitHeight;\n" + shader.fragmentShader;
            shader.fragmentShader = shader.fragmentShader.replace("#include <color_fragment>", "#include <color_fragment>\nif (kitHeight < 0.98) diffuseColor.rgb = vec3(0.10, 0.13, 0.17);");
          };
          instance.customProgramCacheKey = () => "native-shirt-neutral-shorts-v1";
        }
        return instance;
      };
      target.material = Array.isArray(node.material) ? node.material.map(material) : material(node.material);
    }
  }
  return copy;
}

export async function createSkeletalMatchWebGL(canvas) {
  const context = canvas.getContext("webgl2", {alpha:false, antialias:true, preserveDrawingBuffer:false});
  if (!context) throw Error("WebGL 2 unavailable");
  const loader = new GLTFLoader();
  const [model, library, shot] = await Promise.all([
    loader.loadAsync(resources + "assets/tpose_sculpted.glb"),
    loader.loadAsync(resources + "assets/clips.glb"),
    fetch(resources + "cmu-shot.json").then(r => {if (!r.ok) throw Error("CMU manifest unavailable"); return r.json();})
  ]);
  model.scene.updateMatrixWorld(true);
  const reference = new Map();
  model.scene.traverse(node => reference.set(node.name, node));
  const hands = new Map();
  model.scene.traverse(node => {
    if (!node.isSkinnedMesh || node.material.name !== "hands") return;
    const {position,skinIndex,skinWeight} = node.geometry.attributes;
    for (const name of ["left_elbow", "right_elbow"]) {
      const bone = node.skeleton.bones.find(b => b.name === name);
      const joint = node.skeleton.bones.indexOf(bone);
      const center = v3(); let count = 0;
      for (let i=0; i<position.count; i++) {
        let weight=0;
        for(let k=0;k<4;k++) if(skinIndex.getComponent(i,k)===joint) weight+=skinWeight.getComponent(i,k);
        if(weight>.5){center.add(node.getVertexPosition(i,v3()));count++;}
      }
      if(count) hands.set(name,bone.worldToLocal(node.localToWorld(center.divideScalar(count))));
    }
  });
  const kicks = await Promise.all(shot.kicks.map(async spec => {
    const response = await fetch(resources + "assets/alternatives/cmu-soccer-kicks/" + spec.id + ".bvh");
    if (!response.ok) throw Error("CMU clip unavailable");
    return retargetKick(parseBvh(await response.text()), reference, spec);
  }));
  const animations = new Map(library.animations.map(source => {
    const root = source.tracks.find(track => track.name === "player.position");
    const cyclic=["movement/walk/000_accel","movement/sprint/000_idlelevel1"].includes(source.name);
    const clip = cyclic ? makeGaitCycle(source) : new THREE.AnimationClip(source.name, source.duration,
      source.tracks.filter(track => !track.name.startsWith("player.")));
    let stride=0;
    if(root) for(let i=3;i<root.values.length;i+=3)
      stride+=Math.hypot(root.values[i]-root.values[i-3],root.values[i+1]-root.values[i-2]);
    const height=root?.createInterpolant();
    return [source.name, {clip, stride:cyclic?stride*2:stride,
      height:cyclic && height ? {evaluate:time=>height.evaluate(time%source.duration)} : height}];
  }));
  const renderer = new THREE.WebGLRenderer({canvas, context, antialias:true, preserveDrawingBuffer:false});
  renderer.setClearColor(0x111c24);
  renderer.outputColorSpace = THREE.LinearSRGBColorSpace;
  const scene = new THREE.Scene();
  const camera = new THREE.Camera();
  camera.matrixAutoUpdate = false;
  scene.add(new THREE.HemisphereLight(0xfff5e5, 0x476b52, 2));
  const sun = new THREE.DirectionalLight(0xffffff, 2.4);
  sun.position.set(-1, -2, 4);
  scene.add(sun);
  const ball = new THREE.Mesh(new THREE.SphereGeometry(.11, 16, 12),
    new THREE.MeshStandardMaterial({color:0xfff6db, roughness:.9}));
  ball.frustumCulled = false;
  scene.add(ball);
  const ballShadow = new THREE.Mesh(new THREE.CircleGeometry(.11,12),
    new THREE.MeshBasicMaterial({color:0x08120c,transparent:true,opacity:.38,depthWrite:false}));
  scene.add(ballShadow);
  const actors = new Map();
  let pitch, pitchSize = "";
  let bench, benchSignature="", benchBuilds=0;
  let warmups;
  const restHeight = reference.get("body").getWorldPosition(v3()).y;
  const goalBallState = {};
  let previousTick = null;
  let renderedFrame = null, renderedTime = null, renderedContacts = "";
  let poseUpdates = 0;

  function actorState(actor, referee, frame) {
    const color = referee ? webglRefereeKit : actor.goalkeeper ? webglKeeperKits[actor.side] : frame.team_colours?.[actor.side] ?? webglKits[actor.side];
    const key = actor.actor;
    const signature = color.join(",")+(actor.assistant ? "/"+frame.pitch_length : "");
    let state = actors.get(key);
    if (state && state.signature !== signature) {
      release(state);
      actors.delete(key);
      state = null;
    }
    if (!state) {
      const body = new THREE.Group();
      const mesh = clonePlayer(model.scene, color, !referee && !actor.goalkeeper);
      const nodes = new Map();
      mesh.traverse(node => nodes.set(node.name, node));
      body.rotation.order = "ZYX";
      body.rotation.x = Math.PI / 2;
      body.add(mesh);
      scene.add(body);
      state = {body, mesh, nodes, signature, mixer:new THREE.AnimationMixer(mesh),
        actions:new Map(), name:null, legPose:[], lastTick:null, moving:false};
      if (actor.assistant) {
        const out=[]; webglAssistantFlag(out,0,0,frame.pitch_length);
        const buffer=new THREE.InterleavedBuffer(new Float32Array(out),6);
        const geometry=new THREE.BufferGeometry();
        geometry.setAttribute("position",new THREE.InterleavedBufferAttribute(buffer,3,0));
        geometry.setAttribute("color",new THREE.InterleavedBufferAttribute(buffer,3,3));
        state.flag=new THREE.Mesh(geometry,new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.DoubleSide}));
        state.flag.frustumCulled=false; scene.add(state.flag);
      }
      actors.set(key, state);
    }
    return state;
  }

  function release(state) {
    state.mixer.stopAllAction();
    state.mixer.uncacheRoot(state.mesh);
    scene.remove(state.body);
    if(state.flag){scene.remove(state.flag);state.flag.geometry.dispose();state.flag.material.dispose();}
    const skeletons = new Set();
    state.mesh.traverse(node => {
      if (node.isSkinnedMesh) skeletons.add(node.skeleton);
      if (node.isMesh) for (const material of [node.material].flat()) material.dispose();
    });
    for (const skeleton of skeletons) skeleton.dispose();
  }

  function drawActor(actor, frame, contact, time, referee = false) {
    const state = actorState(actor, referee, frame);
    const {body, mesh, nodes, mixer} = state;
    for (const [bone, rotation] of state.legPose) bone.quaternion.copy(rotation);
    state.legPose = [];
    if(state.lookPose){state.lookPose[0].quaternion.copy(state.lookPose[1]);state.lookPose=null;}
    const scale = 10 / frame.pitch_length;
    const [x,y] = webglFieldPoint(actor.xyz, frame);
    body.position.set(x, y, 0);
    body.scale.setScalar(scale);
    const tick=frame.animation_tick??frame.requested_display_tick;
    const gait=webglGaitStep(state,actor,tick);
    const speed=gait.speed, moving=speed>.12;
    const nativeFacing=actor.direction??(actor.facing_raw??0)*Math.PI/180;
    const toBall=[frame.ball_xyz[0]-actor.xyz[0],frame.ball_xyz[1]-actor.xyz[1]];
    const ballFacing=Math.hypot(...toBall)>1?Math.atan2(...toBall):nativeFacing;
    const offBall=!referee && !actor.goalkeeper && actor.actor!==frame.ball_holder && actor.actor!==frame.ball_owner_actor;
    const facing=contact?.direction ?? (offBall ? speed>.7?(gait.heading??nativeFacing):ballFacing :
      actor.assistant && speed>.7 ? gait.heading??nativeFacing : nativeFacing);
    const targetFacing=Math.PI-facing;
    if(state.facing===undefined || !gait.continuous || contact)state.facing=targetFacing;
    else if(gait.dt>0)state.facing+=Math.atan2(Math.sin(targetFacing-state.facing),Math.cos(targetFacing-state.facing))*(1-Math.exp(-gait.dt*6));
    body.rotation.z=state.facing;
    const walking=animations.get("movement/walk/000_accel");
    const running=animations.get("movement/sprint/000_idlelevel1");
    const idle=animations.get("movement/idle/000_idlelevel1");
    const runBlend=THREE.MathUtils.smoothstep(speed,4,10);
    const moveBlend=THREE.MathUtils.smoothstep(speed,.1,1);
    const stride=walking.stride*(1-runBlend)+running.stride*runBlend;
    state.gaitPhase=((state.gaitPhase??0)+gait.distance/(10*Math.max(.1,stride)))%1;
    const gaitPoses=[{selected:idle,seconds:(tick*60/320)%idle.clip.duration,weight:1-moveBlend},
      {selected:walking,seconds:state.gaitPhase*walking.clip.duration,weight:moveBlend*(1-runBlend)},
      {selected:running,seconds:state.gaitPhase*running.clip.duration,weight:moveBlend*runBlend}];
    let selected=speed<7?walking:running;
    if(!moving)selected=idle;
    let seconds=selected===idle?gaitPoses[0].seconds:state.gaitPhase*selected.clip.duration;
    // The native action signal chooses the visual slide; it does not prove a successful tackle.
    const nativeAction=actor.action_raw===900 ? "sliding/"+(speed<.5?"idle":speed<7?"walk":"sprint")+"/000" :
      actor.action_raw===0x1db ? "celebration/happy_normal/000" : null;
    if(state.nativeAction!==actor.action_raw){state.nativeAction=actor.action_raw;state.actionStarted=tick;}
    if(nativeAction && animations.has(nativeAction)) {
      selected=animations.get(nativeAction);
      seconds=Math.max(0,(tick-state.actionStarted)*60/320);
    }
    const held = heldBallPresentation(frame);
    if (held?.actor === actor.actor) {
      selected = animations.get(held.mode === "throwHold" ? "highpass/idle/special/000_throw" :
        moving ? "movement_special/dribble/special/000_holdball" : "movement_special/idle/special/000_holdball");
      seconds = held.mode === "throwHold" ? Math.min(.15,selected.clip.duration) : seconds % selected.clip.duration;
    }
    let kick;
    if (contact) {
      const elapsed = contact.offset * .150;
      if (contact.kind === "shot") {
        kick = kicks[actor.actor % kicks.length];
        selected = kick;
        seconds = kick.seconds + elapsed;
      } else {
        const choice = {pass:[speed > 8 ? "pass/sprint/000" : "pass/walk/000_short",.10], header:[(contact.ball?.[2] ?? .44) < .36 ? "pass/idle/nonbase/000_header" : "pass/idle/nonbase/000_header_jump_forwards",.43],
          catch:["deflect/idle/000_" + ((contact.ball?.[2] ?? .25) < .12 ? "ground" : (contact.ball?.[2] ?? .25) < .20 ? "kneeheight" : (contact.ball?.[2] ?? .25) < .34 ? "trunk" : "high") + "_holdball",.10], parry:["deflect/idle/090_high_deflect_far",.10],
          punch:["deflect/idle/090_high_deflect_far",.10], cross:[moving ? "highpass/walk/000_long" : "highpass/idle/000_long",.10], throwIn:["highpass/idle/special/000_throw",.22],
          keeperThrow:["pass/idle/special/000_throw",.15], keeperKick:["highpass/idle/000_long",.15]};
        const mapping = choice[contact.kind];
        if (mapping && animations.has(mapping[0])) {
          selected = animations.get(mapping[0]);
          seconds = mapping[1] + elapsed;
        }
      }
    }
    const special=!!(contact || held?.actor===actor.actor || nativeAction);
    let poses=special?[{selected,seconds,weight:1}]:gaitPoses;
    if(special) state.lastSpecial={selected,seconds,tick};
    else if(state.lastSpecial) {
      const weight=1-THREE.MathUtils.smoothstep((tick-state.lastSpecial.tick)*60/320,0,.14);
      if(weight>0)poses=[...gaitPoses.map(p=>({...p,weight:p.weight*(1-weight)})),{...state.lastSpecial,weight}];
      else state.lastSpecial=null;
    }
    for(const action of state.actions.values())action.enabled=false;
    let height=0;
    for(const pose of poses) {
      if(pose.weight<=0)continue;
      let action=state.actions.get(pose.selected.clip.name);
      if(!action){action=mixer.clipAction(pose.selected.clip);state.actions.set(pose.selected.clip.name,action);}
      action.enabled=true;action.paused=true;action.setEffectiveWeight(pose.weight);action.play();
      action.time=THREE.MathUtils.clamp(pose.seconds,0,pose.selected.clip.duration);
      height+=(pose.selected.height?.evaluate(action.time)[2]??0)*pose.weight;
    }
    mixer.update(0);
    const name=selected.clip.name;
    const action=state.actions.get(name);
    mesh.position.y=kick ? kick.height.evaluate(action.time)[0]-restHeight : height;
    if((offBall || actor.assistant) && !contact && !nativeAction && nodes.has("neck")) {
      const neck=nodes.get("neck");state.lookPose=[neck,neck.quaternion.clone()];
      const delta=Math.atan2(Math.sin(ballFacing-facing),Math.cos(ballFacing-facing));
      neck.quaternion.multiply(new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0,0,1),-THREE.MathUtils.clamp(delta,-.65,.65)));
    }
    body.updateMatrixWorld(true);
    if(state.flag) {
      const hand=nodes.get("right_elbow");
      const anchor=hands.get("right_elbow");
      state.flag.visible=!!(hand && anchor);
      if(hand && anchor) {
        const grip=hand.localToWorld(anchor.clone());
        state.flag.position.copy(grip);
        const tilt=-Math.acos(THREE.MathUtils.clamp((grip.z-1/frame.pitch_length)/(7/frame.pitch_length),.25,1));
        state.flag.rotation.set(0,tilt,-facing);
        state.flagGrip=grip.toArray();
        state.flagTip=new THREE.Vector3(0,0,-7/frame.pitch_length).applyEuler(state.flag.rotation).add(grip).toArray();
      }
    }
    if (kick && contact.ball) {
      const boot = nodes.get(kick.foot);
      const [bx,by] = webglFieldPoint(contact.ball,frame);
      const target = new THREE.Vector3(bx,by,Math.max(0,contact.ball[2])/(.02*frame.pitch_length)+.11*scale);
      const raw = boot.localToWorld(kick.localToe.clone());
      const approach = new THREE.Vector3(Math.sin(facing),Math.cos(facing),0);
      target.addScaledVector(approach,-.11*scale);
      const envelope = 1-THREE.MathUtils.smoothstep(Math.abs(contact.offset)*.15,0,.16);
      const shift = target.sub(raw).clampLength(0,.60*scale).multiplyScalar(envelope);
      state.legPose = [boot,boot.parent,boot.parent.parent].map(node=>[node,node.quaternion.clone()]);
      registerBoot(boot,shift);
    }
    const forward=nodes.get("player").matrixWorld.elements;
    state.animation = {actor:actor.actor, modelForward:[-forward[4],-forward[5]], kind:contact?.kind ?? (nativeAction?.startsWith("sliding/")?"slide":"movement"),
      clip:name, time:action?.time??seconds, speed, gaitPhase:state.gaitPhase, runBlend, facing, travelHeading:gait.heading, ballFacing};
    if (contact || nativeAction) state.animation.pose = ["right_ankle","left_ankle","neck"].map(name => nodes.get(name).getWorldPosition(v3()).toArray());
    canvas.dataset.lastAnimation = name;
  }

  function render(frame,yaw,angle,time,contacts,zoom=1,center=[0,0]) {
    const pixelRatio = Math.min(1.25,window.devicePixelRatio||1);
    const width = Math.max(1,Math.round(canvas.clientWidth*pixelRatio));
    const height = Math.max(1,Math.round(canvas.clientHeight*pixelRatio));
    if (canvas.width !== width || canvas.height !== height) renderer.setSize(width,height,false);
    if (!frame) {
      renderedFrame = null; goalBallState.key=null;
      for (const state of actors.values()) {state.body.visible=false;if(state.flag)state.flag.visible=false;}
      if (pitch) pitch.visible=false;
      if(bench)bench.visible=false;
      if(warmups)warmups.visible=false;
      ball.visible=false; ballShadow.visible=false;
      renderer.render(scene,camera);
      return;
    }
    if (previousTick!==null && frame.requested_display_tick<previousTick) {
      for (const state of actors.values()) release(state);
      actors.clear();
    }
    previousTick=frame.requested_display_tick;
    const cy=Math.cos(yaw),sy=Math.sin(yaw),ct=Math.cos(angle),st=Math.sin(angle);
    const halfWidth=frame.pitch_width/frame.pitch_length/2;
    let maxX=0,maxY=0;
    for(const x of [-halfWidth,halfWidth]) for(const y of [-.5,.5]){
      const across=-x*cy-y*sy,down=-x*sy+y*cy;
      const perspective=1/(1-down*ct/2.8);
      maxX=Math.max(maxX,Math.abs(across*perspective));
      maxY=Math.max(maxY,Math.abs(down*st*perspective));
    }
    const fieldScale=Math.min(width*.9/maxX,height*.8/maxY)*zoom;
    const sx=fieldScale/width,sv=fieldScale/height;
    const dc=sy*center[0]-cy*center[1];
    camera.projectionMatrix.set(
      -cy*sx,-sy*sx,0,(cy*center[0]+sy*center[1])*sx,
      sy*st*sv,-cy*st*sv,ct*sv,-dc*st*sv,
      sy*ct*.5,-cy*ct*.5,-st*.5,-dc*ct*.5,
      sy*ct/2.8,-cy*ct/2.8,-st/2.8,1-dc*ct/2.8);
    camera.projectionMatrixInverse.copy(camera.projectionMatrix).invert();
    const dimensions=frame.pitch_width+"/"+frame.pitch_length;
    if(pitchSize!==dimensions){
      if(pitch){scene.remove(pitch);pitch.geometry.dispose();pitch.material.dispose();}
      const vertices=new THREE.InterleavedBuffer(new Float32Array(makeWebGLPitch(frame.pitch_width,frame.pitch_length)),6);
      const geometry=new THREE.BufferGeometry();
      geometry.setAttribute("position",new THREE.InterleavedBufferAttribute(vertices,3,0));
      geometry.setAttribute("color",new THREE.InterleavedBufferAttribute(vertices,3,3));
      pitch=new THREE.Mesh(geometry,new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.DoubleSide}));
      pitch.frustumCulled=false;
      scene.add(pitch);
      pitchSize=dimensions;
    }
    pitch.visible=true;
    const benchPlayers=webglBenchPlayers(frame);
    const benchCounts=[0,1].map(side=>benchPlayers.filter(p=>p.side===side).length);
    const signature=JSON.stringify([dimensions,benchCounts,frame.team_colours??webglKits]);
    if(signature!==benchSignature) {
      if(bench){scene.remove(bench);bench.geometry.dispose();bench.material.dispose();}
      const vertices=new THREE.InterleavedBuffer(new Float32Array(makeWebGLBenchPlayers(frame)),6);
      const geometry=new THREE.BufferGeometry();
      geometry.setAttribute("position",new THREE.InterleavedBufferAttribute(vertices,3,0));
      geometry.setAttribute("color",new THREE.InterleavedBufferAttribute(vertices,3,3));
      bench=new THREE.Mesh(geometry,new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.DoubleSide}));
      bench.frustumCulled=false;scene.add(bench);benchSignature=signature;benchBuilds++;
    }
    bench.visible=benchPlayers.length>0;
    canvas.dataset.benchPlayers=JSON.stringify(benchCounts);
    canvas.dataset.benchBuilds=String(benchBuilds);
    canvas.dataset.benchLabels="none";
    canvas.dataset.benchFacing="pitch:+X";
    canvas.dataset.medicalStaff="2";
    canvas.dataset.sidelineSource="presentation";
    const contactSignature = JSON.stringify([...contacts.values()]);
    const posesChanged = frame !== renderedFrame || time !== renderedTime || contactSignature !== renderedContacts;
    if (posesChanged) {
      const activeWarmups=webglWarmupActors(frame);
      const values=new Float32Array(makeWebGLWarmups(frame));
      if(!warmups){
        warmups=new THREE.Mesh(new THREE.BufferGeometry(),new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.DoubleSide}));
        warmups.frustumCulled=false;scene.add(warmups);
      }
      let buffer=warmups.geometry.getAttribute("position")?.data;
      if(!buffer || buffer.array.length!==values.length) {
        warmups.geometry.dispose();warmups.geometry=new THREE.BufferGeometry();
        buffer=new THREE.InterleavedBuffer(values,6);buffer.setUsage(THREE.DynamicDrawUsage);
        warmups.geometry.setAttribute("position",new THREE.InterleavedBufferAttribute(buffer,3,0));
        warmups.geometry.setAttribute("color",new THREE.InterleavedBufferAttribute(buffer,3,3));
      }else{buffer.array.set(values);buffer.needsUpdate=true;}
      warmups.visible=activeWarmups.length>0;
      canvas.dataset.warmingPlayers=JSON.stringify([0,1].map(side=>activeWarmups.filter(p=>p.side===side).length));
      canvas.dataset.unusedReserves=JSON.stringify([0,1].map(side=>webglUnusedReserves(frame).filter(p=>p.side===side).length));
      const present = new Set();
      for (const actor of frame.players) if (actor.on_pitch) {
        present.add(actor.actor);
        drawActor(actor, frame, contacts.get(actor.actor), time);
      }
      if (frame.referee) {
        present.add(0);
        drawActor({...frame.referee, actor:0}, frame, null, time, true);
      }
      for(const assistant of webglAssistantActors(frame)) {
        present.add(assistant.actor);
        drawActor(assistant,frame,null,time,true);
      }
      for (const [id, state] of actors) {
        state.body.visible = present.has(id);
        if(state.flag && !state.body.visible)state.flag.visible=false;
        if (!present.has(id)) {release(state); actors.delete(id);}
      }
      renderedFrame = frame;
      renderedTime = time;
      renderedContacts = contactSignature;
      poseUpdates++;
    }
    const displayedBall=webglGoalBall(frame,goalBallState);
    const [bx,by]=webglFieldPoint(displayedBall,frame);
    ball.visible=true;
    const ballScale=10/frame.pitch_length;
    ball.scale.setScalar(ballScale);
    ball.position.set(bx,by,Math.max(0,displayedBall[2])/(.02*frame.pitch_length)+.11*ballScale);
    const held = heldBallPresentation(frame);
    const holder = held && actors.get(held.actor);
    if (holder && hands.size === 2) {
      const left = holder.nodes.get("left_elbow").localToWorld(hands.get("left_elbow").clone());
      const right = holder.nodes.get("right_elbow").localToWorld(hands.get("right_elbow").clone());
      ball.position.copy(left.add(right).multiplyScalar(.5));
      const facing = frame.players.find(p=>p.actor===held.actor)?.direction ??
        (frame.players.find(p=>p.actor===held.actor)?.facing_raw ?? 0)*Math.PI/180;
      ball.position.addScaledVector(new THREE.Vector3(Math.sin(facing),Math.cos(facing),0),.10*ballScale);
    }
    canvas.dataset.ballMode = holder ? held.mode : goalBallState.trap ? "goal-net" : "native";
    canvas.dataset.ballWorld = JSON.stringify(ball.position.toArray());
    canvas.dataset.teamColours = JSON.stringify(frame.team_colours ?? null);
    ballShadow.visible=true;
    ballShadow.position.set(bx,by,.00002);
    ballShadow.scale.setScalar(ballScale*(1+Math.min(1,ball.position.z*15)));
    ballShadow.material.opacity=.38/(1+ball.position.z*20);
    renderer.render(scene,camera);
    canvas.dataset.renderCalls=String(renderer.info.render.calls);
    canvas.dataset.triangles=String(renderer.info.render.triangles);
    canvas.dataset.renderer="three-skeletal";
    canvas.dataset.skeletalPlayers=String(frame.players.filter(p=>p.on_pitch).length);
    canvas.dataset.assistants="2";
    canvas.dataset.assistantSource="presentation";
    canvas.dataset.assistantFlags=JSON.stringify([...actors.values()].filter(s=>s.flag && s.flagGrip).map(s=>({
      grip:s.flagGrip,flag:s.flag.position.toArray(),tip:s.flagTip,anchor:"right-hand"})));
    canvas.dataset.surroundings="runoff-walkway-benches";
    canvas.dataset.goalDepth=String(webglGoal.depth);
    canvas.dataset.poseUpdates = String(poseUpdates);
    canvas.dataset.referee=String(!!frame.referee);
    canvas.dataset.tick=String(frame.requested_display_tick);
    canvas.dataset.animations=JSON.stringify([...actors.values()].map(state=>state.animation));
    canvas.dataset.ball=JSON.stringify(frame.ball_xyz);
    canvas.dataset.skinnedMeshes=String([...actors.values()].reduce((n,state)=>{
      let meshes=0;state.mesh.traverse(node=>{if(node.isSkinnedMesh)meshes++;});return n+meshes;
    },0));
    return {
      project(x,y,z){
        const point=new THREE.Vector3(x,y,z).applyMatrix4(camera.projectionMatrix);
        return [(point.x+1)*canvas.clientWidth/2,(1-point.y)*canvas.clientHeight/2];
      },
      drag(dx,dy){
        const horizontal=2*dx*width/(canvas.clientWidth*fieldScale);
        const down=2*dy*height/(canvas.clientHeight*fieldScale*st);
        return [horizontal*cy+down*sy,horizontal*sy-down*cy];
      }
    };
  }
  return render;
}
