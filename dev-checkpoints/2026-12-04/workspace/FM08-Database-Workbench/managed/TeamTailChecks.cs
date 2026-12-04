using System;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Text;
using System.Text.Json;
using System.Security.Cryptography;
using System.Buffers.Binary;

internal static class TeamTailChecks
{
    static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
    sealed class Cursor {
        internal readonly byte[] Data;internal int At;internal Cursor(byte[] b,int at=0){Data=b;At=at;}
        internal byte[] Bytes(int n){if(n<0||At<0||n>Data.Length-At)throw new InvalidDataException("tail field outside bounded source");var b=Data.AsSpan(At,n).ToArray();At+=n;return b;}
        internal int Int()=>BinaryPrimitives.ReadInt32LittleEndian(Bytes(4));
        internal byte Byte()=>Bytes(1)[0];
        internal ushort Short()=>BinaryPrimitives.ReadUInt16LittleEndian(Bytes(2));
        internal string Text(){int n=Int();if(n<0||n>8192)throw new InvalidDataException("tail text length bound");string s=new UnicodeEncoding(false,false,true).GetString(Bytes(checked(n*2)));if(n!=0&&Short()!=0)throw new InvalidDataException("tail text terminator");return s;}
    }
    static void Text(BinaryWriter writer,string s){writer.Write(s.Length);writer.Write(new UnicodeEncoding(false,false,true).GetBytes(s));if(s.Length!=0)writer.Write((ushort)0);}
    static int Main(string[] args){try{
        if(args.Length!=3)throw new ArgumentException("source-input,python-projection,new-result");
        using var input=JsonDocument.Parse(File.ReadAllBytes(args[0]));var p=input.RootElement;
        using var projection=JsonDocument.Parse(File.ReadAllBytes(args[1]));var rows=projection.RootElement.GetProperty("rows").EnumerateArray().ToDictionary(r=>r.GetProperty("TeamUid").GetInt32());
        string source=p.GetProperty("Source").GetString()!;int checks=0;
        void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);checks++;}
        byte[] Load(string name){byte[] raw=File.ReadAllBytes(Path.Combine(source,name));Need(Hash(raw)==p.GetProperty("SourceFiles").GetProperty(name).GetProperty("sha256").GetString(),"native source file changed");
            Need(raw.Length>=9&&raw.AsSpan(0,9).SequenceEqual(Convert.FromHexString("02017461642e770400")),"wrong native DAT header");using var data=new MemoryStream(raw,9,raw.Length-9);using var zip=new ZLibStream(data,CompressionMode.Decompress);using var expanded=new MemoryStream();
            byte[] buffer=new byte[65536];int n;while((n=zip.Read(buffer))!=0){if(expanded.Length+n>512L*1024*1024)throw new InvalidDataException("native expansion exceeds512MiB bound");expanded.Write(buffer,0,n);}return expanded.ToArray();}
        byte[] client=Load("client_db.dat"),server=Load("server_db.dat");
        var familySource=p.GetProperty("FamilyTable");var expectedFamilies=familySource.GetProperty("Rows").EnumerateArray().ToArray();
        var cc=new Cursor(client,familySource.GetProperty("CountOffset").GetInt32());Need(cc.Int()==expectedFamilies.Length,"typed CLIENT FAMILY count");var familyUids=new int[expectedFamilies.Length];
        foreach(var e in expectedFamilies){int index=e.GetProperty("index").GetInt32();Need(cc.At==e.GetProperty("start").GetInt32()&&cc.Byte()==0,"typed FAMILY prefix/start");
            int country=cc.Int();cc.Byte();cc.Text();cc.Byte();cc.Text();cc.Bytes(2);cc.Short();cc.Bytes(7);cc.Text();cc.Text();cc.Bytes(cc.Byte()*11);
            int observedIndex=cc.Int(),uid=cc.Int();Need(observedIndex==index&&uid==e.GetProperty("uid").GetInt32()&&country==e.GetProperty("country_index").GetInt32()&&cc.At==e.GetProperty("end").GetInt32(),"typed FAMILY index/UID/country/footer");familyUids[index]=uid;
        }
        var nativeRows=p.GetProperty("NativeTeams").EnumerateArray().ToArray();Need(nativeRows.Length==rows.Count,"TEAM inventory differs");int custom=0,legacyDiff=0;
        foreach(var t in nativeRows){int start=t.GetProperty("RecordStart").GetInt32(),end=t.GetProperty("RecordFooter").GetInt32(),uid=t.GetProperty("TeamUID").GetInt32(),index=t.GetProperty("TeamIndex").GetInt32();var expected=rows[uid];
            Need(start>=8&&end<=server.Length-8&&server[start]==10&&BinaryPrimitives.ReadInt32LittleEndian(server.AsSpan(start-8))==index-1
                &&BinaryPrimitives.ReadInt32LittleEndian(server.AsSpan(end))==index&&BinaryPrimitives.ReadInt32LittleEndian(server.AsSpan(end+4))==uid,"TEAM tag/footer source binding");
            int rosterAt=start+63+server[start+62]*4;int roster=BinaryPrimitives.ReadUInt16LittleEndian(server.AsSpan(rosterAt));Need(roster==t.GetProperty("RosterCount").GetInt32(),"source roster extent");int tailAt=rosterAt+2+roster*4;
            var c=new Cursor(server.AsSpan(tailAt,end-tailAt).ToArray());int refsCount=c.Byte();byte[] refs=c.Bytes(refsCount*4),prefix=c.Bytes(21);byte kind=c.Byte();byte[] flags=c.Bytes(3);int familyAt=c.At,family=c.Int();
            string full=c.Text();byte fullFlag=c.Byte();string shortName=c.Text();byte shortFlag=c.Byte();
            Need(c.At==c.Data.Length&&flags[0]==0&&flags[1]==0&&family>=0&&family<familyUids.Length,"unparsed/unsupported tail or invalid FAMILY");
            using var encoded=new MemoryStream();using(var w=new BinaryWriter(encoded,Encoding.Unicode,true)){w.Write((byte)refsCount);w.Write(refs);w.Write(prefix);w.Write(kind);w.Write(flags);w.Write(family);Text(w,full);w.Write(fullFlag);Text(w,shortName);w.Write(shortFlag);}
            Need(encoded.ToArray().SequenceEqual(c.Data),"whole source tail inverse differs");
            var proof=expected.GetProperty("TailProof");Need(expected.GetProperty("FamilyIndex").GetInt32()==family&&expected.GetProperty("ClubUid").GetInt32()==familyUids[family]
                &&expected.GetProperty("StoredTeamKind").GetInt32()==kind&&expected.GetProperty("FullNameOverride").GetString()==full&&expected.GetProperty("ShortNameOverride").GetString()==shortName
                &&proof.GetProperty("TailStart").GetInt32()==tailAt&&proof.GetProperty("FamilyFieldOffset").GetInt32()==tailAt+familyAt&&proof.GetProperty("TailSha256").GetString()==Hash(c.Data),"Python structured tail projection disagrees");
            Need(expected.GetProperty("NativeTeamType").ValueKind==JsonValueKind.Null&&expected.GetProperty("UefaSeniorFirstEligible").ValueKind==JsonValueKind.Null
                &&expected.GetProperty("ClubFirstTeamUid").ValueKind==JsonValueKind.Null,"persisted kind must not invent runtime/first-team eligibility");
            if(full.Length!=0||shortName.Length!=0)custom++;if(family!=t.GetProperty("FamilyIndexCandidate").GetInt32())legacyDiff++;
        }
        Need(Hash(File.ReadAllBytes(Path.Combine(source,"server_db.dat")))==p.GetProperty("SourceFiles").GetProperty("server_db.dat").GetProperty("sha256").GetString(),"source changed during verification");
        string result=JsonSerializer.Serialize(new{Status="PASS_COMPLETE_TEAM_TAIL_AND_TYPED_FAMILY_NATIVE_READBACK_NOT_RUNTIME_TYPE_PROOF",Checks=checks,
            TeamRows=rows.Count,FamilyRows=familyUids.Length,CustomNamedTeamRows=custom,LegacyFamilyDisagreements=legacyDiff,
            SourceInputSha256=Hash(File.ReadAllBytes(args[0])),ProjectionSha256=Hash(File.ReadAllBytes(args[1])),DatabaseWrites=0,GameAccessed=false});
        using(var stream=new FileStream(args[2],FileMode.CreateNew))stream.Write(Encoding.UTF8.GetBytes(result));Console.WriteLine(result);return 0;
    }catch(Exception error){Console.Error.WriteLine(error.GetBaseException());return 1;}}
}
