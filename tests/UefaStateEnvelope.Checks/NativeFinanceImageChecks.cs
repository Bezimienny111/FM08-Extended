using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class NativeFinanceImageChecks
{
    private static readonly Guid Career=Guid.Parse("78d7bda5-308b-43c2-bb3c-e463515277ea");
    private static readonly string Policy=new('a',64);
    private static readonly List<string> Passed=new();
    private static void Check(bool ok,string label){if(!ok)throw new Exception(label);Passed.Add(label);}
    private static void Reject(Action action,string label){try{action();}catch(InvalidDataException){Passed.Add(label);return;}throw new Exception("accepted: "+label);}
    private static void Int(byte[] b,int at,int value)=>BinaryPrimitives.WriteInt32LittleEndian(b.AsSpan(at,4),value);
    public static int Main(string[] args)
    {
        string source=args[0];byte[] B(string name)=>File.ReadAllBytes(Path.Combine(source,name));
        byte[] b0=B("book0.bin"),b12=B("book12.bin"),b36=B("book36.bin"),facts=B("facts600.bin"),quotes=B("cltvquotes288.bin");
        byte[] idsBytes=B("canonical108.bin");
        int[] ids=Enumerable.Range(0,108).Select(i=>BinaryPrimitives.ReadInt32LittleEndian(idsBytes.AsSpan(i*4,4))).ToArray();
        UefaNativeFinanceImage Read(byte[] b,byte[]? f=null,byte[]? q=null)=>UefaNativeFinanceImage.Read(b,f,q,ids,2008,Career,Policy);
        var empty=Read(b0);var ready=Read(b0,facts,quotes);var partial=Read(b12,facts,quotes);var complete=Read(b36,facts,quotes);
        Check(empty.Events==0&&!empty.HasModernClFacts&&!empty.HasFrozenClTvQuotes,"actual empty x86 book accepts explicit not-yet-frozen CLTV context");
        Check(partial.Events==12&&complete.Events==36,"actual returned x86 partial12 and completed36 decode");
        Check(ready.NewCreditsSince(empty)==0&&partial.NewCreditsSince(ready)==12
            &&complete.NewCreditsSince(partial)==24&&complete.NewCreditsSince(complete)==0,
            "freeze then partial12 then24 resume and idempotence exact event deltas");
        Check(complete.BookBytes.SequenceEqual(b36)&&complete.ModernClFactsBytes!.SequenceEqual(facts)
            &&complete.FrozenClTvQuotesBytes!.SequenceEqual(quotes),"exact native packets survive typed decoding");
        var json=complete.ToJson();var restored=UefaNativeFinanceImage.FromJson(json,Career,2008,ids,Policy);
        Check(restored.ToJson().GetRawText()==json.GetRawText()&&restored.NewCreditsSince(partial)==24,
            "deterministic JSON exact packet roundtrip preserves payment delta");
        byte[] mutable=b36.ToArray(),mf=facts.ToArray(),mq=quotes.ToArray();int[] mi=ids.ToArray();
        var immutable=UefaNativeFinanceImage.Read(mutable,mf,mq,mi,2008,Career,Policy);
        mutable[0]=99;mf[0]=99;mq[0]=99;mi[0]=99;
        Check(immutable.ToJson().GetRawText()==json.GetRawText(),"input byte arrays and canonical IDs cannot alias retained state");
        immutable.BookBytes[0]=99;immutable.ModernClFactsBytes![0]=99;immutable.FrozenClTvQuotesBytes![0]=99;immutable.CanonicalTeamUids[0]=99;
        Check(immutable.ToJson().GetRawText()==json.GetRawText(),"output copies cannot mutate retained state");
        byte[] bad=b36[..^1];Reject(()=>Read(bad,facts,quotes),"truncated native book refuses");
        bad=b0.ToArray();Int(bad,0,2);Reject(()=>Read(bad),"unknown native book ABI refuses");
        bad=b0.ToArray();Int(bad,4+107*16,ids[0]);Reject(()=>Read(bad),"last native UID mismatch refuses");
        bad=b0.ToArray();Int(bad,8,8);Reject(()=>Read(bad),"unknown paid flags refuse");
        bad=b0.ToArray();Int(bad,12,1);Reject(()=>Read(bad),"unacknowledged entry amount refuses");
        bad=b0.ToArray();Int(bad,8,1);Int(bad,12,-1);Reject(()=>Read(bad),"negative paid money refuses");
        Int(bad,12,1000000001);Reject(()=>Read(bad),"native money guard upper bound refuses");
        bad=b0.ToArray();Int(bad,4+72*16+4,1);Int(bad,4+72*16+8,1);Reject(()=>Read(bad),"Conference receipts remain disabled");
        bad=b0.ToArray();for(int i=36;i<45;i++){Int(bad,4+i*16+4,2);Int(bad,4+i*16+12,1);}
        Reject(()=>Read(bad),"ninth EL television receipt refuses");
        Reject(()=>Read(b12),"CLTV receipts require retained modern facts and prices");
        Reject(()=>Read(b12,facts),"600-byte facts alone do not prove paid price context");
        Reject(()=>Read(b0,null,quotes),"orphan CLTV quote context refuses");
        byte[] bf=facts.ToArray();Int(bf,4,2);Reject(()=>Read(b0,bf,quotes),"future modern facts ABI refuses");
        bf=facts.ToArray();Int(bf,8,599);Reject(()=>Read(b0,bf,quotes),"modern fact byte size refuses");
        bf=facts.ToArray();Int(bf,12,2);Reject(()=>Read(b0,bf,quotes),"unknown modern financial policy refuses");
        bf=facts.ToArray();Int(bf,16,2007);Reject(()=>Read(b0,bf,quotes),"stale modern fact year refuses");
        bf=facts.ToArray();Int(bf,24+35*16+4,1);Reject(()=>Read(b0,bf,quotes),"unknown last league position refuses");
        Int(bf,24+35*16+4,7);Reject(()=>Read(b0,bf,quotes),"foreign legacy qualification presence flags refuse");
        bf=facts.ToArray();Int(bf,24+35*16+8,5);Reject(()=>Read(b0,bf,quotes),"unknown qualifier round refuses");
        bf=facts.ToArray();Int(bf,24+35*16+12,35);Reject(()=>Read(b0,bf,quotes),"duplicate league position refuses");
        bf=facts.ToArray();Int(bf,24+35*16,ids[34]);Reject(()=>Read(b0,bf,quotes),"canonical modern fact UID/order refuses");
        byte[] bq=quotes.ToArray();Int(bq,35*8,ids[34]);Reject(()=>Read(b0,facts,bq),"last frozen quote UID refuses");
        bq=quotes.ToArray();Int(bq,4,1);Reject(()=>Read(b12,facts,bq),"paid CLTV receipt differs from frozen native-base quote");
        Reject(()=>partial.NewCreditsSince(complete),"paid flags cannot disappear on restore");
        bf=facts.ToArray();Int(bf,24+12,2);Int(bf,24+16+12,1);
        var sameMoneyDifferentFacts=Read(b36,bf,quotes);
        Check(sameMoneyDifferentFacts.BookBytes.SequenceEqual(complete.BookBytes),"negative test changes facts while native money stays identical");
        Reject(()=>sameMoneyDifferentFacts.NewCreditsSince(complete),"immutable facts cannot rewrite even when every quote and receipt is unchanged");
        bq=quotes.ToArray();Int(bq,35*8+4,BinaryPrimitives.ReadInt32LittleEndian(bq.AsSpan(35*8+4,4))+1);
        var changedUnpaidPrice=Read(b12,facts,bq);
        Reject(()=>changedUnpaidPrice.NewCreditsSince(partial),"unpaid CLTV price cannot change during partial resume");
        Reject(()=>empty.NewCreditsSince(ready),"retained facts and prices cannot be removed");
        byte[] entry=b0.ToArray();Int(entry,8,1);Int(entry,12,100);var paidEntry=Read(entry);
        Int(entry,12,101);var changedEntry=Read(entry);Reject(()=>changedEntry.NewCreditsSince(paidEntry),"paid entry native-base amount cannot change");
        var next=UefaNativeFinanceImage.Read(b0,null,null,ids,2009,Career,Policy);
        Reject(()=>next.NewCreditsSince(empty),"new-season reset requires caller-retained prior history, never monotonic bypass");
        var otherCareer=UefaNativeFinanceImage.Read(b0,null,null,ids,2008,Guid.NewGuid(),Policy);
        Reject(()=>otherCareer.NewCreditsSince(empty),"other career cannot reuse financial receipts");
        Reject(()=>UefaNativeFinanceImage.FromJson(json,Guid.NewGuid(),2008,ids,Policy),"JSON career binding refuses");
        Reject(()=>UefaNativeFinanceImage.FromJson(json,Career,2009,ids,Policy),"JSON season binding refuses");
        Reject(()=>UefaNativeFinanceImage.FromJson(json,Career,2008,ids,new string('b',64)),"JSON policy digest binding refuses");
        using(var doc=JsonDocument.Parse(json.GetRawText().Replace("\"Schema\":1","\"Schema\":2")))
            Reject(()=>UefaNativeFinanceImage.FromJson(doc.RootElement,Career,2008,ids,Policy),"future wrapper schema refuses");
        using(var doc=JsonDocument.Parse(json.GetRawText().Replace("\"Schema\":1","\"Schema\":1,\"Schema\":1")))
            Reject(()=>UefaNativeFinanceImage.FromJson(doc.RootElement,Career,2008,ids,Policy),"duplicate JSON identity property refuses");
        Console.WriteLine("PASS "+Passed.Count+" immutable native finance image checks; actual owned x86 packets, no FM");
        if(args.Length>1){using var output=new FileStream(args[1],FileMode.CreateNew);JsonSerializer.Serialize(output,new{Status="PASS",Checks=Passed.Count,Passed,GameTouched=false,NativePackets="actual x86 Finance0/12/36",PriceScope="CL TV only; other batch plans owner-required"});}
        return 0;
    }
}
