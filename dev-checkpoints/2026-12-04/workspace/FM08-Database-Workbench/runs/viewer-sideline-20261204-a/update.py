from pathlib import Path
import json,shutil,hashlib
ROOT=Path('J:/FM08dev');RUN=Path(__file__).resolve().parent
SOURCE=ROOT/'FmLauncher/data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29'
BASE=ROOT/'FM08-Database-Workbench/runs/viewer-bench-gait-20261204-a/MatchViewer'
STAGE=RUN/'MatchViewer'
if STAGE.exists():raise SystemExit('Refusing to overwrite staged viewer')
shutil.copytree(BASE,STAGE,ignore=shutil.ignore_patterns('__pycache__'))
changes=[]
def swap(s,old,new):
 if s.count(old)!=1:raise ValueError(f'Expected unique replacement: {old[:80]}')
 return s.replace(old,new)
def edit(folder,name,fn):
 p=folder/name;raw=p.read_bytes();s=raw.decode('utf-8-sig').replace('\r\n','\n');text=fn(s)
 b=RUN/'before'/('source' if folder==SOURCE else 'staged')/name;b.parent.mkdir(parents=True,exist_ok=True);b.write_bytes(raw)
 p.write_text(text,encoding='utf-8',newline='')
 changes.append({'path':str(p),'before':hashlib.sha256(raw).hexdigest(),'after':hashlib.sha256(p.read_bytes()).hexdigest()})

helpers=r'''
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
  for(const actor of webglWarmupActors(frame))addWebGLPlayer(out,frame,actor,tick*60/320*1000,null);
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
'''

def webgl(s):
 start=s.index('function webglBenchPlayers(frame) {');end=s.index('function webglBenchStructure',start)
 s=s[:start]+helpers+'\n'+s[end:]
 s=swap(s,'    addWebGLOctahedron(out,x-.3/length,y,19.1/length,2/length,skin);', '''    // Bench backs are on -X; faces, knees and feet point +X toward the pitch.
    box(-.3,0,17.2,3.4,3.6,3.8,skin);
    box(1.8,0,18.4,1.1,.8,1.2,skin);
    for(const eye of [-1,1])box(1.51,eye*.75,19.7,.18,.38,.38,[.07,.06,.05]);''')
 s=swap(s,'    for(let i=0;i<12;i++) webglBox', '    for(let i=0;i<12;i++) webglBox') if False else s
 s=swap(s,'  for(let i=0;i<12;i++) webglBox(out,x,y+(i-5.5)*12/length,7/length,\n    13/length,9/length,2/length,0,[.28,.43,.58]);', '''  for(let i=0;i<12;i++) {
    const seatY=y+(i-5.5)*12/length;
    webglBox(out,x,seatY,7/length,13/length,9/length,2/length,0,[.28,.43,.58]);
    webglBox(out,x-5.5/length,seatY,9/length,1.2/length,8/length,6/length,0,[.25,.39,.53]);
  }''')
 s=swap(s,'    const vertices = pitchVertices.concat(makeWebGLBenchPlayers(frame));',
   '    const vertices = pitchVertices.concat(makeWebGLBenchPlayers(frame),makeWebGLWarmups(frame));')
 s=swap(s,'  const outfit = referee ? webglRefereeKit : (actor.goalkeeper ? webglKeeperKits : webglKits)[actor.side];',
   '  const outfit = actor.visualKit ?? (referee ? webglRefereeKit : (actor.goalkeeper ? webglKeeperKits : webglKits)[actor.side]);')
 s=swap(s,'  const mouth = webglGoal.halfMouth / length;', '  webglMedicalTeam(out,width,length);\n  const mouth = webglGoal.halfMouth / length;')
 s=swap(s,'  state.gaitSample={tick,xyz:[...actor.xyz]};\n  return {distance:continuous?distance:0, speed:state.gaitSpeed??0, dt:continuous?dt:0};', '''  if(continuous && dt>0 && distance>.15)state.gaitHeading=Math.atan2(actor.xyz[0]-previous.xyz[0],actor.xyz[1]-previous.xyz[1]);
  if(!continuous)state.gaitHeading=undefined;
  state.gaitSample={tick,xyz:[...actor.xyz]};
  return {distance:continuous?distance:0, speed:state.gaitSpeed??0, dt:continuous?dt:0,
    heading:state.gaitHeading,continuous:!!continuous};''')
 s=swap(s,'function webglAssistantFlag(out, x, y, length) {\n  const scale=1/length;\n  webglBox(out,x,y,5*scale,.35*scale,.35*scale,8*scale,0,[.18,.19,.20]);', '''function webglAssistantFlag(out, x, y, length, gripZ=0) {
  const scale=1/length;
  webglBox(out,x,y,gripZ-7*scale,.35*scale,.35*scale,8*scale,0,[.18,.19,.20]);''')
 s=swap(s,'y,(9+row*2)*scale,2*scale', 'y,gripZ+(-7+row*2)*scale,2*scale')
 s=swap(s,'      webglAssistantFlag(vertices,ax,ay,frame.pitch_length);', '''      const facing=assistant.facing_raw*Math.PI/180;
      webglAssistantFlag(vertices,ax+.004*Math.cos(facing),ay-.004*Math.sin(facing),frame.pitch_length,9/frame.pitch_length);''')
 return s

