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
      document.querySelectorAll('body > *').forEach(el=>{if(el!==canvas)el.style.display='none'});
      const gl=canvas.getContext('webgl2');
      return {normal,inNet,afterReset:{...canvas.dataset},cameraOnlyNoPoseChange,glError:gl.getError(),version:gl.getParameter(gl.VERSION)};
    })()`);
    assert.equal(result.normal.assistants,'2');assert.equal(result.normal.skeletalPlayers,'22');assert.equal(result.normal.assistantSource,'presentation');
    assert.equal(result.normal.referee,'true');assert.equal(result.inNet.ballMode,'goal-net');
    const ball=JSON.parse(result.inNet.ballWorld);assert.ok(ball[1]>-.5-35/sample.pitch_length);
    assert.equal(result.afterReset.ballMode,'native');assert.ok(result.cameraOnlyNoPoseChange);assert.equal(result.glError,0);
    assert.equal(errors.length,0);
    const shot=await send('Page.captureScreenshot',{format:'png'});fs.writeFileSync(path.join(__dirname,'VIEWER.png'),Buffer.from(shot.data,'base64'));
    fs.writeFileSync(path.join(__dirname,'CHECKS.json'),JSON.stringify({result:'PASS',geometricCases:checks,
      nativeGoal:{file:goalFile,frames:goalFrames.length,heldFrames:nativeGoalFramesHeld,sourceUnmodified:true},browser:result,pageErrors:errors},null,2));
    console.log(JSON.stringify({result:'PASS',geometricCases:checks,renderCalls:result.normal.renderCalls,triangles:result.normal.triangles,screenshot:'VIEWER.png'}));
    await Promise.race([send('Browser.close'),wait(1500)]).catch(()=>{});
  }finally{if(ws)ws.close();if(browser.exitCode===null)browser.kill();server.close();}
}
main().catch(error=>{console.error(error);process.exitCode=1;});
