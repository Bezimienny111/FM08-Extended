const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const assert=require('node:assert/strict'),http=require('node:http'),{spawn}=require('node:child_process');
const folder=path.join(__dirname,'MatchViewer/pkm_playback_29');
const source=path.resolve(__dirname,'../../..','FmLauncher/data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29');
const fixture=JSON.parse(fs.readFileSync(path.join(source,'replay-live-v2-motion-20261129-141631833.json'),'utf8'));
const context=vm.createContext({});
vm.runInContext(fs.readFileSync(path.join(folder,'match_webgl.js'),'utf8'),context);
const goal=(frame,state)=>Array.from(context.webglGoalBall(frame,state));
let checks=0;
for(const length of [1000,1100,1200,1300]) for(const side of [-1,1]) {
  const line=side<0?0:length-1, width=750;
  const frame=(tick,x,y,z=0)=>({pitch_width:width,pitch_length:length,requested_display_tick:tick,
    team_names:['A','B'],ball_xyz:[x,y,z],players:[]});
  const state={},before=frame(1,width/2,line-side*10),crossing=frame(2,width/2,line+side*50,.1);
  goal(before,state);
  const ball=goal(crossing,state);
  assert.ok(state.trap); assert.ok(Math.abs(ball[1]-line)<=35-1.1+1e-9); assert.ok(ball[2]<=.54);
  assert.deepEqual(crossing.ball_xyz,[width/2,line+side*50,.1]);
  const sideways=goal(frame(3,width/2+85,line+side*70,1.2),state);
  assert.ok(Math.abs(sideways[0]-width/2)<=40-1.1+1e-9); assert.ok(sideways[2]<.54);
  const returned=frame(4,width/2,line-side*10); assert.deepEqual(goal(returned,state),returned.ball_xyz); assert.equal(state.trap,null);
  for(const [x,z] of [[width/2+60,0],[width/2,.8]]) {
    const miss={};goal(frame(1,x,line-side*10,z),miss);
    const out=frame(2,x,line+side*50,z);assert.deepEqual(goal(out,miss),out.ball_xyz);assert.equal(miss.trap,null);
  }
  const jump={};goal(before,jump);const discontinuity=frame(30,width/2,line+side*50);
  assert.deepEqual(goal(discontinuity,jump),discontinuity.ball_xyz);assert.equal(jump.trap,null);
  const rewind={};goal(before,rewind);goal(crossing,rewind);assert.deepEqual(goal(before,rewind),before.ball_xyz);assert.equal(rewind.trap,null);
  const afterSeek={};const behind=frame(1,width/2,line+side*50);assert.deepEqual(goal(behind,afterSeek),behind.ball_xyz);
  const verts=context.makeWebGLPitch(width,length);
  assert.ok(verts.every(Number.isFinite)); assert.equal(verts.length%18,0);
  assert.ok(Math.min(...verts.filter((v,i)=>i%6===0))<-width/length/2-90/length);
  const refs=context.webglAssistantActors({...before,players:[
    {on_pitch:true,goalkeeper:true,side:0,xyz:[width/2,15,0]},
    {on_pitch:true,side:0,xyz:[width/2,90,0]},
    {on_pitch:true,goalkeeper:true,side:1,xyz:[width/2,length-15,0]},
    {on_pitch:true,side:1,xyz:[width/2,length-90,0]}]});
  assert.equal(refs.length,2);assert.equal(refs[0].actor,-1);assert.equal(refs[1].actor,-2);
  assert.ok(refs[0].xyz[0]<0 && refs[1].xyz[0]>width);
  assert.ok(refs[0].xyz[1]<=length/2 && refs[1].xyz[1]>=length/2);
  checks++;
}
const reserveTest={pitch_width:750,pitch_length:1100,team_colours:[[.8,.1,.2],[.1,.2,.8]],players:[
 {actor:1,side:0,on_pitch:false,lineup_state_raw:8}, {actor:2,side:1,on_pitch:false,lineup_state_raw:8},
 {actor:3,side:0,on_pitch:false,lineup_state_raw:3}, {actor:4,side:1,on_pitch:false,lineup_state_raw:5},
 {actor:5,side:0,on_pitch:true,lineup_state_raw:1}]};
