using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;

namespace FmLauncher;

// Pure bounded reads through an owner-supplied callback. No process handles,
// native calls, initialization, files, RNG or writes. Owner must hold the annual
// boundary and compare its authenticated epoch/token/source before AND after.
// Local date/list comparisons below are additional guards, not a world receipt.
internal sealed class UefaAnnualNativeInputReader
{
    private const uint Database=0x01B1ECD0,DateAddress=0x01B1EE14;
    private const uint ImageStart=0x00400000,ImageEnd=0x01C04000;
    private static readonly byte[] Item=Convert.FromHexString("8b44240485c07c0e3b41087d098b49048b0481c20400");
    private static readonly byte[] ShortItem=Convert.FromHexString("668b4424046685c07c12663b41087d0c8b49040fbfc08b0481c20400");
    private static readonly byte[] ByteItem=Convert.FromHexString("8a44240484c07c113a41087d0c8b49040fbec08b0481c20400");
    private static readonly byte[] FloatItem=Convert.FromHexString("8a4424043a4108730c8b49040fb6c0d90481c20400");
    private static readonly byte[] RingItem=Convert.FromHexString("8a54240484d27c223a51087d1d0fbe410c0fbed203c283f8057c0383e8058b49040fbec08b0481c20400");
    private readonly Func<uint,int,byte[]> read;
    private int reads;
    private long bytes;
    private readonly Dictionary<uint,string[]> classCache=new();
    private sealed record Head(uint Address,uint Vtable,uint Data,int Count,int? Capacity,uint? Container=null);
    private sealed record Vector(uint[] Items,Head Header);
    private sealed record Comp(int Uid,uint Address,uint Nation,int? Kind,Dictionary<string,object?> Json);
    private sealed record Rank(int Uid,uint Nation,Dictionary<string,object?> Json);
    private static Dictionary<string,object?> D(params (string Key,object? Value)[] fields)=>fields.ToDictionary(f=>f.Key,f=>f.Value);

    private UefaAnnualNativeInputReader(Func<uint,int,byte[]> read)=>this.read=read;

    internal static byte[] ReadJson(Func<uint,int,byte[]> read,int trustedPid,uint trustedPackedDate,string trustedExecutableSha256)
    {
        ArgumentNullException.ThrowIfNull(read);
        Need(trustedPid>0&&string.Equals(trustedExecutableSha256,UefaAnnualInputSnapshot.ExecutableSha256,StringComparison.OrdinalIgnoreCase),"Trusted owner PID and pinned executable identity required");
        int year=(int)(trustedPackedDate>>16),day=(int)(trustedPackedDate&65535);
        Need(year is >=1900 and <=2200&&day<(DateTime.IsLeapYear(year)?366:365),"Invalid trusted native date");
        try{return new UefaAnnualNativeInputReader(read).Capture(trustedPid,trustedPackedDate);}
        catch(OverflowException ex){throw new InvalidDataException("Native annual input arithmetic overflow",ex);}
    }

    internal static UefaAnnualInputSnapshot ReadSnapshot(Func<uint,int,byte[]> read,byte[] reviewedRegistry,int trustedPid,
        uint trustedPackedDate,string trustedExecutableSha256,string registrySha256=UefaAnnualInputSnapshot.ReviewedRegistrySha256)
        =>UefaAnnualInputSnapshot.Read(ReadJson(read,trustedPid,trustedPackedDate,trustedExecutableSha256),reviewedRegistry,trustedPid,trustedPackedDate,registrySha256);

