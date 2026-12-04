from pathlib import Path
import hashlib
import json
import shutil

ROOT = Path('J:/FM08dev')
RUN = Path(__file__).resolve().parent
SOURCE = ROOT / 'FmLauncher/data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29'
PACKAGE = ROOT / 'Launcher_ReputationRankings_DEV_20261202_01/FM08-Extended-Launcher-X54-AnnualRankInfo-ColdStart/MatchViewer'
STAGE = RUN / 'MatchViewer'
if STAGE.exists():
    for name in ['match_webgl.js', 'match_skeletal.js']:
        if (STAGE/'pkm_playback_29'/name).read_bytes() != (PACKAGE/'pkm_playback_29'/name).read_bytes():
            raise SystemExit('Refusing to overwrite changed staged viewer')
else:
    shutil.copytree(PACKAGE, STAGE, ignore=shutil.ignore_patterns('__pycache__'))
receipt = []

def change(folder, filename, replacements):
    path = folder / filename
    raw = path.read_bytes()
    text = raw.decode('utf-8-sig').replace('\r\n', '\n')
    for before, after in replacements:
        if text.count(before) != 1:
            raise RuntimeError(f'{path}: expected exactly one replacement: {before[:90]!r}')
        text = text.replace(before, after)
    backup = RUN / 'before' / ('source' if folder == SOURCE else 'staged') / filename
    backup.parent.mkdir(parents=True, exist_ok=True)
    backup.write_bytes(raw)
    path.write_text(text, encoding='utf-8', newline='')
    receipt.append({'path': str(path), 'before': hashlib.sha256(raw).hexdigest(),
                    'after': hashlib.sha256(path.read_bytes()).hexdigest()})

helpers = r'''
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

function webglAssistantFlag(out, x, y, length) {
  const scale=1/length;
  webglBox(out,x,y,5*scale,.35*scale,.35*scale,8*scale,0,[.18,.19,.20]);
  for (let col=0;col<2;col++) for(let row=0;row<2;row++)
    webglBox(out,x+(col+.5)*2*scale,y,(9+row*2)*scale,2*scale,.3*scale,2*scale,0,
      (row+col)%2 ? [1,.35,.04] : [1,.91,.12]);
}
'''

webgl = [
('function webglTriangle(out, a, b, c, rgb) {', helpers+'\nfunction webglTriangle(out, a, b, c, rgb) {'),
('  let pitchVertices = [];', '  const goalBallState = {};\n  let pitchVertices = [];'),
('    if (!frame) return;', '    if (!frame) { goalBallState.key = null; return; }'),
('    const [x, y] = webglFieldPoint(frame.ball_xyz, frame);\n    const ballRadius = .004;\n    const z = Math.max(0, frame.ball_xyz[2]) / (.02 * frame.pitch_length) + ballRadius;',
 '''    for (const assistant of webglAssistantActors(frame)) {
      addWebGLPlayer(vertices,frame,assistant,time,null,true);
      const [ax,ay]=webglFieldPoint(assistant.xyz,frame);
      webglAssistantFlag(vertices,ax,ay,frame.pitch_length);
    }
    const displayedBall = webglGoalBall(frame,goalBallState);
    const [x, y] = webglFieldPoint(displayedBall, frame);
    const ballRadius = webglGoal.ballRadius/frame.pitch_length;
    const z = Math.max(0, displayedBall[2]) / (.02 * frame.pitch_length) + ballRadius;'''),
('  const start = -.5;\n  const end = .5 - 1 / length;', '''  const start = -.5;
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
    const benchX=-half-72/length, benchY=side*75/length;
    webglBox(out,benchX,benchY,0,20/length,110/length,7/length,0,[.16,.22,.28]);
    webglBox(out,benchX-8/length,benchY,0,3/length,110/length,22/length,0,[.19,.25,.31]);
    webglBox(out,benchX,benchY,22/length,25/length,115/length,2/length,0,[.31,.38,.43]);
    for(let i=0;i<8;i++) webglBox(out,benchX,benchY+(i-3.5)*12/length,7/length,
      13/length,9/length,2/length,0,[.28,.43,.58]);
  }
  for(const x of [-half,half]) for(const y of [start,end]) {
    const flagX=x+Math.sign(x)*2/length;
    webglBox(out,flagX,y,0,.4/length,.4/length,15/length,0,webglWhite);
    webglBox(out,flagX+2/length,y,11/length,4/length,.3/length,4/length,0,[1,.85,.1]);
  }'''),
('  const mouth = 40 / length;\n  const bar = 27 / length;', '  const mouth = webglGoal.halfMouth / length;\n  const bar = webglGoal.bar / length;'),
('    const depth = 20 / length * side;', '    const depth = webglGoal.depth / length * side;')
]

