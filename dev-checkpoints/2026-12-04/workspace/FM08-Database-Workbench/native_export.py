"""Isolated parser build; preserves legacy sources and never launches editor GUI."""
import json
import hashlib
from pathlib import Path
import subprocess
import time
import uuid
import workbench as wb

CORE = ('FM08_Database_Editor.cs','NativeStaff.cs','NativeStaffCreation.cs',
        'NativeStaffConversion.cs','NativeStaffType1Publication.cs','NativeLoans.cs',
        'NativeRosters.cs','NativePersonality.cs')


def structured_team_source(text):
    """Change only the frozen resolver in an owned build copy, never legacy files."""
    begin='\tprivate static int GetNativeClubContractReference('
    end='\tprivate static bool IsNativeReserveClub('
    if text.count(begin)!=1 or text.count(end)!=1:raise ValueError('TEAM resolver boundaries changed')
    start,stop=text.index(begin),text.index(end)
    if start>=stop or hashlib.sha256(text[start:stop].encode()).hexdigest()!='532f081b13d645b00d81a40d7ea72f0c5d9e97596c60c263954efe93e66bb5bd':
        raise ValueError('Frozen TEAM resolver changed; review before deriving a replacement')
    replacement='\tprivate static int GetNativeClubContractReference(byte[] server, NativeClubDivisionRecord record)\n\t{\n\t\treturn ReadWorkbenchTeamTail(server, record).FamilyIndex;\n\t}\n\n'
    return text[:start]+replacement+text[stop:]


