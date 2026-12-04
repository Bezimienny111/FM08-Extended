from pathlib import Path
import json,shutil,hashlib

ROOT=Path('J:/FM08dev')
RUN=Path(__file__).resolve().parent
SOURCE=ROOT/'FmLauncher/data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29'
BASE=ROOT/'FM08-Database-Workbench/runs/viewer-surroundings-20261204-a/MatchViewer'
STAGE=RUN/'MatchViewer'
if STAGE.exists():raise SystemExit('Refusing to overwrite stage')
shutil.copytree(BASE,STAGE,ignore=shutil.ignore_patterns('__pycache__'))
changes=[]
def edit(folder,name,fn):
 p=folder/name;raw=p.read_bytes();s=raw.decode('utf-8-sig').replace('\r\n','\n');new=fn(s)
 backup=RUN/'before'/('source' if folder==SOURCE else 'staged')/name;backup.parent.mkdir(parents=True,exist_ok=True);backup.write_bytes(raw)
 p.write_text(new,encoding='utf-8',newline='')
 changes.append({'path':str(p),'before':hashlib.sha256(raw).hexdigest(),'after':hashlib.sha256(p.read_bytes()).hexdigest()})
def swap(s,old,new):
 if s.count(old)!=1:raise ValueError(f'Expected unique replacement: {old[:80]}')
 return s.replace(old,new)

bench=r'''
function webglBenchPlayers(frame) {
  // Only state 8 is a verified unused reserve; other off-pitch states remain unknown here.
  return frame.players.filter(p=>!p.on_pitch && p.lineup_state_raw===8);
}

function webglBenchStructure(out,width,length,side,row=0) {
  const x=-width/length/2-(72+row*28)/length, y=(side===0?-1:1)*100/length;
  webglBox(out,x,y,0,20/length,155/length,7/length,0,[.16,.22,.28]);
  webglBox(out,x-8/length,y,0,3/length,155/length,22/length,0,[.19,.25,.31]);
  webglBox(out,x,y,22/length,25/length,160/length,2/length,0,[.31,.38,.43]);
  for(let i=0;i<12;i++) webglBox(out,x,y+(i-5.5)*12/length,7/length,
    13/length,9/length,2/length,0,[.28,.43,.58]);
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
    addWebGLOctahedron(out,x-.3/length,y,19.1/length,2/length,skin);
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
  state.gaitSample={tick,xyz:[...actor.xyz]};
  return {distance:continuous?distance:0, speed:state.gaitSpeed??0, dt:continuous?dt:0};
}
'''

def webgl(s):
 s=swap(s,'function webglGoalBall(frame, state) {',bench+'\nfunction webglGoalBall(frame, state) {')
 old='''    const benchX=-half-72/length, benchY=side*75/length;
    webglBox(out,benchX,benchY,0,20/length,110/length,7/length,0,[.16,.22,.28]);
    webglBox(out,benchX-8/length,benchY,0,3/length,110/length,22/length,0,[.19,.25,.31]);
    webglBox(out,benchX,benchY,22/length,25/length,115/length,2/length,0,[.31,.38,.43]);
    for(let i=0;i<8;i++) webglBox(out,benchX,benchY+(i-3.5)*12/length,7/length,
      13/length,9/length,2/length,0,[.28,.43,.58]);'''
 s=swap(s,old,'    webglBenchStructure(out,width,length,side<0?0:1);')
 s=swap(s,'    const vertices = pitchVertices.slice();','    const vertices = pitchVertices.concat(makeWebGLBenchPlayers(frame));')
 if 'moving: distance > .1, speed_per_tick: distance / ticks,' not in s:
  s=swap(s,'moving: distance > .1,\n        xyz:','moving: distance > .1, speed_per_tick: distance / ticks,\n        xyz:')
 return s

def skeletal(s):
 s=swap(s,'    return [source.name, {clip, height: root?.createInterpolant()}];', '''    let stride=0;
    if(root) for(let i=3;i<root.values.length;i+=3)
      stride+=Math.hypot(root.values[i]-root.values[i-3],root.values[i+1]-root.values[i-2]);
    return [source.name, {clip, stride, height: root?.createInterpolant()}];''')
 s=swap(s,'  let pitch, pitchSize = "";','  let pitch, pitchSize = "";\n  let bench, benchSignature="", benchBuilds=0;')
 start=s.index('    body.rotation.z = Math.PI - facing;')
 end=s.index('    const held = heldBallPresentation(frame);',start)
 s=s[:start]+'''    const tick=frame.animation_tick??frame.requested_display_tick;
    const gait=webglGaitStep(state,actor,tick);
    const targetFacing=Math.PI-facing;
    if(state.facing===undefined || !gait.dt || contact) state.facing=targetFacing;
    else state.facing+=Math.atan2(Math.sin(targetFacing-state.facing),Math.cos(targetFacing-state.facing))*(1-Math.exp(-gait.dt*4));
    body.rotation.z=state.facing;
    const speed=gait.speed, moving=speed>.12;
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
''' +s[end:]
 # Remove the old canonical experimental action clock, if present.
 old='''    if (state.nativeAction !== actor.action_raw) {
      state.nativeAction = actor.action_raw;
      state.actionStarted = frame.animation_tick ?? frame.requested_display_tick;
    }
    if (nativeAction && animations.has(nativeAction)) seconds = Math.max(0,((frame.animation_tick ?? frame.requested_display_tick)-state.actionStarted)/30);
'''
 if old in s:s=swap(s,old,'')
 # Retain contacts and their timing; only walking/running are distance-driven.
 if 'pass:[speed > 8 ?' not in s:
  s=swap(s,'pass:["pass/walk/000_short",.10]','pass:[speed > 8 ? "pass/sprint/000" : "pass/walk/000_short",.10]')
 s=swap(s,'cross:["highpass/walk/090_long",.10]' if 'cross:["highpass/walk/090_long",.10]' in s else 'cross:[moving ? "highpass/walk/000_long" : "highpass/idle/000_long",.10]',
   'cross:[moving ? "highpass/walk/000_long" : "highpass/idle/000_long",.10]')
 start=s.index('    const name = selected.clip.name;')
 end=s.index('    body.updateMatrixWorld(true);',start)
 s=s[:start]+'''    const special=!!(contact || held?.actor===actor.actor || nativeAction);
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
''' +s[end:]
 s=swap(s,'state.animation = {actor:actor.actor, kind:contact?.kind ?? "movement", clip:name, time:action.time};',
 '''state.animation = {actor:actor.actor, kind:contact?.kind ?? (nativeAction?.startsWith("sliding/")?"slide":"movement"),
      clip:name, time:action?.time??seconds, speed, gaitPhase:state.gaitPhase, runBlend};''')
 s=swap(s,'      if (pitch) pitch.visible=false;', '      if (pitch) pitch.visible=false;\n      if(bench)bench.visible=false;')
 s=swap(s,'    pitch.visible=true;', '''    pitch.visible=true;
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
    canvas.dataset.benchLabels="none";''')
 return s

for folder in [STAGE/'pkm_playback_29',SOURCE]:
 edit(folder,'match_webgl.js',webgl)
 edit(folder,'match_skeletal.js',skeletal)
 edit(folder,'replay_3d.html',lambda s:swap(s,'localizeViewer();\nstartMatchViewer();','localizeViewer();\ndocument.title="FM08 · 3D · R2";\nstartMatchViewer();'))
(RUN/'CHANGES.json').write_text(json.dumps(changes,indent=2),encoding='utf-8')
print(json.dumps({'stage':str(STAGE),'changedFiles':len(changes)}))
