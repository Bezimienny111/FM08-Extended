using System;
using System.IO;
using System.Linq;
using System.Buffers.Binary;

namespace FmLauncher;

// Rebuilt from the authenticated domain at a held new/load/annual boundary.
// This is ephemeral transport; no companion/save schema or award data changes.
internal static class UefaNativeRankInfoBookImage
{
    internal const uint Magic=0x4B424B52;
    internal const int HeaderBytes=32,MaxYears=301;
    internal static byte[] Encode(UefaDomainState domain,uint epoch,uint token)
    {
        if(domain is null||epoch==0||token==0)
            throw new InvalidDataException("Rank-info book world binding differs");
        UefaDomainCodec.Validate(domain);
        if(domain.Runs.World.Token!=token)throw new InvalidDataException("Rank-info book world binding differs");
        var plans=domain.Seeding.AnnualAccessPlans??throw new InvalidDataException("Missing annual access plans");
        var seasons=(domain.Seeding.QualifyingSeasons??throw new InvalidDataException("Missing qualifying archive"))
            .OrderBy(s=>s.Season).ToArray();
        if(seasons.Length is <1 or >MaxYears||plans.Length!=seasons.Length
            ||plans.Select(p=>p.Season).Distinct().Count()!=plans.Length
            ||!plans.Select(p=>p.Season).Order().SequenceEqual(seasons.Select(s=>s.Season))
            ||seasons[0].Season<1900||seasons[^1].Season>2200
            ||seasons.Where((s,i)=>s.Season!=seasons[0].Season+i).Any())
            throw new InvalidDataException("Incomplete or nonconsecutive rank-info season book");
        var graphs=seasons.Select(s=>{
            var plan=plans.Single(p=>p.Season==s.Season);
            byte[] graph=UefaNativeQualifyingImage.Encode(plan,s);
            var decoded=UefaNativeQualifyingImage.Read(graph,plan,s);
            if(decoded.State.Season!=s.Season||graph.Length!=UefaNativeQualifyingImage.ByteLength
                ||!decoded.Bytes.AsSpan().SequenceEqual(graph))
                throw new InvalidDataException("Rank-info qualifying graph round trip differs");
            return graph;
        }).ToArray();
        byte[] image=new byte[checked(HeaderBytes+graphs.Length*UefaNativeQualifyingImage.ByteLength)];
        void Put(int at,uint value)=>BinaryPrimitives.WriteUInt32LittleEndian(image.AsSpan(at,4),value);
        Put(0,Magic);Put(4,1);Put(8,(uint)image.Length);Put(12,epoch);Put(16,token);
        Put(20,(uint)graphs.Length);Put(24,(uint)seasons[0].Season);Put(28,(uint)seasons[^1].Season);
        for(int i=0;i<graphs.Length;i++)graphs[i].CopyTo(image,HeaderBytes+i*UefaNativeQualifyingImage.ByteLength);
        return image;
    }
}
