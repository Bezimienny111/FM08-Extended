using System;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using FmLauncher;

internal static class ModernPreparedCaptureChecks
{
    internal static int Main(string[] args)
    {
        byte[] actual=File.ReadAllBytes(args[0]),wire=actual.ToArray();int checks=0,reads=0;bool changeAfterBody=false;
        const uint at=0x20000000;
        byte[] Read(uint address,int count){reads++;var b=wire.AsSpan(checked((int)(address-at)),count).ToArray();
            if(changeAfterBody&&address==at+32)BitConverter.GetBytes(99u).CopyTo(wire,12);return b;}
        uint epoch=BitConverter.ToUInt32(actual,16),events=BitConverter.ToUInt32(actual,20);
        void Need(bool yes,string why){if(!yes)throw new Exception(why);checks++;}
        void Reject(Action action,string why){try{action();}catch(InvalidDataException){Need(true,why);return;}throw new Exception(why);}
        Need(events==1,"actual runtime capture is the prepared first annual event");
        var image=UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events);
        Need(image is {Abi:5}&&image.Watermark==events&&image.Bytes.SequenceEqual(actual.AsSpan(32,UefaNativeWorld4Image.ByteLength).ToArray()),"stable actual prepared capture preserved exactly");
        reads=0;BitConverter.GetBytes(1u).CopyTo(wire,8);
        Need(UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events) is null&&reads==1,"active native writer waits without reading body");
        Reject(()=>UefaPrivateTransportReader.ReadModern(Read,at),"ordinary stable capture still rejects active writer");
        wire=actual.ToArray();BitConverter.GetBytes(events-1).CopyTo(wire,20);reads=0;
        Need(UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events) is null&&reads==1,"prior event waits before body; never publishes stale capture");
        wire=actual.ToArray();changeAfterBody=true;
        Need(UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events) is null,"serial change during body read waits without publishing mixed bytes");
        changeAfterBody=false;wire=actual.ToArray();
        Need(UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events)?.Watermark==events,"subsequent stable poll succeeds");
        foreach(var edit in new[]{(0,4u),(8,2u),(16,epoch+1),(20,events+1),(24,2u),(28,1u)}){
            wire=actual.ToArray();BitConverter.GetBytes(edit.Item2).CopyTo(wire,edit.Item1);
            Reject(()=>UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events),"malformed/foreign header still rejected at "+edit.Item1);
        }
        wire=actual.ToArray();BitConverter.GetBytes(1u).CopyTo(wire,32+28);
        Reject(()=>UefaPrivateTransportReader.TryReadModernAfter(Read,at,epoch,events),"stable malformed World4 rejected, no fallback");
        var result=new{Status="PASS_ACTUAL_PREPARED_CAPTURE_WITH_SYNTHETIC_WRITER_INTERLEAVINGS_NOT_NEW_FM_TEST",Checks=checks,
            CaptureSha256=Convert.ToHexString(SHA256.HashData(actual)),ProcessWrites=0};
        Directory.CreateDirectory(args[1]);File.WriteAllText(Path.Combine(args[1],"RESULT.json"),JsonSerializer.Serialize(result));
        Console.WriteLine(JsonSerializer.Serialize(result));return 0;
    }
}
