using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class ModernTransportChecks
{
    internal static int Main(string[] args)
    {
        byte[] input=File.ReadAllBytes(args[0]);int checks=0;
        void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
        UefaCapturedNativeState Read(byte[] bytes,bool changed=false){int calls=0;
            byte[] Memory(uint at,int count){var result=bytes.AsSpan(checked((int)at),count).ToArray();
                if(changed&&++calls==3)result[12]^=1;return result;}
            return UefaPrivateTransportReader.ReadModern(Memory,0);}
        void Refuse(byte[] bytes,string why){try{_=Read(bytes);}catch(InvalidDataException){Need(true,why);return;}throw new Exception(why);}
        Need(input.Length==UefaPrivateTransportReader.ModernWorldSize,"actual compiled C capture size");
        var capture=Read(input);
        Need(capture.Abi==5&&capture.Serial==1,"distinct capture ABI5");
        Need(capture.Bytes.SequenceEqual(input.AsSpan(32,UefaNativeWorld4Image.ByteLength).ToArray()),"exact inner C World4 bytes");
        Need(capture.FullRawBytes.SequenceEqual(input.AsSpan(32+UefaNativeWorld4Image.FullOffset,UefaNativeFullImage.ByteLength).ToArray()),"correct inner Full2 offset32");
        Need(capture.Calendar is null,"initial pending fixture has no invented calendar");
        foreach(int offset in new[]{0,4,8,12,16,20,24,28,32,32+24,32+28,32+20,input.Length-1}){
            var changed=input.ToArray();changed[offset]^=1;Refuse(changed,"reject altered header/financial identity/stale absent calendar offset"+offset);
        }
        bool race=false;try{_=Read(input,true);}catch(InvalidDataException){race=true;}
        Need(race,"changed publication header refuses");
        byte[] Memory(uint at,int count)=>input.AsSpan(checked((int)at),count).ToArray();
        bool legacy=false;try{_=UefaPrivateTransportReader.Read(Memory,0,true);}catch(InvalidDataException){legacy=true;}
        Need(legacy,"legacy required-money reader refuses ABI5 instead of downgrade");
        string json=JsonSerializer.Serialize(new{Status="PASS_ACTUAL_C_CAPTURE_TO_MANAGED_MODERN_READER_NOT_FM",
            Checks=checks,Bytes=input.Length,OuterCaptureAbi=5,InnerWorldAbi=4,ActivatedInGame=false});
        File.WriteAllText(args[1],json);Console.WriteLine(json);return 0;
    }
}
