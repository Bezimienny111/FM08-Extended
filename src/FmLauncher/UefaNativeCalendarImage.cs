using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;

namespace FmLauncher;

// Separate CalendarReader ABI1, never part of FullABI2 or the disk envelope.
// The packet has NO epoch/token/watermark: a matching year is not proof of
// world identity. Caller must authenticate one atomic held-game-thread capture
// of this packet and its already validated full frame BEFORE calling Read.
internal sealed class UefaNativeCalendarImage
{
    internal const int ByteLength=7936,RecordCount=396,RecordsOffset=16,RecordBytes=20;
    private readonly byte[] bytes;
    private readonly UefaNativePhaseCalendarRecord[] records;
    internal int Season {get;}
    internal int Count=>records.Length;
    private UefaNativeCalendarImage(byte[] bytes,int season,UefaNativePhaseCalendarRecord[] records)
    {this.bytes=bytes;Season=season;this.records=records;}
    internal byte[] ReadBytes()=>bytes.ToArray();
    internal UefaNativePhaseCalendarRecord[] ReadRecords()=>records.ToArray();

    internal static UefaNativeCalendarImage Read(byte[] input,UefaNativeFullImage full)
    {
        static void Need(bool valid,string reason){if(!valid)throw new InvalidDataException("UEFA native calendar: "+reason);}
        ArgumentNullException.ThrowIfNull(input);ArgumentNullException.ThrowIfNull(full);
        Need(input.Length==ByteLength,"wrong packet length");byte[] bytes=input.ToArray();
        int I(int at)=>BinaryPrimitives.ReadInt32LittleEndian(bytes.AsSpan(at,4));
        Need(I(0)==1&&I(4)==ByteLength&&I(8)==full.Season&&I(12)==RecordCount,"unsupported ABI/size/season/count");
        Need(full.Season is >=1901 and <2200&&full.AnnualFlags is 3 or 7&&full.Annual is { } annual
            &&annual.State.Season==full.Season&&annual.State.Rounds.Length==19&&annual.State.Rounds.All(r=>r.Results is not null),
            "calendar requires validated completed qualifiers and activated current-year phases");
        int[] cups={1301394,1301396,99000001};
        Need(full.Phase.Cups.Select(c=>c.Uid).SequenceEqual(cups),"wrong receiver cup set");
        byte[] raw=full.Bytes.ToArray();Need(raw.Length==UefaNativeFullImage.ByteLength,"wrong full frame size");
        int P(int at)=>BinaryPrimitives.ReadInt32LittleEndian(raw.AsSpan(at,4));
        var expected=new List<(int Cup,int Home,int Away)>();var expectedSet=new HashSet<(int,int,int)>();
        for(int cup=0;cup<3;cup++){
            var c=full.Phase.Cups[cup];int games=cup==2?6:8,at=UefaNativeFullImage.PlansOffset+cup*1104;
            Need(c.Slots.Length==36&&P(at)==c.Uid&&P(at+4)==0&&P(at+8)==36&&P(at+12)==games&&P(at+16)==36,
                "invalid phase receiver or matrix dimensions");
            for(int day=0;day<games;day++){
                int matches=0;
                for(int slot=0;slot<36;slot++){
                    int value=(sbyte)raw[at+20+day*64+slot],other=Math.Abs(value)-1;
                    Need(other is >=0 and <36&&other!=slot&&(sbyte)raw[at+20+day*64+other]==(value>0?-(slot+1):slot+1),
                        "invalid reciprocal native matrix");
                    if(value<=0)continue;
                    var key=(c.Uid,c.Slots[slot],c.Slots[other]);
                    Need(key.Item2>0&&key.Item3>0&&expectedSet.Add(key),"duplicate or invalid oriented native phase pair");
                    expected.Add(key);matches++;
                }
                Need(matches==18,"incomplete native phase matchday");
            }
        }
        Need(expected.Count==RecordCount,"incorrect complete native phase field");
        var dates=new Dictionary<(int,int,int),DateOnly>();var first=new DateOnly(full.Season,7,1);var last=new DateOnly(full.Season+1,6,30);
        for(int n=0;n<RecordCount;n++){
            int at=RecordsOffset+n*RecordBytes,cup=I(at),season=I(at+4),home=I(at+8),away=I(at+12);
            uint packed=BinaryPrimitives.ReadUInt32LittleEndian(bytes.AsSpan(at+16,4));int year=(int)(packed>>16),day=(int)(packed&65535);
            Need(cups.Contains(cup)&&season==full.Season&&home>0&&away>0&&home!=away,"foreign receiver, season or invalid team identity");
            Need(year==full.Season||year==full.Season+1,"fixture date year is outside the active season");
            Need(day<(DateTime.IsLeapYear(year)?366:365),"invalid zero-based native day");
            var date=new DateOnly(year,1,1).AddDays(day);var key=(cup,home,away);
            Need(date>=first&&date<=last,"fixture date is outside July through June");
            Need(expectedSet.Contains(key),"foreign or reversed oriented native fixture");
            Need(dates.TryAdd(key,date),"duplicated native fixture");
        }
        Need(dates.Count==expected.Count,"incomplete oriented calendar");
        // Canonical cup/day/ascending positive home-slot order, independent of
        // transport row ordering. Individual postponement dates stay intact.
        var records=expected.Select(k=>new UefaNativePhaseCalendarRecord(k.Cup,full.Season,k.Home,k.Away,dates[k])).ToArray();
        return new(bytes,full.Season,records);
    }
}
