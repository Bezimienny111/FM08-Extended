from pathlib import Path
import json,shutil,hashlib,subprocess
ROOT=Path('J:/FM08dev');REPO=ROOT/'FmLauncher';RUN=Path(__file__).resolve().parent
DEST=REPO/'dev-checkpoints/2026-12-04';WORK=DEST/'workspace'
if DEST.exists():raise SystemExit('Refusing to overwrite source checkpoint')
WORK.mkdir(parents=True)
manifest=[]
def copy(source,target):
 target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)
 manifest.append({'source':str(source.relative_to(ROOT)),'backup':str(target.relative_to(DEST)),
  'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
def mirror(source,target):
 for file in sorted(source.rglob('*')):
  if file.is_file() and '__pycache__' not in file.parts:copy(file,target/file.relative_to(source))

for name in ['AGENTS.md','wznowienie.md']:copy(ROOT/name,WORK/name)
wb=ROOT/'FM08-Database-Workbench'
for file in sorted(wb.iterdir()):
 if file.is_file() and file.suffix in {'.py','.ps1','.md','.cs','.c','.h','.json','.toml'} and file.stat().st_size<=2_000_000:
  copy(file,WORK/'FM08-Database-Workbench'/file.name)
for name in ['config','managed','native']:mirror(wb/name,WORK/'FM08-Database-Workbench'/name)
accepted=wb/'runs/reputation-rankinfo-cold-start-fix-20261203-a/source'
mirror(accepted,WORK/'FM08-Database-Workbench/runs/reputation-rankinfo-cold-start-fix-20261203-a/source')
for runname in ['viewer-surroundings-20261204-a','viewer-bench-gait-20261204-a','viewer-sideline-20261204-a']:
 source=wb/'runs'/runname
 for file in sorted(source.iterdir()):
  if file.is_file() and file.suffix in {'.py','.cjs','.json'} and not file.name.startswith('LIVE_') and file.stat().st_size<1_000_000:
   copy(file,WORK/'FM08-Database-Workbench/runs'/runname/file.name)

live=wb/'runs/viewer-sideline-20261204-a/MatchViewer'
mirror(live,WORK/'FM08-Database-Workbench/runs/viewer-sideline-20261204-a/MatchViewer')
source=REPO/'data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29'
target=WORK/'FmLauncher/data/research/MATCH_ENGINE_3D_20261123/pkm_playback_29'
mirror(live/'pkm_playback_29',target)
for file in sorted(source.iterdir()):
 if file.is_file() and file.suffix in {'.py','.js','.cjs','.html','.md'}:copy(file,target/file.name)
for name in ['replay-live-v2-motion-20261129-141631833.json','WEBGL_LIVE_ROLES_SAMPLE.json']:
 copy(source/name,target/name)
for file in sorted(source.glob('WEBGL_NATIVE_*.json')):copy(file,target/file.name)
copy(live/'commentary_event_inventory.json',target.parent/'commentary_event_inventory.json')
copy(ROOT/'reference/OpenFM2007_20261204.REFERENCE.json',DEST/'OpenFM2007_20261204.REFERENCE.json')
copy(RUN/'snapshot.py',DEST/'snapshot.py')
# Entries intentionally copied twice (canonical root files replace staged base) keep the final owner.
entries={item['backup']:item for item in manifest}
report={'date':'2026-12-04','kind':'source checkpoint, not a release','files':list(entries.values()),
 'excluded':['game executables and original game data','database releases and saves','build outputs and private runtime packages',
             'raw video/screenshots/browser profiles','third-party OpenFM checkout (URL+commit recorded instead)'],
 'acceptedNativeSource':'workspace/FM08-Database-Workbench/runs/reputation-rankinfo-cold-start-fix-20261203-a/source',
 'viewerTrial':'workspace/FM08-Database-Workbench/runs/viewer-sideline-20261204-a/MatchViewer'}
(DEST/'MANIFEST.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(DEST/'RESTORE.md').write_text('''# Source checkpoint — 4 December 2026

This branch preserves current development code, tests and documentation. It is not a release or a claim that every feature is complete.

The normal repository src/, native/, documentation/ and tests/ contain current launcher development sources. workspace/ preserves selected files that live outside Git or under the ignored data/ tree: Database Workbench source/configuration, the accepted isolated ColdStart native source variant, and the 3D viewer with its licensed assets and retained replay test fixtures.

The root native/UefaModern sources are not automatically the accepted ColdStart 913097d3 variant. Its exact source is preserved at the path recorded in MANIFEST.json. Build receipts, complete binary ancestry and a compiled release are separate local artifacts; do not rebuild the root and label it the accepted private package without validating the binding.

For source restoration, recover the normal repository and copy workspace/ into a separate FM08dev workspace, preserving its relative paths. Existing databases/saves must be backed up separately before any restoration. Original FM files, database packages, playable saves, recorded video, browser profiles and build outputs are deliberately excluded.

The viewer R3 has source and browser checks for benches, presentation warmups/medical team, distance-driven gait, movement-facing and hand-attached assistant flags. Live visual acceptance remains pending. Warming and medical behavior are visual approximations, not recovered native instructions. The active launcher button still points to the earlier immutable viewer; R3 is a standalone private trial.

FM08-Database-Tools has its own source backup branch in its existing GitHub repository. The dated OpenFM2007 reference is a separate local clone; the adjacent reference receipt records its upstream URL and exact HEAD. Neither old reference copy was changed.

MANIFEST.json records the final SHA-256 of copied files. The snapshot subtree disables Git newline conversion to preserve those bytes. License/third-party notices accompany viewer assets. No game installation, proprietary database dump or save is required in this Git backup.
''',encoding='utf-8')
attribute=REPO/'.gitattributes';text=attribute.read_text('utf-8')
rule='dev-checkpoints/2026-12-04/** -text'
if rule not in text:attribute.write_text(text.rstrip()+'\n\n# Preserve exact bytes in the dated source checkpoint.\n'+rule+'\n',encoding='utf-8')
print(json.dumps({'snapshot':str(DEST),'files':len(entries),'bytes':sum(item['bytes'] for item in entries.values())}))
