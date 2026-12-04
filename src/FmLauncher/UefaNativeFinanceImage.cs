using System;
using System.Buffers.Binary;
using System.Diagnostics.CodeAnalysis;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;

namespace FmLauncher;

// Immutable financial season VALUE. CareerId is the retained career identity,
// never a process/runtime epoch. No IO/hooks, no implicit full/load ABI change.
// Amounts are native base-currency integers; no assertion that they are GBP.
internal sealed class UefaNativeFinanceImage
{
    internal const int Schema=1, Policy=1, BookLength=1732, FactLength=600, QuoteLength=288;
    private readonly byte[] book;
    private readonly byte[]? facts, quotes;
    private readonly int[] uids;
    internal Guid CareerId { get; }
    internal int Season { get; }
    internal string PolicySha256 { get; }
    internal int Events { get; }
    internal byte[] BookBytes=>book.ToArray();
    internal byte[]? ModernClFactsBytes=>facts?.ToArray();
    internal byte[]? FrozenClTvQuotesBytes=>quotes?.ToArray();
    internal int[] CanonicalTeamUids=>uids.ToArray();
    internal bool HasModernClFacts=>facts is not null;
    internal bool HasFrozenClTvQuotes=>quotes is not null;

    private UefaNativeFinanceImage(byte[] b,byte[]? f,byte[]? q,int[] ids,int season,
        Guid career,string policyHash,int events)
    {book=b;facts=f;quotes=q;uids=ids;Season=season;CareerId=career;PolicySha256=policyHash;Events=events;}

