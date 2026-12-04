using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class NativeCalendarImageChecks
{
    // full is an actual retained C32 active64372-byte fixture, independently
    // decoded with its retained annual allocation/metadata. The7936-byte packet
    // comes from CalendarReader's OWNED synthetic manager/date objects. Neither
    // fixture is a live FM calendar observation or an atomic game-world receipt.
    internal static void Run(Action<bool,string> check,string proofDirectory,UefaNativeFullImage full,byte[] ownedPacket)
    {
        Directory.CreateDirectory(proofDirectory);
        byte[] packet=ownedPacket.ToArray();var image=UefaNativeCalendarImage.Read(packet,full);var records=image.ReadRecords();
        check(image.Season==full.Season&&image.Count==396&&records.GroupBy(r=>r.CompetitionUid).Select(g=>g.Count()).SequenceEqual(new[]{144,144,108}),
            "actual x86 calendar-reader packet decodes all three cups against the retained C32 active full matrix");
        for(int n=0;n<396;n++){
            int at=16+n*20;uint packed=BinaryPrimitives.ReadUInt32LittleEndian(packet.AsSpan(at+16,4));
            var expected=new DateOnly((int)(packed>>16),1,1).AddDays((int)(packed&65535));
            check(records[n].Date==expected&&records[n].HomeUid==BinaryPrimitives.ReadInt32LittleEndian(packet.AsSpan(at+8,4))
                &&records[n].AwayUid==BinaryPrimitives.ReadInt32LittleEndian(packet.AsSpan(at+12,4)),
                "native zero-based year/day and oriented UID pair convert directly without calendar shifting");
        }
        check(records[0].Date!=records[1].Date,"individually postponed owned fixture retains a distinct actual input date within its matchday");
        byte[] alias=image.ReadBytes();alias[0]=99;var aliases=image.ReadRecords();aliases[0]=aliases[0] with{Date=aliases[0].Date.AddDays(1)};
        check(image.ReadBytes()[0]==1&&image.ReadRecords()[0].Date==records[0].Date,"decoded bytes and record arrays cannot mutate retained calendar image through caller aliases");
        packet[0]=99;check(image.ReadBytes()[0]==1,"caller input mutation cannot change the retained decoded calendar packet");packet=ownedPacket.ToArray();
        void Reject(byte[] changed,string label){
            try{_=UefaNativeCalendarImage.Read(changed,full);}catch(InvalidDataException){check(true,label);return;}throw new Exception("Accepted "+label);
        }
        byte[] Set(int at,int value){var changed=packet.ToArray();BinaryPrimitives.WriteInt32LittleEndian(changed.AsSpan(at,4),value);return changed;}
        Reject(packet[..^1],"truncated calendar packet refuses");Reject(packet.Concat(new byte[]{0}).ToArray(),"oversized calendar packet refuses");
        Reject(Set(0,2),"unknown calendar ABI refuses");Reject(Set(4,7935),"incorrect declared calendar size refuses");
        Reject(Set(8,full.Season+1),"wrong calendar header phase season refuses");Reject(Set(12,395),"partial declared calendar count refuses");
        Reject(Set(16,1301395),"foreign competition receiver refuses");Reject(Set(20,full.Season+1),"wrong per-record phase season refuses");
        Reject(Set(24,0),"zero home TEAM UID refuses");Reject(Set(28,-1),"negative away TEAM UID refuses");
        Reject(Set(28,records[0].HomeUid),"self fixture refuses");Reject(Set(24,999999),"foreign positive TEAM UID refuses");
        var reversed=Set(24,records[0].AwayUid);BinaryPrimitives.WriteInt32LittleEndian(reversed.AsSpan(28,4),records[0].HomeUid);
        Reject(reversed,"reversed actual native home/away pair refuses");
        var duplicate=packet.ToArray();packet.AsSpan(16,20).CopyTo(duplicate.AsSpan(36,20));Reject(duplicate,"duplicate pair cannot replace a missing oriented fixture");
        Reject(Set(32,((full.Season-1)<<16)|250),"date year before the phase refuses");
        Reject(Set(32,((full.Season+2)<<16)|20),"date year after the phase refuses");
        Reject(Set(32,(full.Season<<16)|65535),"sentinel invalid native day refuses");
        Reject(Set(32,(full.Season<<16)|(DateTime.IsLeapYear(full.Season)?366:365)),"day beyond leap/common year refuses");
        Reject(Set(32,(full.Season<<16)|(DateTime.IsLeapYear(full.Season)?181:180)),"June30 before the phase's July1 refuses");
        Reject(Set(32,((full.Season+1)<<16)|(DateTime.IsLeapYear(full.Season+1)?182:181)),"July1 after the phase's June30 refuses");
        // Boundary conversions require actual stored day values, not a guessed
        // month/day shared by the whole round. Both accepted edges are explicit.
        var july=UefaNativeCalendarImage.Read(Set(32,(full.Season<<16)|(DateTime.IsLeapYear(full.Season)?182:181)),full);
        var june=UefaNativeCalendarImage.Read(Set(32,((full.Season+1)<<16)|(DateTime.IsLeapYear(full.Season+1)?181:180)),full);
        check(july.ReadRecords()[0].Date==new DateOnly(full.Season,7,1)&&june.ReadRecords()[0].Date==new DateOnly(full.Season+1,6,30),
            "native leap/common day values convert exactly at both inclusive season edges");
        byte[] shuffled=packet.ToArray();for(int n=0;n<396;n++)packet.AsSpan(16+n*20,20).CopyTo(shuffled.AsSpan(16+(395-n)*20,20));
        check(JsonSerializer.SerializeToUtf8Bytes(UefaNativeCalendarImage.Read(shuffled,full).ReadRecords()).AsSpan()
            .SequenceEqual(JsonSerializer.SerializeToUtf8Bytes(records)),"transport record ordering does not alter canonical phase fixture identity or dates");
        using(var file=new FileStream(Path.Combine(proofDirectory,"validated-owned-native-calendar.bin"),FileMode.CreateNew))file.Write(image.ReadBytes());
        using(var file=new FileStream(Path.Combine(proofDirectory,"validated-owned-calendar-records.json"),FileMode.CreateNew))JsonSerializer.Serialize(file,records);
    }
}