    // Passive, bounded observation of ONLY the known main domestic leagues.
    // No full world/coefficient scan per day. The owner binds the baseline to
    // the loaded session and checks date/world/epoch again before publication.
    internal static UefaDomesticTableRetention.Observation[] ReadCompletedTables(Func<uint,int,byte[]> read,
        UefaAnnualInputSnapshot basis,uint packedDate,IReadOnlySet<(int Competition,int Season)> retained)
    {
        var r=new UefaAnnualNativeInputReader(read);Need(r.U(DateAddress)==packedDate,"Domestic observation date changed");
        var leagues=basis.Roles.Where(x=>x.LeagueUid is not null).ToDictionary(x=>x.LeagueUid!.Value,x=>x.NationUid);
        var targets=basis.Competitions.Where(c=>c.Actual&&c.Kind==0&&leagues.ContainsKey(c.Uid)).ToArray();
        Need(targets.Length<=53,"Too many main-league probes");
        var comps=r.Container(0x14,10000);var canonicalComps=comps.Items.ToHashSet();
        Vector? teams=null;HashSet<uint>? canonicalTeams=null;var result=new List<UefaDomesticTableRetention.Observation>();
        foreach(var c in targets){
            Need(canonicalComps.Contains(c.Pointer)&&r.U(Add(c.Pointer,0x14))==(uint)c.Uid,"Domestic COMP identity changed; refresh held source");
            byte[] tail=r.R(Add(c.Pointer,0xD8),0x12);int season=H(tail,0),complete=tail[12],kind=tail[17];
            if(kind!=0||complete!=1||season is <1900 or >2200||retained.Contains((c.Uid,season)))continue;
            byte[] raw=r.R(c.Pointer,0x140);uint vt=U(raw,0),stats=U(raw,0xE0);
            Need(r.ClassBases(vt).Contains(".?AVACTUAL_COMP@@")&&r.ImageU(Add(vt,0x308))==0x00D7FFC0,"Unsupported completed domestic table class/getter");
            Need(U(raw,0x64)==c.NationPointer&&c.NationUid==leagues[c.Uid]&&stats>=0x10000
                &&r.U(stats)==0x015F040C&&r.U(Add(stats,8))==c.Pointer&&r.U(Add(stats,0x2C))==0x015F0310,"Domestic table type/ownership changed");
            teams??=r.Container(0x68,100000);canonicalTeams??=teams.Items.ToHashSet();
            var rows=r.List(Add(stats,0x2C),128,2);Need(rows.Items.Length is >=2 and <=128,"Incomplete domestic table");
            var values=new List<UefaAnnualInputSnapshot.TableRow>();var witnesses=new List<(uint Pointer,byte[] Bytes)>();
            var firstTeams=basis.Clubs.ToDictionary(x=>x.TeamUid);
            foreach(uint row in rows.Items){
                byte[] bytes=r.R(row,0x1B);uint team=U(bytes,0);Need(canonicalTeams.Contains(team),"Noncanonical domestic TEAM");
                int uid=Uid(r.U(Add(team,0x14))),key=(sbyte)bytes[0x1A];
                Need(key>=0,"Invalid completed qualification position");
                var value=new UefaAnnualInputSnapshot.TableRow(uid,key);
                if(!firstTeams.ContainsKey(uid)){
                    byte[] prefix=r.R(team,0x74);int type=checked((int)U(prefix,0x3C));
                    Need(U(prefix,0x14)==uid&&type is >=1 and <=255,"Missing first-team entry is not a verified nonqualifying TEAM");
                    witnesses.Add((team,prefix));
                }
                else Need(firstTeams[uid].TeamPointer==team,"Completed first-team UID/pointer changed");
                values.Add(value);witnesses.Add((row,bytes));
            }
            Need(values.Select(v=>v.TeamUid).Distinct().Count()==values.Count
                &&values.Select(v=>v.QualificationKey).Distinct().Count()==values.Count,"Nonunique completed domestic ranking");
            Need(raw.SequenceEqual(r.R(c.Pointer,0x140))&&rows.Header==r.List(Add(stats,0x2C),128,2).Header
                &&witnesses.All(w=>w.Bytes.SequenceEqual(r.R(w.Pointer,0x1B))),"Domestic table changed while reading");
            string proof=Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(JsonSerializer.SerializeToUtf8Bytes(new{
                basis.Pid,basis.SnapshotSha256,PackedDate=packedDate,c.Uid,Season=season,Raw=raw,Rows=witnesses.Select(w=>new{w.Pointer,w.Bytes}).ToArray()}))).ToLowerInvariant();
            // Native keys order the rows and may have gaps. The saved archive uses dense positions.
            var ordered=values.OrderBy(v=>v.QualificationKey).Select((row,index)=>row with{QualificationKey=index}).ToArray();
            result.Add(new(c.Uid,leagues[c.Uid],season,packedDate,ordered,proof));
        }
        Need(r.U(DateAddress)==packedDate&&comps.Header==r.Container(0x14,10000).Header
            &&(teams is null||teams.Header==r.Container(0x68,100000).Header),"Domestic observation world/date changed");
        return result.ToArray();
    }

    private byte[] R(uint address,int size)
    {
        Need(address>=0x10000&&size is >0 and <=4_000_000&&(ulong)address+(uint)size<=0x1_0000_0000UL,"Invalid bounded native read");
        Need(++reads<=2_000_000&&(bytes+=size)<=512_000_000,"Native annual read budget exceeded");
        byte[] value=read(address,size);
        Need(value is not null&&value.Length==size,"Native reader returned a short/null buffer");
        return value!.ToArray(); // Callback-owned buffers cannot mutate earlier observations.
    }
    private static uint Add(uint p,int n)=>checked(p+(uint)n);
    private uint U(uint p)=>U(R(p,4),0);
    private static uint U(byte[] b,int n)=>BinaryPrimitives.ReadUInt32LittleEndian(b.AsSpan(n,4));
    private static int I(byte[] b,int n)=>BinaryPrimitives.ReadInt32LittleEndian(b.AsSpan(n,4));
    private static int H(byte[] b,int n)=>BinaryPrimitives.ReadUInt16LittleEndian(b.AsSpan(n,2));
    private static int S(byte[] b,int n)=>BinaryPrimitives.ReadInt16LittleEndian(b.AsSpan(n,2));
    private static double F(byte[] b,int n)
    {
        float value=BitConverter.Int32BitsToSingle(I(b,n));
        Need(float.IsFinite(value)&&value>=0,"Invalid native coefficient FLOAT");return value;
    }
    private static int Uid(uint value){Need(value is >0 and <=int.MaxValue,"Invalid canonical UID");return (int)value;}
    private static string Hex(byte[] b)=>Convert.ToHexString(b).ToLowerInvariant();
    private byte[] Image(uint p,int n){Need(p>=ImageStart&&(ulong)p+(uint)n<=ImageEnd,"Native image reference outside pinned image");return R(p,n);}
    private uint ImageU(uint p)=>U(Image(p,4),0);
    private void Prefix(uint p,byte[] prefix)=>Need(Image(p,prefix.Length).SequenceEqual(prefix),"Unsupported native getter/code prefix");
    private Vector List(uint address,int bound,int width=4,byte[]? initialHead=null)
    {
        byte[] raw=initialHead??R(address,16);uint vt=U(raw,0),data=U(raw,4);
        int count=width==1?(sbyte)raw[8]:width==2?S(raw,8):I(raw,8);
        int capacity=width==1?count:width==2?S(raw,12):I(raw,12);
        Need(count>=0&&count<=capacity&&capacity<=bound,"Native pointer-list count/capacity outside bounds");
        Prefix(ImageU(Add(vt,0x2C)),width==1?ByteItem:width==2?ShortItem:Item);
        byte[] contents=count==0?Array.Empty<byte>():R(data,checked(count*4));
        uint[] items=Enumerable.Range(0,count).Select(i=>U(contents,i*4)).ToArray();
        Need(items.All(p=>p>=0x10000)&&items.Distinct().Count()==count,"Null/duplicate native pointer-list entry");
        return new(items,new(address,vt,data,count,width==1?null:capacity));
    }
    private Vector Container(int offset,int bound)
    {
        uint container=U(Add(Database,offset));Vector list=List(U(Add(container,4)),bound);
        return list with{Header=list.Header with{Container=container}};
    }
    private string[] ClassBases(uint vt)
    {
        if(classCache.TryGetValue(vt,out var cached))return cached;
        Need(vt>ImageStart,"Invalid COMP vtable");uint locator=ImageU(vt-4);
        Need(ImageU(locator)==0,"Unsupported RTTI locator");uint hierarchy=ImageU(Add(locator,0x10));
        Need(ImageU(hierarchy)==0,"Unsupported RTTI hierarchy");uint count=ImageU(Add(hierarchy,8)),array=ImageU(Add(hierarchy,12));
        Need(count is >=1 and <=64,"RTTI base count outside bounds");var names=new List<string>();
        for(int n=0;n<count;n++) {
            uint descriptor=ImageU(Add(array,n*4)),type=ImageU(descriptor);byte[] raw=Image(Add(type,8),160);
            int end=Array.IndexOf(raw,(byte)0);Need(end>=0&&raw.Take(end).All(b=>b<128),"Invalid RTTI type name");
            names.Add(Encoding.ASCII.GetString(raw,0,end));
        }
        return classCache[vt]=names.ToArray();
    }
    private Dictionary<string,object?> Coefficient(uint club,uint block)
    {
        if(block==0)return D(("Status","MISSING_EXISTING_BLOCK_NO_CREATION"));
        byte[] raw=R(block,0x1C);uint vt=U(raw,4),data=U(raw,8);int count=(sbyte)raw[12],head=(sbyte)raw[16];
        Need(vt==0x01599454&&count is >=0 and <=5&&head is >=0 and <5,"Unsupported coefficient ring header");
        uint getter=ImageU(Add(vt,0x2C));Need(getter==0x00C69760,"Unsupported coefficient ring getter");Prefix(getter,RingItem);
        var values=new List<int>();for(int i=0;i<count;i++){int v=I(R(U(Add(data,((head+i)%5)*4)),4),0);Need(v>=0,"Negative coefficient history");values.Add(v);}
        double points=F(raw,0);int milli=I(raw,20);Need(milli>=0,"Negative stored coefficient");
        Need(raw.SequenceEqual(R(block,0x1C))&&block==U(Add(club,0x1B4)),"Coefficient changed while reading");
        int mu=checked((int)((float)points*10.0f));long scaled=checked((long)(points*1000.0));
        return D(("Status","EXISTING_NATIVE_SOURCE_READ"),("Block",block),("Raw",Hex(raw)),("Getter",getter),("HistoryVtable",vt),
            ("HistoryCount",count),("HistoryHead",head),("SeasonEntriesOldestFirstMilli",values),("RecentSeasonMilli",values.AsEnumerable().Reverse().ToArray()),
            ("NativeCoefficientPoints",points),("NativeCoefficientMilli",milli),("MuScoreTenths",mu),("ScaledFloatTruncated",scaled),("ScaledMatchesStored",scaled==milli));
    }
    private (Dictionary<string,object?> Json,List<Rank> Ranking) Seeding()
    {
        Vector manager=List(0x01B1FABC,127,1);var candidates=new List<uint>();
        foreach(uint wrapper in manager.Items)if(R(Add(wrapper,0x2D),1)[0]==5) {
            uint states=U(Add(wrapper,0x28));if(states!=0){uint seed=U(Add(states,0x60));if(seed!=0&&U(seed)==0x0160E5E4)candidates.Add(seed);}
        }
        Need(candidates.Count==1,"No unique existing EUR_SEEDING; creation forbidden");uint address=candidates[0];
        Need(U(Add(address,0x54))==0x0160E568,"Unsupported EURO_NATION list type");Vector rows=List(Add(address,0x54),64,2);
        Need(rows.Items.Length==53,"Expected exactly53 ranked UEFA associations");var ranks=new List<Rank>();
        foreach(uint row in rows.Items) {
            byte[] raw=R(row,0x2C);uint nation=U(raw,0);int uid=Uid(U(Add(nation,0x14)));
            double coefficient=F(raw,0x10),previous=F(raw,0x1C);byte[] history=R(Add(nation,0x1BC),16);
            uint vt=U(history,0),data=U(history,4);int count=history[8];
            Need(vt==0x015A9FB4&&count<=32,"Unsupported NATION float history header");Prefix(ImageU(Add(vt,0x2C)),FloatItem);
            byte[] values=count==0?Array.Empty<byte>():R(data,count*4);double[] floats=Enumerable.Range(0,count).Select(i=>F(values,i*4)).ToArray();
            ranks.Add(new(uid,nation,D(("Rank",ranks.Count+1),("NationUid",uid),("NationPointer",nation),("RowPointer",row),
                ("Coefficient",coefficient),("PreviousRowCoefficient",previous),("RowBytes",Hex(raw)),("HistoryVtable",vt),("History",floats),
                ("CurrentPointsHalfUnits",S(raw,0x14)),("CurrentClubCount",raw[0x16]))));
        }
        Need(ranks.Select(r=>r.Uid).Distinct().Count()==53&&ranks.Select(r=>r.Nation).Distinct().Count()==53,"Duplicate association identity");
        Need(!ranks.Zip(ranks.Skip(1)).Any(p=>(double)p.First.Json["Coefficient"]!<(double)p.Second.Json["Coefficient"]!),"Native ranking not descending");
        Need(rows.Header==List(Add(address,0x54),64,2).Header&&manager.Header==List(0x01B1FABC,127,1).Header,"Seeding list changed while reading");
        return(D(("Address",address),("CachePointer",U(0x01B202E0)),("HeaderBytes",Hex(R(address,0xA0))),
            ("RowsHeader",rows.Header),("ManagerHeader",manager.Header),("Ranking",ranks.Select(r=>r.Json).ToArray()),
            ("CurrentPointsMeaning","STATIC_E20E20_divides_half_units_by_2_times_club_count; modern_scoring_not_yet_connected")),ranks);
    }
    private List<Dictionary<string,object?>> Clubs(uint[] teams,Dictionary<uint,int> compUids,Dictionary<uint,byte[]> teamPrefixes)
    {
        var rows=new List<Dictionary<string,object?>>();var seen=new HashSet<int>();
        foreach(uint team in teams) {
            byte[] teamRaw=teamPrefixes[team];if(teamRaw[0x40]!=0)continue;uint club=U(teamRaw,0x38);if(club==0)continue;
            byte[] clubRaw=R(club,0x1B8);
            Prefix(ImageU(Add(U(clubRaw,0),0x6C)),Convert.FromHexString("8b81dc000000c3"));Vector members=List(Add(club,0x64),127,1,clubRaw.AsSpan(0x64,16).ToArray());
            if(members.Items.Length==0||members.Items[0]!=team)continue;
            int uid=Uid(U(teamRaw,0x14)),clubUid=Uid(U(clubRaw,0x14));Need(seen.Add(uid),"Duplicate club first TEAM UID");
            uint nation=U(clubRaw,0xDC);int? rawNationUid=nation==0?null:Uid(U(Add(nation,0x14)));
            int? nationUid=clubUid==0x5747C2?778:rawNationUid;
            uint division=U(teamRaw,0x54);int type=checked((int)U(teamRaw,0x3C));
            rows.Add(D(("TeamUid",uid),("ClubUid",clubUid),("TeamPointer",team),("ClubPointer",club),("ClubFirstTeamList",members.Header),
                ("AssociationNationUid",nationUid),("RawNationUid",rawNationUid),("DivisionUid",compUids.TryGetValue(division,out int div)?div:null),("DivisionPointer",division),
                ("Reputation",H(teamRaw,0x70)),("ReputationSource","STATIC_C61060_CLUB_first_TEAM_plus70"),("TeamType",type),
                ("SeniorEligible",type==0),("SeniorEligibilitySource","STATIC_D47BD0_E26A30_TEAM_DWORD_plus3C_equals0"),
                ("SeniorEligibilityStatus",type==0?"NATIVE_SENIOR_TYPE_ZERO":"EXCLUDED_NATIVE_NONZERO_TEAM_TYPE"),("Coefficient",Coefficient(club,U(clubRaw,0x1B4)))));
            Need(members.Header==List(Add(club,0x64),127,1).Header,"Club first TEAM list changed while reading");
        }
        return rows;
    }
    private Dictionary<string,object?> History(Dictionary<uint,int> comps,Dictionary<uint,int> teams)
    {
        Vector source=Container(0x8C,1_000_000);var records=new List<Dictionary<string,object?>>();
        foreach(uint record in source.Items) {
            byte[] raw=R(record,0x3C);Need(U(raw,0)==0x0159579C,"Unsupported COMP_HISTORY record");uint comp=U(raw,0x1C);if(comp==0)continue;
            Need(comps.ContainsKey(comp),"Noncanonical history competition");int year=S(raw,0x20);if(year is <1900 or >2200)continue;
            uint winner=U(raw,0x24),runner=U(raw,0x28);Need((winner==0||teams.ContainsKey(winner))&&(runner==0||teams.ContainsKey(runner)),"Noncanonical history TEAM");
            records.Add(D(("RecordPointer",record),("CompetitionPointer",comp),("CompetitionUid",comps[comp]),("Season",year),
                ("WinnerTeamUid",winner==0?null:teams[winner]),("RunnerUpTeamUid",runner==0?null:teams[runner]),("RawBytes",Hex(raw)),("Source","NATIVE_COMP_HISTORY_DATABASE_plus8C")));
        }
        Need(source.Header==Container(0x8C,1_000_000).Header,"Competition history list changed while reading");
        return D(("Header",source.Header),("Records",records),("SelectionPolicy","Caller must supply explicit min/max sporting-season window; decoder refuses conflicts"),
            ("FullLeagueTables","NOT_STORED_HERE; retain complete qualification rows before native rollover"));
    }
    private List<Dictionary<string,object?>> Roles(List<Rank> ranking,List<Comp> competitions)
    {
        var compMap=competitions.ToDictionary(c=>c.Address);var result=new List<Dictionary<string,object?>>();
        foreach(var rank in ranking) {
            uint nation=rank.Nation;Need(U(nation)==0x015AA73C&&ImageU(0x015AA7B4)==0x00CA5890,"Unsupported NATION type/group getter");
            uint group=U(Add(nation,0x1CC));var row=D(("NationUid",rank.Uid),("NationPointer",nation),("GroupPointer",group),
                ("Source","STATIC_D69200_NATION_plus1CC_D64D50_KIND_0_2_3"),("RoleMappingProven",false),("UsesCurrentSportingResults",false));result.Add(row);
            if(group==0){row["Status"]="NO_EXISTING_COUNTRY_GROUP_ROLES_UNAVAILABLE";continue;}
            Need(U(group)==0x015F4AD4&&U(Add(group,0x0C))==nation,"Country group type/owner mismatch");Vector list=List(group,127,1);
            Need(list.Items.All(p=>compMap.TryGetValue(p,out var c)&&c.Kind is not null),"Noncanonical/non-actual country-group COMP");
            int active=R(Add(group,0x14),1)[0];Need(active is 0 or 1,"Invalid country-group active flag");row["ActiveFlag"]=active;row["Season"]=H(R(Add(group,0x3C),2),0);row["Header"]=list.Header;
            foreach(var pair in new[]{("League",0),("MainCup",2),("LeagueCup",3)}) {
                Comp[] matches=list.Items.Select(p=>compMap[p]).Where(c=>c.Kind==pair.Item2).ToArray();
                Need(matches.All(c=>c.Nation==nation),"Domestic role COMP belongs to another nation");
                row[pair.Item1+"Uid"]=matches.Length==0?null:matches[0].Uid;row[pair.Item1+"CandidatesInNativeOrder"]=matches.Select(c=>c.Uid).ToArray();
            }
            Need(list.Header==List(group,127,1).Header,"Country-group list changed while reading");bool proven=new[]{"LeagueUid","MainCupUid","LeagueCupUid"}.Any(k=>row[k] is not null);
            row["Status"]=active==1?"EXISTING_ACTIVE_COUNTRY_GROUP":"INACTIVE_COUNTRY_GROUP";row["RoleMappingProven"]=proven;
            row["RoleMappingStatus"]=proven?"NATIVE_EXISTING_ROLE_LIST":"UNAVAILABLE_EMPTY_OR_NO_DOMESTIC_ROLE_LIST";
        }
        return result;
    }
    private byte[] Capture(int pid,uint expectedDate)
    {
        Prefix(0x00C21500,Convert.FromHexString("8b44240483f8ff740c894424048b4914e92b"));
        uint date=U(DateAddress);Need(date==expectedDate,"Native date differs from trusted owner");
        // This observer feeds UEFA allocation/coefficient restoration. Keep the
        // complete COMP inventory, but read completed TABLES only for canonical
        // nations in the actual 53-association seeder. A valid non-UEFA league
        // must not become a European table or block restoration of that world.
        var seeding=Seeding();var uefaNations=seeding.Ranking.Select(r=>r.Nation).ToHashSet();
        Vector compSource=Container(0x14,10000),teamSource=Container(0x68,100000);var teamUids=new Dictionary<uint,int>();var ids=new HashSet<int>();var teamPrefixes=new Dictionary<uint,byte[]>();
        foreach(uint team in teamSource.Items){byte[] raw=R(team,0x74);int uid=Uid(U(raw,0x14));Need(ids.Add(uid),"Duplicate canonical TEAM UID");teamUids.Add(team,uid);teamPrefixes.Add(team,raw);}
        var comps=new List<Comp>();var complete=new List<Dictionary<string,object?>>();var nonUefaCompleted=new List<int>();ids.Clear();
        foreach(uint comp in compSource.Items) {
            byte[] raw=R(comp,0x70);uint vt=U(raw,0);string[] bases=ClassBases(vt);Need(bases.Contains(".?AVCOMP@@"),"Non-COMP canonical database entry");
            int uid=Uid(U(raw,0x14));Need(ids.Add(uid),"Duplicate canonical COMP UID");uint nation=U(raw,0x64);
            var info=D(("Uid",uid),("Address",comp),("Vtable",vt),("ClassBases",bases),("SecondaryVptr0C",U(raw,0x0C)),
                ("NationPointer",nation),("LatestHistoryPointer",U(raw,0x2C)));int? kind=null;
            if(!bases.Contains(".?AVACTUAL_COMP@@"))info["RuntimeStatus"]="PLAIN_DATABASE_COMP_NO_ACTUAL_TAIL_READ";
            else {
                raw=R(comp,0x140);int season=H(raw,0xD8);kind=raw[0xE9];int completed=raw[0xE4];uint stats=U(raw,0xE0);
                info["RuntimeStatus"]="RTTI_ACTUAL_COMP";info["Season"]=season;info["Kind"]=kind;info["CompletedFlag"]=completed;info["StatsPointer"]=stats;
                if(!uefaNations.Contains(nation)&&kind==0&&completed==1&&season is >=1900 and <=2200)nonUefaCompleted.Add(uid);
                if(uefaNations.Contains(nation)&&kind==0&&completed==1&&season is >=1900 and <=2200) {
                    if(ImageU(Add(vt,0x308))!=0x00D7FFC0)info["TableStatus"]="UNSUPPORTED_STATS_GETTER";
                    else if(stats==0)info["TableStatus"]="NO_STATS";
                    else {
                        Need(U(stats)==0x015F040C&&U(Add(stats,8))==comp&&U(Add(stats,0x2C))==0x015F0310,"COMP_STATS type/ownership mismatch");
                        Vector rows=List(Add(stats,0x2C),128,2);var results=new List<(int Uid,int Key,uint Pointer)>();
                        foreach(uint row in rows.Items){uint team=U(row);Need(teamUids.TryGetValue(team,out int teamUid),"Noncanonical completed-table TEAM");int key=(sbyte)R(Add(row,0x1A),1)[0];Need(key>=0,"Invalid qualification key");results.Add((teamUid,key,row));}
                        Need(results.Select(r=>r.Uid).Distinct().Count()==results.Count&&rows.Header==List(Add(stats,0x2C),128,2).Header,"Duplicate/changed completed-table rows");
                        info["TableStatus"]="READ_ONLY_COMPLETE";var table=new Dictionary<string,object?>(info);table["RowsHeader"]=rows.Header;
                        table["Rows"]=results.OrderBy(r=>r.Key).ThenBy(r=>r.Uid).Select(r=>D(("TeamUid",r.Uid),("QualificationKey",r.Key),("RowPointer",r.Pointer))).ToArray();complete.Add(table);
                    }
                }
            }
            comps.Add(new(uid,comp,nation,kind,info));
        }
        var compUids=comps.ToDictionary(c=>c.Address,c=>c.Uid);var clubs=Clubs(teamSource.Items,compUids,teamPrefixes);
        var firstTeamIds=clubs.Select(c=>(int)c["TeamUid"]!).ToHashSet();
        var excluded=teamPrefixes.Where(t=>!firstTeamIds.Contains(teamUids[t.Key])&&U(t.Value,0x3C)!=0).Select(t=>{
            Need(U(t.Value,0x3C)<=255,"Nonqualifying canonical TEAM type outside reviewed bounds");
            return D(("TeamPointer",t.Key),("IdentityAndTypeHex",Hex(t.Value.AsSpan(0x14,4).ToArray())+Hex(t.Value.AsSpan(0x3C,4).ToArray())));
        }).ToArray();
        var history=History(compUids,teamUids);var roles=Roles(seeding.Ranking,comps);
        Need(date==U(DateAddress)&&compSource.Header==Container(0x14,10000).Header&&teamSource.Header==Container(0x68,100000).Header,"Native world/date/list headers changed while reading");
        byte[] json=JsonSerializer.SerializeToUtf8Bytes(D(("Status","READ_ONLY_RUNTIME_SNAPSHOT_NOT_ALLOCATION"),("Pid",pid),
            ("Executable","TRUSTED_OWNER_SUPPLIED_IDENTITY"),("ExecutableSha256",UefaAnnualInputSnapshot.ExecutableSha256),("PackedDate",date),("Year",date>>16),("Day",date&65535),
            ("CompContainer",compSource.Header),("TeamContainer",teamSource.Header),("Seeding",seeding.Json),("Competitions",comps.Select(c=>c.Json).ToArray()),
            ("ClubFirstTeams",clubs),("NonQualifyingCanonicalTeams",D(("Source","CANONICAL_TEAM_CONTAINER_ID14_TYPE3C"),("Rows",excluded))),("ClubFirstTeamsEligibility","CLUB first TEAM plus independent native TEAM DWORD+3C==0; imported classification not certified"),
            ("CompletedDomesticTableScope","CANONICAL_53_UEFA_ASSOCIATIONS"),("NonUefaCompletedTableUids",nonUefaCompleted),
            ("CompletedDomesticTables",complete),("DomesticRoles",roles),("RetainedCompetitionResults",history),("RemoteWrites",false),("RemoteCalls",false)));
        Need(json.Length<=32_000_000,"Annual native JSON exceeds decoder bound");return json;
    }
    private static void Need(bool condition,string message){if(!condition)throw new InvalidDataException(message);}
}
