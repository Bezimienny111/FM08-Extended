from pathlib import Path
import ctypes,json,time,urllib.request
from ctypes import wintypes
from PIL import ImageGrab
import cv2,numpy as np

run=Path(__file__).resolve().parent
folder=run/'live-baseline'
folder.mkdir(exist_ok=False)
url=(run.parent/'viewer-bench-gait-20261204-a/live.stdout.txt').read_text('utf-8-sig').strip()
user=ctypes.WinDLL('user32',use_last_error=True)
user.SetProcessDPIAware()
user.GetWindowRect.argtypes=[wintypes.HWND,ctypes.POINTER(wintypes.RECT)]
user.GetWindowThreadProcessId.argtypes=[wintypes.HWND,ctypes.POINTER(wintypes.DWORD)]
def rect(window,expected_pid):
 owner=wintypes.DWORD();user.GetWindowThreadProcessId(window,ctypes.byref(owner))
 if owner.value!=expected_pid:raise RuntimeError('Window owner changed')
 value=wintypes.RECT()
 if not user.GetWindowRect(window,ctypes.byref(value)):raise RuntimeError('Window unavailable')
 return value.left,value.top,value.right,value.bottom
viewer=rect(592902,17840);game=rect(264526,9548)
frames=[];writers={}
try:
 start=time.monotonic()
 for i in range(80):
  deadline=start+i/8
  if time.monotonic()<deadline:time.sleep(deadline-time.monotonic())
  with urllib.request.urlopen(url+'frame',timeout=2) as response:packet=json.load(response)
  frames.append({'elapsed':time.monotonic()-start,'packet':packet})
  for name,box in [('viewer',viewer),('fm',game)]:
   image=ImageGrab.grab(bbox=box,all_screens=True)
   if i%10==0:image.save(folder/f'{name}-{i:03}.png')
   data=cv2.cvtColor(np.array(image),cv2.COLOR_RGB2BGR)
   if name not in writers:
    writer=cv2.VideoWriter(str(folder/f'{name}.avi'),cv2.VideoWriter_fourcc(*'MJPG'),8,(data.shape[1],data.shape[0]))
    if not writer.isOpened():raise RuntimeError('Video encoding unavailable')
    writers[name]=writer
   writers[name].write(data)
finally:
 for writer in writers.values():writer.release()
 (folder/'samples.json').write_text(json.dumps(frames,separators=(',',':')),encoding='utf-8')
ticks=[sample['packet']['capture']['frames'][0]['requested_display_tick'] for sample in frames if sample['packet'].get('state')=='live']
report={'samples':len(frames),'distinctTicks':len(set(ticks)),'firstTick':ticks[0] if ticks else None,'lastTick':ticks[-1] if ticks else None,
        'windowBoxes':{'viewer':viewer,'fm':game},'capture':'Visible-screen window rectangles; overlap remains in captured pixels','gameWrites':0}
(folder/'RESULT.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report))