assert.equal(context.webglUnusedReserves(reserveTest).length,2);
assert.equal(context.webglBenchPlayers(reserveTest).length,0);
assert.equal(context.webglWarmupActors(reserveTest).length,2);
assert.ok(context.makeWebGLBenchPlayers(reserveTest).every(Number.isFinite));
assert.equal(context.makeWebGLBenchPlayers({...reserveTest,players:[]}).length,0);
const gaitState={}, first={xyz:[0,0,0]};context.webglGaitStep(gaitState,first,1);
assert.equal(context.webglGaitStep(gaitState,{xyz:[2,0,0]},2).distance,2);
const paused=context.webglGaitStep(gaitState,{xyz:[2,0,0]},2);assert.equal(paused.distance,0);
assert.equal(context.webglGaitStep(gaitState,{xyz:[250,0,0]},3).distance,0);
assert.equal(context.webglGaitStep(gaitState,{xyz:[0,0,0]},1).speed,0);
const gaitFunction=fs.readFileSync(path.join(folder,'match_skeletal.js'),'utf8').match(/function makeGaitCycle[\s\S]*?(?=function clonePlayer)/)[0];

for(const tick of [0,20,60,120,80000]){
  const frame={...reserveTest,requested_display_tick:tick};const warm=context.webglWarmupActors(frame);
  assert.equal(new Set(warm.map(p=>p.source_actor)).size,warm.length);
  assert.equal(warm.filter(p=>context.webglBenchPlayers(frame).some(q=>q.actor===p.source_actor)).length,0);
  assert.ok(warm.every(p=>p.xyz[0]<0 && p.xyz[1]>=0 && p.xyz[1]<=frame.pitch_length));
  assert.ok(context.makeWebGLWarmups({...frame,ball_xyz:[0,0,0]}).every(Number.isFinite));
}
const wait=ms=>new Promise(r=>setTimeout(r,ms));
const goalFile=fs.readdirSync(source).find(name=>/^WEBGL_NATIVE_SHOT_1254_\d+\.json$/.test(name));
const goalCapture=fs.readFileSync(path.join(source,goalFile),'utf8');
const goalFrames=JSON.parse(goalCapture).frames, goalState={}; let nativeGoalFramesHeld=0;
for(const frame of goalFrames){
  const rawBefore=JSON.stringify(frame);
  const shown=goal(frame,goalState);
  assert.equal(JSON.stringify(frame),rawBefore);
  if(goalState.trap){
    nativeGoalFramesHeld++;
    assert.ok(Math.abs(shown[1]-goalState.trap.line)<=35-1.1+1e-9);
  }
}
assert.ok(nativeGoalFramesHeld>0);
async function until(fn){for(let i=0;i<150;i++){const value=await fn();if(value)return value;await wait(100);}throw Error('Timed out');}
async function main(){
  const server=http.createServer((request,response)=>{
    const name=request.url==='/'?'replay_3d.html':decodeURIComponent(request.url.slice(1));
    const file=path.resolve(folder,name);
    if(!file.startsWith(folder+path.sep)||!fs.existsSync(file)||!fs.statSync(file).isFile()){response.writeHead(404).end();return;}
    const type=file.endsWith('.js')?'text/javascript':file.endsWith('.html')?'text/html':file.endsWith('.json')?'application/json':'application/octet-stream';
    response.setHeader('Content-Type',type);response.end(fs.readFileSync(file));
  });
  await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
  const address='http://127.0.0.1:'+server.address().port+'/';
  const profile=path.join(__dirname,'browser-profile-'+Date.now());
  const browser=spawn('C:/Program Files/Google/Chrome/Application/chrome.exe',[
    '--headless=new','--no-first-run','--no-default-browser-check','--disable-background-networking',
    '--enable-unsafe-swiftshader','--use-angle=swiftshader','--remote-debugging-port=0',
    '--window-size=1280,900','--user-data-dir='+profile,address],{stdio:'ignore',windowsHide:true});
  let ws;
  try{
    const portFile=path.join(profile,'DevToolsActivePort');
    const port=await until(()=>fs.existsSync(portFile)&&fs.readFileSync(portFile,'utf8').split(/\r?\n/)[0]);
    const page=await until(async()=> (await (await fetch('http://127.0.0.1:'+port+'/json/list')).json()).find(p=>p.type==='page'&&p.url===address));
    ws=new WebSocket(page.webSocketDebuggerUrl);await new Promise((resolve,reject)=>{ws.onopen=resolve;ws.onerror=reject;});
    const pending=new Map(),errors=[];let serial=0;
    ws.onmessage=event=>{const message=JSON.parse(event.data);if(message.method==='Runtime.exceptionThrown') errors.push(message.params.exceptionDetails);
      const callback=pending.get(message.id);if(callback){pending.delete(message.id);message.error?callback.reject(Error(message.error.message)):callback.resolve(message.result);}};
    const send=(method,params={})=>new Promise((resolve,reject)=>{const id=++serial;pending.set(id,{resolve,reject});ws.send(JSON.stringify({id,method,params}));});
    await send('Runtime.enable');
    const evaluate=async(expression)=>{const result=await send('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});
      if(result.exceptionDetails)throw Error(result.exceptionDetails.exception?.description??result.exceptionDetails.text);return result.result.value;};
    await until(()=>evaluate('!!window.createSkeletalMatchWebGL && document.readyState==="complete"'));
    const sample=fixture.frames.find(f=>f.players.filter(p=>p.on_pitch).length===22);
    const result=await evaluate(`(async()=>{
      const canvas=document.createElement('canvas');canvas.style='width:1200px;height:780px';document.body.appendChild(canvas);
      const render=await window.createSkeletalMatchWebGL(canvas);const frame=${JSON.stringify(sample)};
      frame.referee={xyz:[frame.pitch_width/2,frame.pitch_length/2,0],facing_raw:0};
      frame.requested_display_tick=1;frame.ball_xyz=[frame.pitch_width/2,15,.10];
      render(frame,1.50,.65,0,new Map(),.78);const normal={...canvas.dataset};
      const updates=canvas.dataset.poseUpdates;render(frame,1.51,.65,0,new Map(),.78);
      const cameraOnlyNoPoseChange=updates===canvas.dataset.poseUpdates;
      render({...frame,requested_display_tick:2,ball_xyz:[frame.pitch_width/2,-65,.10]},1.50,.65,150,new Map(),.78);
      const inNet={...canvas.dataset};
      render(null,1.50,.65,0,new Map(),.78);
      render({...frame,requested_display_tick:3},1.50,.65,300,new Map(),.78);
      const reserve=frame.players.find(p=>!p.on_pitch && p.lineup_state_raw===8);
      const outgoing=frame.players.find(p=>p.on_pitch && !p.goalkeeper && p.side===reserve.side);
      const changed={...frame,requested_display_tick:4,players:frame.players.map(p=>p.actor===reserve.actor?{...p,on_pitch:true,lineup_state_raw:1}:p.actor===outgoing.actor?{...p,on_pitch:false,lineup_state_raw:3}:p)};
      render(changed,1.50,.65,400,new Map(),.78);const afterSub={...canvas.dataset};
      const benchBuilds=canvas.dataset.benchBuilds;render(changed,1.51,.65,400,new Map(),.78);
      const cachedBenches=benchBuilds===canvas.dataset.benchBuilds;
      const person=frame.players.find(p=>p.on_pitch && !p.goalkeeper);
      function movingFrame(tick,distance,raw=0){return {...frame,requested_display_tick:tick,ball_holder:null,ball_owner_actor:null,
        players:frame.players.map(p=>p.actor===person.actor?{...p,action_raw:raw,facing_raw:180,xyz:[person.xyz[0]+distance,person.xyz[1],0],moving:undefined}:p)};}
      let slowFrame, fastFrame;
      for(let i=0;i<8;i++){slowFrame=movingFrame(100+i,i*2);render(slowFrame,1.50,.65,i*187.5,new Map(),.78);}
      const slow=JSON.parse(canvas.dataset.animations).find(p=>p.actor===person.actor);
      for(let i=0;i<8;i++){fastFrame=movingFrame(200+i,i*14);render(fastFrame,1.50,.65,i*187.5,new Map(),.78);}
      const fast=JSON.parse(canvas.dataset.animations).find(p=>p.actor===person.actor);
      render(fastFrame,1.51,.65,7*187.5,new Map(),.78);
      const pausedPhase=JSON.parse(canvas.dataset.animations).find(p=>p.actor===person.actor).gaitPhase;
      render(movingFrame(208,8*14,900),1.50,.65,1500,new Map(),.78);
      const slideStart=JSON.parse(canvas.dataset.animations).find(p=>p.actor===person.actor);
      render(movingFrame(211,11*14,900),1.50,.65,2062.5,new Map(),.78);
      const slideEnd=JSON.parse(canvas.dataset.animations).find(p=>p.actor===person.actor);
      render(movingFrame(215,11*14),1.50,.65,2812.5,new Map(),.78);
      const recovered=JSON.parse(canvas.dataset.animations).find(p=>p.actor===person.actor);
      const THREE=await import('./skeletal-contact-preview/three/build/three.module.js');
      const {GLTFLoader}=await import('./skeletal-contact-preview/three/examples/jsm/loaders/GLTFLoader.js');
      const library=await new GLTFLoader().loadAsync('./skeletal-contact-preview/assets/clips.glb');
      const cycleBuilder=(${gaitFunction});
      const cycles=library.animations.filter(a=>['movement/walk/000_accel','movement/sprint/000_idlelevel1'].includes(a.name)).map(clip=>{
        const cycle=cycleBuilder(clip);let seam=0;
        for(const track of cycle.tracks.filter(t=>t.name.endsWith('.quaternion'))){const size=track.getValueSize(),end=track.values.length-size;
          seam=Math.max(seam,...Array.from({length:size},(_,k)=>Math.abs(track.values[k]-track.values[end+k])));}
        return {name:clip.name,sourceDuration:clip.duration,cycleDuration:cycle.duration,seam};
      });
      document.querySelectorAll('body > *').forEach(el=>{if(el!==canvas)el.style.display='none'});
      render(frame,-1.55,.65,3000,new Map(),2.4,[-frame.pitch_width/frame.pitch_length/2-72/frame.pitch_length,-.02]);
      const gl=canvas.getContext('webgl2');
      return {normal,inNet,afterReset:{...canvas.dataset},afterSub,cachedBenches,slow,fast,pausedPhase,slideStart,slideEnd,recovered,cycles,
        cameraOnlyNoPoseChange,glError:gl.getError(),version:gl.getParameter(gl.VERSION)};
    })()`);
    assert.equal(result.normal.assistants,'2');assert.equal(result.normal.skeletalPlayers,'22');assert.equal(result.normal.assistantSource,'presentation');
    assert.equal(result.normal.referee,'true');assert.equal(result.inNet.ballMode,'goal-net');
    const ball=JSON.parse(result.inNet.ballWorld);assert.ok(ball[1]>-.5-35/sample.pitch_length);
    assert.equal(result.afterReset.ballMode,'native');assert.ok(result.cameraOnlyNoPoseChange);assert.equal(result.glError,0);
    const unused=[0,1].map(side=>sample.players.filter(p=>p.side===side&&!p.on_pitch&&p.lineup_state_raw===8).length);
    const initialBench=unused.map(n=>Math.max(0,n-3));
    assert.deepEqual(JSON.parse(result.normal.benchPlayers),initialBench);assert.equal(result.normal.benchLabels,'none');
    assert.deepEqual(JSON.parse(result.normal.warmingPlayers),unused.map(n=>Math.min(3,n)));
    assert.equal(result.normal.medicalStaff,'2');assert.equal(result.normal.benchFacing,'pitch:+X');
    const flags=JSON.parse(result.normal.assistantFlags);assert.equal(flags.length,2);
    for(const flag of flags){assert.equal(flag.anchor,'right-hand');assert.deepEqual(flag.grip,flag.flag);assert.ok(flag.tip[2]>=0);}
    const direction=Math.atan2(result.fast.modelForward[0],result.fast.modelForward[1]);
    assert.ok(Math.abs(Math.atan2(Math.sin(direction-Math.PI/2),Math.cos(direction-Math.PI/2)))<.02);
    const afterBench=JSON.parse(result.afterSub.benchPlayers);assert.equal(afterBench.reduce((n,x)=>n+x,0),initialBench.reduce((n,x)=>n+x,0)-1);
    assert.ok(result.cachedBenches);assert.ok(result.slow.speed>1 && result.slow.speed<3);assert.ok(result.fast.speed>12);
    assert.ok(result.slow.runBlend<.1 && result.fast.runBlend>.9);assert.equal(result.fast.gaitPhase,result.pausedPhase);
    assert.equal(result.slideStart.kind,'slide');assert.equal(result.slideEnd.kind,'slide');assert.ok(result.slideEnd.time>result.slideStart.time);
    assert.ok(result.slideEnd.pose[2][2]<result.slideStart.pose[2][2]);assert.equal(result.recovered.kind,'movement');
    assert.equal(result.cycles.length,2);for(const cycle of result.cycles){assert.ok(cycle.seam<1e-6);assert.equal(cycle.cycleDuration,2*cycle.sourceDuration);}

    assert.equal(errors.length,0);
    const shot=await send('Page.captureScreenshot',{format:'png'});fs.writeFileSync(path.join(__dirname,'VIEWER.png'),Buffer.from(shot.data,'base64'));
    fs.writeFileSync(path.join(__dirname,'CHECKS.json'),JSON.stringify({result:'PASS',geometricCases:checks,
      nativeGoal:{file:goalFile,frames:goalFrames.length,heldFrames:nativeGoalFramesHeld,sourceUnmodified:true},browser:result,pageErrors:errors},null,2));
    console.log(JSON.stringify({result:'PASS',geometricCases:checks,renderCalls:result.normal.renderCalls,triangles:result.normal.triangles,screenshot:'VIEWER.png'}));
    await Promise.race([send('Browser.close'),wait(1500)]).catch(()=>{});
  }finally{if(ws)ws.close();if(browser.exitCode===null)browser.kill();server.close();}
}
main().catch(error=>{console.error(error);process.exitCode=1;});