def skeletal(s):
 s=swap(s,'  let bench, benchSignature="", benchBuilds=0;', '  let bench, benchSignature="", benchBuilds=0;\n  let warmups;')
 s=swap(s,'      if(bench)bench.visible=false;', '      if(bench)bench.visible=false;\n      if(warmups)warmups.visible=false;')
 s=swap(s,'    canvas.dataset.benchLabels="none";', '''    canvas.dataset.benchLabels="none";
    canvas.dataset.benchFacing="pitch:+X";
    canvas.dataset.medicalStaff="2";
    canvas.dataset.sidelineSource="presentation";''')
 s=swap(s,'    if (posesChanged) {\n      const present = new Set();', '''    if (posesChanged) {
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
      const present = new Set();''')
 s=swap(s,'    state.legPose = [];\n    const scale = 10 / frame.pitch_length;', '''    state.legPose = [];
    if(state.lookPose){state.lookPose[0].quaternion.copy(state.lookPose[1]);state.lookPose=null;}
    const scale = 10 / frame.pitch_length;''')
 s=swap(s,'    if(state.flag) state.flag.position.set(x,y,0);\n','')
 start=s.index('    const facing = contact?.direction ?? actor.direction ?? (actor.facing_raw ?? 0) * Math.PI / 180;')
 end=s.index('    const walking=animations.get',start)
 s=s[:start]+'''    const tick=frame.animation_tick??frame.requested_display_tick;
    const gait=webglGaitStep(state,actor,tick);
    const speed=gait.speed, moving=speed>.12;
    const nativeFacing=actor.direction??(actor.facing_raw??0)*Math.PI/180;
    const toBall=[frame.ball_xyz[0]-actor.xyz[0],frame.ball_xyz[1]-actor.xyz[1]];
    const ballFacing=Math.hypot(...toBall)>1?Math.atan2(...toBall):nativeFacing;
    const offBall=!referee && !actor.goalkeeper && actor.actor!==frame.ball_holder && actor.actor!==frame.ball_owner_actor;
    const facing=contact?.direction ?? (offBall ? speed>.7?(gait.heading??nativeFacing):ballFacing : nativeFacing);
    const targetFacing=Math.PI-facing;
    if(state.facing===undefined || !gait.continuous || contact)state.facing=targetFacing;
    else if(gait.dt>0)state.facing+=Math.atan2(Math.sin(targetFacing-state.facing),Math.cos(targetFacing-state.facing))*(1-Math.exp(-gait.dt*6));
    body.rotation.z=state.facing;
''' +s[end:]
 s=swap(s,'    body.updateMatrixWorld(true);\n    if (kick && contact.ball) {', '''    if(offBall && !contact && !nativeAction && nodes.has("neck")) {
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
        state.flag.position.copy(grip);state.flag.rotation.z=-facing;
        state.flagGrip=grip.toArray();
      }
    }
    if (kick && contact.ball) {''')
 s=swap(s,'clip:name, time:action?.time??seconds, speed, gaitPhase:state.gaitPhase, runBlend};',
   'clip:name, time:action?.time??seconds, speed, gaitPhase:state.gaitPhase, runBlend, facing, travelHeading:gait.heading, ballFacing};')
 s=swap(s,'        if(state.flag)state.flag.visible=state.body.visible;', '        if(state.flag && !state.body.visible)state.flag.visible=false;')
 s=swap(s,'    canvas.dataset.assistantSource="presentation";', '''    canvas.dataset.assistantSource="presentation";
    canvas.dataset.assistantFlags=JSON.stringify([...actors.values()].filter(s=>s.flag && s.flagGrip).map(s=>({
      grip:s.flagGrip,flag:s.flag.position.toArray(),anchor:"right-hand"})));''')
 return s

for folder in [STAGE/'pkm_playback_29',SOURCE]:
 edit(folder,'match_webgl.js',webgl);edit(folder,'match_skeletal.js',skeletal)
 edit(folder,'replay_3d.html',lambda s:swap(s,'document.title="FM08 · 3D · R2";','document.title="FM08 · 3D · R3";'))
(RUN/'CHANGES.json').write_text(json.dumps(changes,indent=2),encoding='utf-8')
print(json.dumps({'stage':str(STAGE),'changes':len(changes)}))
