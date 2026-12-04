using System;
using System.IO;
using System.Linq;
using System.Text.Json;
using FmLauncher;

internal static class PrivateMoneyTransportChecks
{
    internal static int Main(string[] args)
    {
        string folder=args[0];int checks=0,packets=0;
        void Need(bool ok,string why){if(!ok)throw new Exception(why);checks++;}
        UefaPrivateMoneyRequest Read(byte[] bytes,bool race=false){int calls=0;
            byte[] Memory(uint at,int count){var b=bytes.AsSpan(checked((int)at),count).ToArray();if(race&&++calls==3)b[72]^=1;return b;}
            return UefaPrivateMoneyTransport.Read(Memory,0);}
        void Reject(byte[] bytes,string why){try{_=Read(bytes);}catch(InvalidDataException){checks++;return;}throw new Exception(why);}
        foreach(string path in Directory.EnumerateFiles(folder,"phase*-command*.bin",SearchOption.AllDirectories)){
            byte[] bytes=File.ReadAllBytes(path);var req=Read(bytes);packets++;
            Need(req.Generation==1&&req.NativeEpoch>0&&req.CommandSerial>0,"actual native held request identity");
            Need(req.Matches(bytes.AsSpan(0,80).ToArray()),"exact held identity comparison");
            byte[] alias=req.ReadCaptured();alias[0]^=1;
            Need(req.ReadCaptured()[0]!=alias[0],"source capture detached from caller");
            if(req.Phase==2){
                var rows=req.ReadQuotes();Need(rows.Length==36&&rows.All(r=>r.Euro==1001&&r.NativeBase==2002&&r.Paid==0),"actual C once-converted MOCK quote vector");
                rows[0]=rows[0] with{NativeBase=1};Need(req.ReadQuotes()[0].NativeBase==2002,"quote response detached");
                var changed=bytes.ToArray();changed[UefaPrivateMoneyTransport.RowsOffset+28]=1;Reject(changed,"converted quote cannot be already-paid");
            }
            if(req.Phase==4)Need(req.ReadScores().Rows.Length==1,"actual C score-response shape (one MOCK row, not real full phase)");
        }
        Need(packets>=10,"all native success/tamper/partial scenarios produced captured packets");
        byte[] sample=File.ReadAllBytes(Path.Combine(folder,"paid","phase1-command1.bin"));
        foreach(int offset in new[]{0,4,8,12,16,20,24,32,44,48,52,56,72,76,UefaPrivateMoneyTransport.SourceOffset+24+80}){
            var changed=sample.ToArray();changed[offset]^=1;Reject(changed,"malformed held header/source refuses offset"+offset);
        }
        var missingWorld=sample.ToArray();Array.Clear(missingWorld,36,4);Reject(missingWorld,"missing world token refuses");
        // Another positive world token is structurally possible: the controller
        // must bind it to its owned current world, rather than this decoder
        // pretending to know the game identity from a self-contained packet.
        var otherWorld=sample.ToArray();otherWorld[36]^=1;
        Need(!Read(otherWorld).Matches(sample.AsSpan(0,80).ToArray()),"different positive world token changes the held identity");
        bool refused=false;try{_=Read(sample,true);}catch(InvalidDataException){refused=true;}Need(refused,"changing native command serial refuses mixed capture");
        string json=JsonSerializer.Serialize(new{Status="PASS_ACTUAL_C_MONEY_MESSAGES_TO_PRODUCTION_MANAGED_READER_NOT_POLICY_APPROVAL_OR_FM",
            Checks=checks,Packets=packets,Bytes=UefaPrivateMoneyTransport.Size,NativeOwner="REAL_COMPILED_FINANCIALWORLD2",
            HostFxAndCash="EXPLICIT_MOCKS",ControllerActivation="PENDING"});
        File.WriteAllText(args[1],json);Console.WriteLine(json);return 0;
    }
}