skeletal = [
('  let previousTick = null;', '  const goalBallState = {};\n  let previousTick = null;'),
('      actors.set(key, state);', '''      if (actor.assistant) {
        const out=[]; webglAssistantFlag(out,0,0,frame.pitch_length);
        const buffer=new THREE.InterleavedBuffer(new Float32Array(out),6);
        const geometry=new THREE.BufferGeometry();
        geometry.setAttribute("position",new THREE.InterleavedBufferAttribute(buffer,3,0));
        geometry.setAttribute("color",new THREE.InterleavedBufferAttribute(buffer,3,3));
        state.flag=new THREE.Mesh(geometry,new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.DoubleSide}));
        state.flag.frustumCulled=false; scene.add(state.flag);
      }
      actors.set(key, state);'''),
('    scene.remove(state.body);', '''    scene.remove(state.body);
    if(state.flag){scene.remove(state.flag);state.flag.geometry.dispose();state.flag.material.dispose();}'''),
('    body.position.set(x, y, 0);', '    body.position.set(x, y, 0);\n    if(state.flag) state.flag.position.set(x,y,0);'),
('      renderedFrame = null;\n      for (const state of actors.values()) state.body.visible=false;', '''      renderedFrame = null; goalBallState.key=null;
      for (const state of actors.values()) {state.body.visible=false;if(state.flag)state.flag.visible=false;}'''),
('      for (const [id, state] of actors) {', '''      for(const assistant of webglAssistantActors(frame)) {
        present.add(assistant.actor);
        drawActor(assistant,frame,null,time,true);
      }
      for (const [id, state] of actors) {'''),
('        state.body.visible = present.has(id);', '        state.body.visible = present.has(id);\n        if(state.flag)state.flag.visible=state.body.visible;'),
('    const [bx,by]=webglFieldPoint(frame.ball_xyz,frame);', '    const displayedBall=webglGoalBall(frame,goalBallState);\n    const [bx,by]=webglFieldPoint(displayedBall,frame);'),
('    ball.position.set(bx,by,Math.max(0,frame.ball_xyz[2])/(.02*frame.pitch_length)+.11*ballScale);', '    ball.position.set(bx,by,Math.max(0,displayedBall[2])/(.02*frame.pitch_length)+.11*ballScale);'),
('    canvas.dataset.ballMode = holder ? held.mode : "native";', '    canvas.dataset.ballMode = holder ? held.mode : goalBallState.trap ? "goal-net" : "native";'),
('    canvas.dataset.skeletalPlayers=String(actors.size-(frame.referee?1:0));', '''    canvas.dataset.skeletalPlayers=String(frame.players.filter(p=>p.on_pitch).length);
    canvas.dataset.assistants="2";
    canvas.dataset.assistantSource="presentation";
    canvas.dataset.surroundings="runoff-walkway-benches";
    canvas.dataset.goalDepth=String(webglGoal.depth);''')
]

for folder in [STAGE/'pkm_playback_29', SOURCE]:
    change(folder,'match_webgl.js',webgl)
    change(folder,'match_skeletal.js',skeletal)
(RUN/'CHANGES.json').write_text(json.dumps({'files':receipt,'basePackageUnchanged':True},indent=2),encoding='utf-8')
print(json.dumps({'staged':str(STAGE),'changed':len(receipt)}))