def build(entry='ReadOnlyPlayers'):
    if entry not in ('ReadOnlyPlayers','ReadOnlyNations','ReadOnlyClubs','ReadOnlyNames','ReadOnlyManagers','WorkbenchBatch'):raise ValueError('Unsupported native entry')
    inputs = [wb.ROOT/'FM08-Database-Tools'/name for name in CORE]
    inputs.append(wb.HERE/'native/TeamTail.cs')
    inputs.append(wb.HERE/'native/ExportPlayers.cs')
    inputs.append(wb.HERE/'native/ExportRelations.cs')
    future=wb.ROOT/'FM08-Database-Tools/scratch/AuditNativeFutureTransfers.cs'
    inputs.append(future)
    if entry=='WorkbenchBatch':inputs.extend([wb.HERE/'native/BatchWriter.cs',wb.HERE/'native/MixedBatch.cs',wb.HERE/'native/NameTables.cs',wb.HERE/'native/NameBatch.cs',wb.HERE/'native/ClubNameBatch.cs',wb.HERE/'native/ManagerSnapshot.cs',wb.HERE/'native/ManagerBatch.cs'])
    if entry=='ReadOnlyNations':inputs.append(wb.HERE/'native/ExportNations.cs')
    if entry=='ReadOnlyClubs':inputs.append(wb.HERE/'native/ExportClubOverview.cs')
    if entry=='ReadOnlyNames':inputs.extend([wb.HERE/'native/NameTables.cs',wb.HERE/'native/ExportNameTables.cs'])
    if entry=='ReadOnlyManagers':inputs.append(wb.HERE/'native/ManagerSnapshot.cs')
    pins = {str(p.relative_to(wb.ROOT)):wb.digest(p) for p in inputs}
    pins['orchestrator']=wb.digest(Path(__file__))
    pins['entry']=entry
    key = hashlib.sha256(json.dumps(pins,sort_keys=True).encode()).hexdigest()[:16]
    prefix={'ReadOnlyPlayers':'readonly-','ReadOnlyNations':'readonly-nations-','ReadOnlyClubs':'readonly-clubs-','ReadOnlyNames':'readonly-names-','ReadOnlyManagers':'readonly-managers-','WorkbenchBatch':'writer-'}[entry]
    binary_name=entry+'.exe'
    for existing in sorted((wb.HERE/'builds').glob(prefix+key+'-*')):
        receipt=existing/'build.json'
        if not receipt.exists():continue
        saved=json.loads(receipt.read_text(encoding='utf-8'))
        if saved['inputs']!=pins or wb.digest(existing/binary_name)!=saved['binary_sha256']:
            raise ValueError('Parser build pins changed')
        return existing/binary_name
    folder=wb.HERE/'builds'/(prefix+key+'-'+uuid.uuid4().hex[:8])
    receipt=folder/'build.json'
    folder.mkdir(parents=True,exist_ok=False)
    files=[]
    for path in inputs:
        text=path.read_text(encoding='utf-8-sig')
        if path==future:
            # Reuse only the bounded parser and its pure helpers, not audit GUI/IO.
            markers=['public sealed class Transfer','sealed class Identity','static void Require','public static string Classify']
            if any(text.count(marker)!=1 for marker in markers):raise ValueError('Future parser source layout changed')
            record=text[text.index(markers[0]):text.index(markers[1])]
            methods=text[text.index(markers[2]):text.index(markers[3])]
            text='using System; using System.IO; using System.Collections.Generic; public static class ReadOnlyFuture { const int RecordSize=35; '+record+methods+' }'
        if path.name=='FM08_Database_Editor.cs':
            text=structured_team_source(text)
            old='File.'+'Delete(metadata[0]);'
            if text.count(old)!=1:raise ValueError('Legacy metadata guard differs')
            text=text.replace(old,'throw new InvalidOperationException("Metadata deletion disabled in isolated parser build");')
            for line in text.splitlines():
                if 'Process.'+'Start(' in line:
                    text=text.replace(line,'throw new InvalidOperationException("External launch disabled in isolated parser build");')
        if wb.DELETION.search(text):raise ValueError('Potential deletion in parser source: '+path.name)
        if 'Process.'+'Start(' in text:raise ValueError('Unreviewed child launch')
        target=folder/path.name
        with target.open('x',encoding='utf-8-sig') as stream:stream.write(text)
        files.append(str(target))
        if entry=='ReadOnlyNations' and path.name=='NativeStaffCreation.cs':
            # Retain every existing guard; expose the UID/footer already validated by this pure method.
            begin='public static Dictionary<int, string> ReadNativeStaffNationReferences('
            end='    // Creates explicit technical free type1 records.'
            if text.count(begin)!=1 or text.count(end)!=1:raise ValueError('Typed NATION reader layout changed')
            method=text[text.index(begin):text.index(end)]
            replacements={begin:'public static List<WorkbenchNationReference> ReadWorkbenchNationReferences(',
                          'var result = new Dictionary<int,string>();':'var result = new List<WorkbenchNationReference>();',
                          'result.Add(i,labels[i].Name);':'result.Add(new WorkbenchNationReference { Index=i, Uid=candidates[i][0].Item3, Name=labels[i].Name, ClientNameOffset=candidates[i][0].Item1, ClientFooterOffset=candidates[i][0].Item2, ServerFooterOffset=position });'}
            for old,new in replacements.items():
                if method.count(old)!=1:raise ValueError('Typed NATION projection guard changed')
                method=method.replace(old,new)
            derived='using System; using System.IO; using System.Linq; using System.Collections.Generic; public partial class FM08_Database_Editor { '+method+' }'
            if wb.DELETION.search(derived) or 'Process.'+'Start(' in derived:raise ValueError('Unsafe derived NATION source')
            target=folder/'ReadOnlyNationProjection.cs'
            with target.open('x',encoding='utf-8-sig') as stream:stream.write(derived)
            files.append(str(target))
    compiler=Path('C:/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe')
    args=[str(compiler),'/nologo','/optimize+','/platform:x64','/target:exe','/main:'+entry,'/out:'+str(folder/binary_name)]
    args+=['/r:'+x for x in ('System.Core.dll','System.Windows.Forms.dll','System.Drawing.dll','System.Xml.dll','System.Web.Extensions.dll')]
    with (folder/'build.log').open('x',encoding='utf-8') as log:
        result=subprocess.run(args+files,stdout=log,stderr=subprocess.STDOUT)
    if result.returncode:raise RuntimeError((folder/'build.log').read_text(encoding='utf-8',errors='replace'))
    wb.dump_new(receipt,dict(inputs=pins,binary_sha256=wb.digest(folder/binary_name),disabled=['metadata-delete','external-launch'],entry=entry))
    return folder/binary_name


def export(source,output):
    source,output=Path(source).resolve(),Path(output).resolve()
    if output.exists() or output==source or source in output.parents:raise ValueError('Expected new output outside source')
    before=wb.inventory(source)
    started=time.perf_counter()
    binary=build()
    subprocess.run([str(binary),str(source),str(output)],check=True)
    if wb.inventory(source)!=before:raise ValueError('Protected source changed')
    wb.dump_new(output/'provenance.json',dict(schema=1,source=str(source),files=before,
                parser_sha256=wb.digest(binary),csv_sha256=wb.digest(output/'players.csv'),
                exports={p.name:wb.digest(p) for p in output.iterdir() if p.is_file()},
                seconds=round(time.perf_counter()-started,4),scope='Parsed PLAYER identities; staff/complete typed coverage not yet proved',database_writes=0))
    return output


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',required=True)
    p.add_argument('--output',required=True)
    a=p.parse_args()
    print(export(a.source,a.output))
