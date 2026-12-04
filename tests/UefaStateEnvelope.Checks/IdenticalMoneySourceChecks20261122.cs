using System;
using System.Buffers.Binary;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

// File-backed owned exercise of the ACTUAL private save monitor. No FM access.
internal static class IdenticalMoneySourceChecks20261122
{
    public static int Main(string[] args)
    {
        using var md=JsonDocument.Parse(File.ReadAllBytes(args[1]));
        var frozen=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,
            md.RootElement.GetProperty("RulesSha256").GetString()!);
        var world=UefaDomainCodec.ReadStoredWorld(frozen);var state=UefaDomainCodec.Decode(frozen,world);
        var image=UefaNativeWorld4Image.FromCheckpoint(state.Runs.NativeCheckpoint!,state);
        string output=Path.GetFullPath(args[2]);if(Directory.Exists(output))throw new IOException("New output required");Directory.CreateDirectory(output);
        int checks=0;void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
        void Refuse(Action action){try{action();}catch(Exception e)when(e is InvalidDataException or InvalidOperationException){checks++;return;}throw new Exception("Invalid source bypassed publication guard");}
        uint date=state.Runs.NativeCheckpoint!.NativeSaveDate!.Value;
        var capture=new UefaCapturedNativeState(1,5,image.Bytes,image.Epoch,image.Watermark);
        byte[] original=capture.Bytes.ToArray();
        UefaPrivateMoneyRequest Request(uint? atDate=null,uint? token=null)
        {
            byte[] wire=new byte[UefaPrivateMoneyTransport.Size];
            void P(int at,uint n)=>BinaryPrimitives.WriteUInt32LittleEndian(wire.AsSpan(at,4),n);
            foreach(var p in new(uint,uint)[]{(0,1),(4,(uint)wire.Length),(8,1),(12,1),(16,1),(20,1),(24,image.Epoch),
                (28,checked((uint)image.Watermark)),(32,(uint)image.Season),(36,token??world.Token),(40,atDate??date),(60,1),(72,1)})P((int)p.Item1,p.Item2);
            Convert.FromHexString(image.Finance.Years.Single(y=>y.Season==image.Season).PolicySha256).CopyTo(wire,80);
            image.Full.Bytes.CopyTo(wire,UefaPrivateMoneyTransport.SourceOffset);
            return new(wire[..80],wire[80..]);
        }
        bool pendingFault=false;
        var saves=new UefaPrivateSaveMonitor((_,_)=>throw new Exception("No process reads allowed"),
            (_,_)=>throw new Exception("No process writes allowed"),1,2,3,image.Season,frozen.RulesSha256,output,
            _=>world,_=>state,_=>{},modernMoney:true,modernFactReceipts:_=>pendingFault
                ?throw new InvalidDataException("Owned pending-facts guard") :Array.Empty<UefaModernFinancialFacts.Retained>());
        Guid epoch=Guid.NewGuid();var publisher=new UefaStatePublisher(epoch,frozen,world,image.Watermark);
        saves.AdoptLoaded(new UefaSaveSession(publisher,world,1,output),world,image.Epoch,1);
        var request=Request();
        var sw=Stopwatch.StartNew();var first=saves.SynchronizeMoneySource(request,capture);sw.Stop();double fullMs=sw.Elapsed.TotalMilliseconds;
        Need(saves.IdenticalMoneySourcesReused==0,"First source must perform ordinary full publication");
        sw.Restart();var repeat=saves.SynchronizeMoneySource(request,capture);sw.Stop();double repeatMs=sw.Elapsed.TotalMilliseconds;
        Need(repeat.Revision==first.Revision&&saves.IdenticalMoneySourcesReused==1,"Identical source must retain exact validated revision");
        capture.Bytes[^1]^=1;
        var clean=capture with{Bytes=original.ToArray()};saves.SynchronizeMoneySource(request,clean);
        Need(saves.IdenticalMoneySourcesReused==2,"Witness must own bytes independent of caller aliases");
        var corrupt=clean with{Bytes=clean.Bytes.ToArray()};corrupt.Bytes[^1]^=1;
        Refuse(()=>saves.SynchronizeMoneySource(request,corrupt));
        Need(publisher.ReadPublished(epoch).Revision==first.Revision,"Corrupt source must leave publisher unchanged");
        Refuse(()=>saves.SynchronizeMoneySource(Request(date-1),clean));
        Refuse(()=>saves.SynchronizeMoneySource(request,clean with{Epoch=image.Epoch+1}));
        Refuse(()=>saves.SynchronizeMoneySource(Request(token:world.Token+1),clean));
        pendingFault=true;Refuse(()=>saves.SynchronizeMoneySource(request,clean));pendingFault=false;
        publisher.PublishNativeCheckpoint(epoch,image.Watermark,image.Season,s=>s with{Runs=s.Runs with{
            NativeCheckpoint=s.Runs.NativeCheckpoint! with{NativeSaveDate=date+1}}});
        Guid later=publisher.ReadPublished(epoch).Revision;
        Refuse(()=>saves.SynchronizeMoneySource(request,clean));
        Need(publisher.ReadPublished(epoch).Revision==later,"Changed publisher revision must not reuse stale witness or roll back date");
        epoch=Guid.NewGuid();publisher=new UefaStatePublisher(epoch,frozen,world,image.Watermark);
        saves.AdoptLoaded(new UefaSaveSession(publisher,world,2,output),world,image.Epoch,2);
        int oldHits=saves.IdenticalMoneySourcesReused;saves.SynchronizeMoneySource(request,clean);
        Need(saves.IdenticalMoneySourcesReused==oldHits,"New session must perform full publication even with identical raw bytes");
        saves.SynchronizeMoneySource(request,clean);Need(saves.IdenticalMoneySourcesReused==oldHits+1,"New session may reuse only its own subsequent exact publication");
        var report=new{Status="PASS_AUTHENTIC_SAVE_OWNED_IDENTICAL_MONEY_SOURCE_AND_MUTATION_LIFECYCLE_GUARDS",Checks=checks,
            Save=Path.GetFullPath(args[0]),FirstFullSynchronizationMs=fullMs,IdenticalSynchronizationMs=repeatMs,
            NoDomainGraphCache=true,NativeReads=false,NativeWrites=false,Payments=false,Limit="Single owned measurement, not a full FM settlement benchmark"};
        File.WriteAllText(Path.Combine(output,"RESULT.json"),JsonSerializer.Serialize(report,new JsonSerializerOptions{WriteIndented=true}));
        Console.WriteLine(JsonSerializer.Serialize(report));return 0;
    }
}
