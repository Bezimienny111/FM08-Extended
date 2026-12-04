using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;
internal static class SummaryPublicationChecks
{
    private static int checks;
    private static void Need(bool value,string why){++checks;if(!value)throw new InvalidDataException(why);}
    private static void Refuse(Action action,string why){try{action();}catch(InvalidDataException){++checks;return;}throw new Exception(why);}
    public static int Main(string[] args)
    {
        using var manifest=JsonDocument.Parse(File.ReadAllBytes(args[1]));var m=manifest.RootElement;
        var save=UefaCompanionStore.LoadMatchedSave(args[0],UefaPrivateProcessOwner.GameSha256,m.GetProperty("RulesSha256").GetString()!);
        var book=UefaDomainCodec.Decode(save,UefaDomainCodec.ReadStoredWorld(save)).Seeding;
        var access=UefaAccessList.Parse(File.ReadAllText(m.GetProperty("Annual").GetProperty("ReferenceData").GetProperty("Path").GetString()!));
        var source=JsonSerializer.SerializeToUtf8Bytes(book);byte[] memory=new byte[UefaPrivateSummaryPublisher.Size];
        BitConverter.GetBytes(1).CopyTo(memory,0);BitConverter.GetBytes(memory.Length).CopyTo(memory,4);
        const uint baseAddress=4096;int writes=0,holds=0;bool corrupt=false,expired=false;
        byte[] Read(uint a,int count){Need(a>=baseAddress&&a-baseAddress+count<=memory.Length,"bounded display reads");return memory.AsSpan((int)(a-baseAddress),count).ToArray();}
        void Write(uint a,byte[] bytes){Need(a>=baseAddress+8&&a-baseAddress+bytes.Length<=memory.Length,"only display channel writable");
            bytes.CopyTo(memory,(int)(a-baseAddress));++writes;if(corrupt&&a==baseAddress+32)memory[32]^=1;}
        void Held(){++holds;if(expired&&holds==3)throw new InvalidDataException("World load expired");}
        var publisher=new UefaPrivateSummaryPublisher(Read,Write,baseAddress,access,()=>true);
        publisher.Publish(book,2,71,Held);
        var expected=UefaDisplayBundleImage.Encode(book,access);
        Need(BitConverter.ToUInt32(memory,8)==2&&BitConverter.ToUInt32(memory,12)==2&&BitConverter.ToUInt32(memory,16)==71,"first publication identity");
        Need(BitConverter.ToInt32(memory,20)==expected.Length&&BitConverter.ToInt32(memory,24)==1,"payload length and game language");
        Need(memory.AsSpan(32,expected.Length).SequenceEqual(expected)&&writes==4&&holds==3,"complete readback before even-generation commit");
        publisher.Publish(book,3,72,Held);Need(BitConverter.ToUInt32(memory,8)==4&&BitConverter.ToUInt32(memory,12)==3,"next native lifecycle republishes");
        Refuse(()=>publisher.Publish(book,0,72,Held),"zero epoch accepted");
        Need(source.SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(book)),"display publication changed saved seeding");
        Refuse(()=>new UefaPrivateSummaryPublisher(Read,Write,baseAddress,access,()=>true),"second owner adopted populated channel");
        corrupt=true;Refuse(()=>publisher.Publish(book,3,72,Held),"corrupt write acknowledged");
        Need((BitConverter.ToUInt32(memory,8)&1)==1,"failed readback stays unavailable");
        Refuse(()=>publisher.Publish(book,3,72,Held),"failed channel silently overwritten");
        Array.Clear(memory);BitConverter.GetBytes(1).CopyTo(memory,0);BitConverter.GetBytes(memory.Length).CopyTo(memory,4);
        corrupt=false;expired=true;holds=0;publisher=new(Read,Write,baseAddress,access,()=>false);
        Refuse(()=>publisher.Publish(book,4,73,Held),"expired held world committed");
        Need(BitConverter.ToUInt32(memory,8)==1,"expired owner leaves pending generation unavailable");
        Console.WriteLine($"PASS {checks} managed summary publication checks; no game writes/calls");return 0;
    }
}