    private static void Need([DoesNotReturnIf(false)] bool value,string reason)
    {if(!value)throw new InvalidDataException("UEFA native finance: "+reason);}
    private static int I(byte[] b,int at)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(at,4));
    private static uint U(byte[] b,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(at,4));
    private static bool Money(int amount)=>amount is >0 and <=1000000000;
    private static bool Equal(byte[]? a,byte[]? b)=>a is null?b is null:b is not null&&a.SequenceEqual(b);

    // Modern facts may be absent before completed LP results. Frozen quotes may
    // be absent before pricing. Both must exist before the first CL TV receipt.
    // The quote packet is36 little-endian(uid,amount_base) pairs, canonical CL
    // order, exactly the native Finance quote output. This freezes CLTV prices
    // despite later FX/nation-field changes;600 facts alone do not freeze them.
    internal static UefaNativeFinanceImage Read(byte[] nativeBook,byte[]? modernClFacts,
        byte[]? frozenClTvQuotes,int[] canonical108,int season,Guid careerId,string policySha256)
    {
        Need(careerId!=Guid.Empty,"career identity");
        Need(policySha256 is {Length:64}&&policySha256.All(Uri.IsHexDigit),"policy digest");
        int events=ValidateNative(nativeBook,modernClFacts,frozenClTvQuotes,canonical108,season);
        return new(nativeBook.ToArray(),modernClFacts?.ToArray(),frozenClTvQuotes?.ToArray(),
            canonical108.ToArray(),season,careerId,policySha256.ToLowerInvariant(),events);
    }

    // Native packet validation has no fabricated career/ISO currency identity.
    // The required World checkpoint supplies world binding; the outer envelope
    // supplies the real CareerId and rules digest during save/load validation.
    internal static int ValidateNative(byte[] nativeBook,byte[]? modernClFacts,
        byte[]? frozenClTvQuotes,int[] canonical108,int season)
    {
        Need(nativeBook is not null&&nativeBook.Length==BookLength,"book length");
        Need(canonical108 is {Length:108}&&canonical108.All(id=>id>0)
            &&canonical108.Distinct().Count()==108,"canonical108 identity/collision");
        Need(season is >=1900 and <=2200,"season");
        byte[] b=nativeBook.ToArray();byte[]? f=modernClFacts?.ToArray(),q=frozenClTvQuotes?.ToArray();
        int[] ids=canonical108.ToArray();
        Need(U(b,0)==1,"book ABI");
        int events=0,elTv=0,clTv=0;
        for(int i=0;i<108;i++){
            int at=4+i*16;uint paid=U(b,at+4);int entry=I(b,at+8),tv=I(b,at+12);
            Need(I(b,at)==ids[i]&&paid<=3,"book UID/flags");
            Need((paid&1)!=0?Money(entry):entry==0,"entry amount/presence");
            Need((paid&2)!=0?Money(tv):tv==0,"TV amount/presence");
            Need(i<72||paid==0,"Conference remains disabled");
            if((paid&1)!=0)events++;
            if((paid&2)!=0){events++;if(i<36)clTv++;else if(i<72)elTv++;}
        }
        Need(elTv<=8&&events<=116,"EL subset/whole-season event scope");
        if(f is not null){
            Need(f.Length==FactLength&&U(f,0)==0x4D545631&&U(f,4)==1
                &&U(f,8)==FactLength&&U(f,12)==Policy&&I(f,16)==season&&U(f,20)==36,
                "modern facts magic/ABI/size/policy/season/count");
            var positions=new bool[37];
            for(int i=0;i<36;i++){
                int at=24+i*16,round=I(f,at+8),position=I(f,at+12);
                Need(I(f,at)==ids[i]&&U(f,at+4)==3&&round is >=0 and <=4
                    &&position is >=1 and <=36&&!positions[position],"modern facts UID/known/round/position");
                positions[position]=true;
            }
        }
        if(q is not null){
            Need(f is not null&&q.Length==QuoteLength,"frozen CLTV quotes require exact modern facts");
            for(int i=0;i<36;i++){
                Need(I(q,i*8)==ids[i]&&Money(I(q,i*8+4)),"frozen CLTV quote UID/amount");
                if((U(b,4+i*16+4)&2)!=0)
                    Need(I(q,i*8+4)==I(b,4+i*16+12),"CLTV paid receipt differs from retained price");
            }
        }
        Need(clTv==0||(f is not null&&q is not null),"CLTV receipt missing retained facts/prices");
        return events;
    }

    // Exactly newly RETURNED native credits, including an interrupted batch.
    // A new season is NEVER a monotonic transition. Caller must durably retain
    // the complete previous-year history before creating/resetting a new book.
    internal int NewCreditsSince(UefaNativeFinanceImage previous)
    {
        Need(previous is not null&&previous.CareerId==CareerId&&previous.Season==Season
            &&previous.PolicySha256==PolicySha256&&previous.uids.SequenceEqual(uids),"transition identity/policy/season reset");
        Need(previous.facts is null||Equal(previous.facts,facts),"frozen modern fact rewrite/removal");
        Need(previous.quotes is null||Equal(previous.quotes,quotes),"frozen CLTV price rewrite/removal");
        int added=0;
        for(int i=0;i<108;i++){
            int at=4+i*16;uint old=U(previous.book,at+4),now=U(book,at+4);
            Need((old&now)==old,"paid receipt removed");
            if((old&1)!=0)Need(I(previous.book,at+8)==I(book,at+8),"paid entry amount changed");
            if((old&2)!=0)Need(I(previous.book,at+12)==I(book,at+12),"paid TV amount changed");
            if((old&1)==0&&(now&1)!=0)added++;
            if((old&2)==0&&(now&2)!=0)added++;
        }
        Need(Events-previous.Events==added,"event delta mismatch");
        return added;
    }

    // Standalone value for Accounting.Optional.NativeFinanceSeasons. The outer
    // authenticated .uefa envelope supplies executable/rules/revision identity.
    // Scope: this book covers CL/EL receipts; only CL TV prices are frozen here.
    // Entry CL/EL and EL TV batch prices/subsets still require owning host's
    // immutable pre-payment plan. Do not treat this as their complete context.
    internal JsonElement ToJson()
    {
        using var stream=new MemoryStream();
        using(var writer=new Utf8JsonWriter(stream)){
            writer.WriteStartObject();writer.WriteNumber("Schema",Schema);writer.WriteNumber("Policy",Policy);
            writer.WriteString("CareerId",CareerId.ToString("D"));writer.WriteNumber("Season",Season);
            writer.WriteString("PolicySha256",PolicySha256);
            writer.WriteStartArray("CanonicalTeamUids");foreach(int id in uids)writer.WriteNumberValue(id);writer.WriteEndArray();
            writer.WriteBase64String("Book",book);
            if(facts is null)writer.WriteNull("ModernClFacts");else writer.WriteBase64String("ModernClFacts",facts);
            if(quotes is null)writer.WriteNull("FrozenClTvQuotes");else writer.WriteBase64String("FrozenClTvQuotes",quotes);
            writer.WriteEndObject();
        }
        using var document=JsonDocument.Parse(stream.ToArray());return document.RootElement.Clone();
    }

    internal static UefaNativeFinanceImage FromJson(JsonElement value,Guid expectedCareer,int expectedSeason,
        int[] expectedCanonical108,string expectedPolicySha256)
    {
        try{
            Need(value.ValueKind==JsonValueKind.Object,"JSON object");
            string[] names={"Schema","Policy","CareerId","Season","PolicySha256","CanonicalTeamUids","Book","ModernClFacts","FrozenClTvQuotes"};
            var properties=value.EnumerateObject().ToArray();
            Need(properties.Length==names.Length&&properties.Select(p=>p.Name).Distinct().Count()==names.Length
                &&properties.All(p=>names.Contains(p.Name)),"JSON fields/duplicates");
            Need(value.GetProperty("Schema").GetInt32()==Schema&&value.GetProperty("Policy").GetInt32()==Policy,
                "JSON schema/policy");
            Guid career=value.GetProperty("CareerId").GetGuid();int season=value.GetProperty("Season").GetInt32();
            string? policy=value.GetProperty("PolicySha256").GetString();
            var uidValues=value.GetProperty("CanonicalTeamUids");
            Need(uidValues.ValueKind==JsonValueKind.Array&&uidValues.GetArrayLength()==108,"JSON canonical count");
            int[] ids=uidValues.EnumerateArray().Select(e=>e.GetInt32()).ToArray();
            Need(career==expectedCareer&&season==expectedSeason&&ids.SequenceEqual(expectedCanonical108)
                &&string.Equals(policy,expectedPolicySha256,StringComparison.OrdinalIgnoreCase),"JSON expected identity/policy");
            byte[]? Packet(string name,int length,bool optional){
                var body=value.GetProperty(name);if(optional&&body.ValueKind==JsonValueKind.Null)return null;
                Need(body.ValueKind==JsonValueKind.String&&body.GetString()!.Length==((length+2)/3)*4,"JSON packet encoded length");
                return body.GetBytesFromBase64();
            }
            return Read(Packet("Book",BookLength,false)!,Packet("ModernClFacts",FactLength,true),Packet("FrozenClTvQuotes",QuoteLength,true),
                ids,season,career,policy!);
        }catch(Exception error)when(error is InvalidOperationException or FormatException or OverflowException or ArgumentException){
            throw new InvalidDataException("UEFA native finance: malformed JSON value",error);
        }
    }
}
