using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using FmLauncher;

internal static class NativeCheckpointBridgeChecks
{
    private const string Exe = "157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d";
    private static readonly string Rules = new('B', 64);
    public static void Main(string[] args)
    {
        string native = args[0], output = args[1]; Directory.CreateDirectory(output);
        var checks = new List<string>();
        void Check(bool value, string label) { if (!value) throw new Exception(label); checks.Add(label); }
        void Refuse(Action action, string label)
        { try { action(); } catch (Exception e) when (e is InvalidDataException or InvalidOperationException or FileNotFoundException) { checks.Add(label); return; } throw new Exception("Accepted " + label); }
        byte[] Read(string name) => File.ReadAllBytes(Path.Combine(native, "snapshot-" + name + ".bin"));
        byte[] initialBytes = Read("initial"), partialBytes = Read("partial"), finalBytes = Read("final"), restoredBytes = Read("restored");
        var initial = UefaNativeRuntimeImage.Read(initialBytes); var partial = UefaNativeRuntimeImage.Read(partialBytes);
        var final = UefaNativeRuntimeImage.Read(finalBytes); var restoredNative = UefaNativeRuntimeImage.Read(restoredBytes);
        Check(initial.Watermark == 0 && partial.Watermark == 3 && final.Watermark == 414,
            "actual x86 transports decode initial, partial and complete event watermarks");
        Check(final.LogicalSha256 == restoredNative.LogicalSha256 && final.Epoch != restoredNative.Epoch,
            "load epoch/diagnostics do not create a different logical cup state");
        var module = new UefaPrivatePeImage(File.ReadAllBytes(Path.Combine(native, "Fm08UefaDraw.dll")), true);
        foreach (string export in new[] { "fm08_uefa_private_install", "fm08_uefa_private_capture",
            "fm08_uefa_private_transport", "fm08_uefa_runtime_restore" })
            Check(module.ExportRva(export) > 0, "readonly export resolution for actual x86 module: " + export);
        Refuse(() => module.ExportRva("missing-required-callback"), "missing required module callback rejects startup planning");
        int childLogs=0;
        string seedRoot=File.ReadAllText(Path.Combine(args[4],"ACTIVE_RUNTIME_SEED.txt")).Trim();
        string seedPath=Path.Combine(seedRoot,"runtime-seed.bin");
        Refuse(()=>UefaPrivateProcessOwner.Start(args[3],Path.Combine(native,"Fm08UefaDraw.dll"),
            Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(Path.Combine(native,"Fm08UefaDraw.dll")))),seedPath,
            Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(seedPath))),Path.Combine(output,"never-created-helper.dll"),
            null,_=>throw new Exception("Incomplete prototype must not reach arming"),_=>childLogs++),
            "missing private helper prevents startup before process creation");
        Check(childLogs==0,"owner preflight starts no FM child for invalid startup dependencies");
        byte[] transport = new byte[UefaPrivateTransportReader.Size];
        void Set(int offset, uint value) => BitConverter.GetBytes(value).CopyTo(transport, offset);
        Set(0, 1); Set(4, UefaPrivateTransportReader.LegacySize); Set(12, 42); Set(16, partial.Epoch); Set(20, (uint)partial.Watermark);
        partialBytes.CopyTo(transport, UefaPrivateTransportReader.HeaderSize);
        const uint transportAddress = 0x20000000;
        byte[] Memory(uint address, int size) => transport.AsSpan(checked((int)(address - transportAddress)), size).ToArray();
        Check(UefaPrivateTransportReader.Read(Memory, transportAddress).Image.Bytes.SequenceEqual(partialBytes),
            "monitor reads one complete game-thread export with matching epoch and watermark");
        Set(8, 1); Refuse(() => UefaPrivateTransportReader.Read(Memory, transportAddress), "monitor refuses an in-progress capture"); Set(8, 0);
        int reads = 0;
        Refuse(() => UefaPrivateTransportReader.Read((address, size) => { if (++reads == 3) Set(12, 43); return Memory(address, size); }, transportAddress),
            "monitor rejects a capture that changes between header checks");
        var baseline = Baseline(initial); var career = Guid.NewGuid(); var epoch = Guid.NewGuid();
        byte[] fullTransportBody=UefaNativeFullImage.FromLegacy(partial.Checkpoint(2007),baseline.Seeding).Bytes;
        fullTransportBody.CopyTo(transport,UefaPrivateTransportReader.HeaderSize);Set(0,2);Set(4,UefaPrivateTransportReader.Size);
        Check(UefaPrivateTransportReader.Read(Memory,transportAddress).Abi==2
            &&UefaPrivateTransportReader.Read(Memory,transportAddress).Bytes.SequenceEqual(fullTransportBody),
            "full game-thread transport carries the exact complete ABI2 packet");
        Set(0,1);Refuse(()=>UefaPrivateTransportReader.Read(Memory,transportAddress),"ABI1 label cannot select a full ABI2 packet by its larger size");
        Set(0,2);Set(4,UefaPrivateTransportReader.LegacySize);
        Refuse(()=>UefaPrivateTransportReader.Read(Memory,transportAddress),"ABI2 label cannot hide a truncated legacy-sized capture");
        Set(4,UefaPrivateTransportReader.Size);Set(20,(uint)partial.Watermark+1);
        Refuse(()=>UefaPrivateTransportReader.Read(Memory,transportAddress),"full capture header cannot claim a different cumulative native watermark");
        var first = UefaDomainCodec.Encode(baseline, career, Guid.NewGuid(), 2007, 1, Exe, Rules);
        Refuse(() => UefaDomainCodec.Encode(baseline with { Draws = baseline.Draws with {
            Fixtures = baseline.Draws.Fixtures.Select((f, i) => i == 0 ? f with { NativeCompleted = true } : f).ToArray()
        } }, career, Guid.NewGuid(), 2007, 1, Exe, Rules), "native completion marker cannot bypass the old unplayed-fixture guard without native evidence");
        var publisher = new UefaStatePublisher(epoch, first, baseline.Runs.World);
        string resourceRoot = File.ReadAllText(Path.Combine(args[4],"ACTIVE_RESOURCES.txt")).Trim();
        var realBaseline = new UefaPrivateSeedState(Path.Combine(seedRoot,"runtime-seed.json"),new Dictionary<int,string> {
            [1301394]=Path.Combine(resourceRoot,"eur_champions_cup.xml"),[1301396]=Path.Combine(resourceRoot,"eur_europa_league.xml"),
            [99000001]=Path.Combine(resourceRoot,"eur_conference_league.xml") }).Create(baseline.Runs.World);
        Check(realBaseline.Draws.Fixtures.Length == 396 && realBaseline.Draws.Fixtures.All(f=>f.Result is null)
            && realBaseline.Seeding.Seated.Length == 108, "actual approved108-club draw and XML calendar build the first-season baseline without invented results");
        UefaNativeCheckpointBridge.Publish(publisher, epoch, initial.Epoch, 2007, initialBytes);
        var zero = publisher.FreezeAtCheckpoint(epoch, 0);
        Check(UefaDomainCodec.Decode(zero.Frozen.Read(), baseline.Runs.World).Runs.NativeCheckpoint is not null,
            "first complete zero-event checkpoint is bound to the existing run-book section");
        UefaNativeCheckpointBridge.Publish(publisher, epoch, partial.Epoch, 2007, partialBytes);
        var phase = publisher.FreezeAtCheckpoint(epoch, 3); var phaseState = UefaDomainCodec.Decode(phase.Frozen.Read(), baseline.Runs.World);
        var dateEpoch=Guid.NewGuid(); var datePublisher=new UefaStatePublisher(dateEpoch,phase.Frozen.Read(),baseline.Runs.World,3);
        UefaNativeCheckpointBridge.Publish(datePublisher,dateEpoch,partial.Epoch,2007,partialBytes,0x07D700B4);
        var dated=datePublisher.FreezeAtCheckpoint(dateEpoch,3);
        UefaNativeCheckpointBridge.Publish(datePublisher,dateEpoch,partial.Epoch,2007,partialBytes,0x07D700B5);
        Check(datePublisher.FreezeAtCheckpoint(dateEpoch,3).Revision!=dated.Revision,
            "actual later native save date may advance at unchanged cup-event watermark");
        Refuse(()=>UefaNativeCheckpointBridge.Publish(datePublisher,dateEpoch,partial.Epoch,2007,partialBytes,0x07D700B4),
            "same-world save date cannot move backwards at equal watermark");
        var dateSession=new UefaSaveSession(datePublisher,baseline.Runs.World,8,Path.Combine(output,"date-journal"));
        Refuse(()=>dateSession.Prepare(new(dateEpoch,1,8,1,baseline.Runs.World.Token,0x07D700B4,3,"wrong-date")),
            "save gate cannot acknowledge a checkpoint captured for a different native date");
        var registered=UefaPrivateWorldIdentity.Register(new(dateEpoch,1,8,1,baseline.Runs.World.Token,0x07D700B4,3,"identity"),baseline.Runs.World.DatabaseSha256);
        var registeredState=phaseState with { Runs=phaseState.Runs with { World=registered,
            NativeCheckpoint=phaseState.Runs.NativeCheckpoint! with { NativeSaveDate=0x07D700B4 } } };
        Check(UefaPrivateWorldIdentity.VerifyLoaded(registeredState,registered.Token,0x07D700B4,registered.DatabaseSha256)==registered,
            "mod registration identity verifies native token and exact saved date without guessing original career birth fields");
        Check(UefaPrivateWorldIdentity.Current(registered,new(dateEpoch,2,8,1,registered.Token,0x07D700B5,3,"identity"),registered.DatabaseSha256).CreatedDay
            ==registered.CreatedDay,"later saves preserve original mod registration date while native current date advances");
        Refuse(()=>UefaPrivateWorldIdentity.VerifyLoaded(registeredState,registered.Token,0x07D700B5,registered.DatabaseSha256),
            "different loaded native date refuses registered UEFA state");
        Check(phaseState.Discipline.AppliedFixtures.Length == 3 && phaseState.Draws.Fixtures.Count(f => f.NativeCompleted) == 3
            && phaseState.Draws.Fixtures.All(f => f.Result is null), "native completion persists exact card fixtures without invented scores");
        Check(phaseState.Discipline.Totals.Count(t => t.PenaltyPoints == 4) == 3
            && phaseState.Discipline.Totals.Count(t => t.PenaltyPoints == 3) == 3,
            "yellow-plus-direct-red4 and second-yellow-dismissal3 survive managed projection");
        UefaNativeCheckpointBridge.Publish(publisher, epoch, partial.Epoch, 2007, partialBytes);
        Check(publisher.FreezeAtCheckpoint(epoch, 3).Revision == phase.Revision, "repeated identical complete export creates no extra revision");
        Refuse(() => UefaNativeCheckpointBridge.Publish(publisher, Guid.NewGuid(), partial.Epoch, 2007, partialBytes), "wrong managed world epoch rejected");
        Refuse(() => UefaNativeCheckpointBridge.Publish(publisher, epoch, partial.Epoch + 1, 2007, partialBytes), "wrong native load epoch rejected");
        Refuse(() => UefaNativeCheckpointBridge.Publish(publisher, epoch, initial.Epoch, 2007, initialBytes), "older complete watermark rejected");
        Refuse(() => publisher.Apply(epoch, 4, 2007, s => s), "individual event stream cannot bypass complete native export");
        Refuse(() => new UefaStatePublisher(Guid.NewGuid(), phase.Frozen.Read(), baseline.Runs.World), "loaded publisher cannot silently reset native watermark to zero");
        Refuse(() => UefaDomainCodec.Encode(phaseState, career, Guid.NewGuid(), 2008, 1, Exe, Rules), "native checkpoint cannot be saved under a different season");
        Refuse(() => UefaNativeRuntimeImage.Read(partialBytes[..^4]), "truncated native transport rejected");
        var corrupt = partialBytes.ToArray(); corrupt[0] = 2;
        Refuse(() => UefaNativeRuntimeImage.Read(corrupt), "unknown native ABI rejected");
        Refuse(() => UefaDomainCodec.Encode(phaseState with { Discipline = phaseState.Discipline with {
            Totals = phaseState.Discipline.Totals.Select((t, i) => i == 0 ? t with { PenaltyPoints = 99 } : t).ToArray()
        } }, career, Guid.NewGuid(), 2007, 1, Exe, Rules), "typed discipline cannot disagree with native checkpoint");
        var unobserved = phaseState.Draws.Fixtures.First(f => !f.NativeCompleted);
        Refuse(() => UefaDomainCodec.Encode(phaseState with { Draws = phaseState.Draws with {
            Fixtures = phaseState.Draws.Fixtures.Select(f => f.Key == unobserved.Key ? f with { NativeCompleted = true } : f).ToArray()
        } }, career, Guid.NewGuid(), 2007, 1, Exe, Rules), "unobserved native completion cannot be added to the domain view");

        // Reuse actual observed native F transaction order/return values. Only
        // owned synthetic path/world/date are rebound; no real save is opened.
        string save = Path.Combine(output, "bridge-control.fm");
        using (var file = new FileStream(save, FileMode.CreateNew)) file.Write(Encoding.UTF8.GetBytes("OWNED_SYNTHETIC_NONPLAYABLE_SAVE_FOR_NATIVE_BRIDGE"));
        var trace = Trace(args[2], save, baseline.Runs.World);
        var session = new UefaSaveSession(publisher, baseline.Runs.World, 8, Path.Combine(output, "journal"));
        var request = new UefaSaveRequest(epoch, 1, 8, trace[0].ThreadId, baseline.Runs.World.Token,
            trace[0].PackedDate, 3, "bridge-control");
        var prepared = session.Prepare(request);
        Check(prepared.Checkpoint.ProcessedEvent == 3 && File.Exists(prepared.JournalPath), "pre-save journal freezes complete native export before acknowledgement");
        foreach (var e in trace.Take(5)) Check(session.Observe(e) is null, "no publication before verified final close, event" + e.Kind);
        Check(session.Observe(trace[^1]) is not null, "verified native close publishes bound companion");
        var loaded = UefaCompanionStore.Load(save, career, Exe, Rules);
        var discovered=UefaCompanionStore.LoadMatchedSave(save,Exe,Rules);
        Check(discovered.CareerId==career&&UefaDomainCodec.ReadStoredWorld(discovered).Token==baseline.Runs.World.Token,
            "fresh controller discovers career ID and stored identity only through exact native-byte binding");
        Check(UefaNativeCheckpointBridge.RestoreImage(loaded, baseline.Runs.World).SequenceEqual(partialBytes),
            "hash-bound companion restores exact actual x86 partial-state bytes");
        var newEpoch = Guid.NewGuid();
        var loadedSession = UefaSaveSession.RestoreManagedState(save, career, Exe, Rules, baseline.Runs.World,
            newEpoch, 9, Path.Combine(output, "loaded-journal"));
        Check(loadedSession.Publisher.FreezeAtCheckpoint(newEpoch, 3).Revision == phase.Revision,
            "managed load retains the saved event watermark under a fresh session epoch");
        Refuse(() => UefaNativeCheckpointBridge.RestoreImage(loaded, baseline.Runs.World with { Token = 1 }), "wrong native world refuses restore image");
        Refuse(() => UefaNativeCheckpointBridge.RestoreImage(first, baseline.Runs.World), "missing enhanced native checkpoint refuses resume");
        string changed = Path.Combine(output, "changed.fm");
        using (var file = new FileStream(changed, FileMode.CreateNew)) file.Write(Encoding.UTF8.GetBytes("DIFFERENT_NATIVE_BYTES"));
        UefaCompanionStore.ExportPortable(save, Path.ChangeExtension(changed, ".uefa"), career, Exe, Rules);
        Refuse(() => UefaCompanionStore.Load(changed, career, Exe, Rules), "companion cannot be attached to different native save bytes");
        Refuse(()=>UefaCompanionStore.LoadMatchedSave(changed,Exe,Rules),"career-ID discovery still rejects a companion for different native bytes");

        UefaNativeCheckpointBridge.Publish(publisher, epoch, final.Epoch, 2007, finalBytes);
        var completed = publisher.FreezeAtCheckpoint(epoch, 414); var completedState = UefaDomainCodec.Decode(completed.Frozen.Read(), baseline.Runs.World);
        Check(completedState.Runs.Stages.Length == 18 && completedState.Runs.Stages.All(s => s.Progress == UefaStageProgress.Completed)
            && completedState.Discipline.AppliedFixtures.Length == 396, "all three cup stage chains and396 exact card fixture credits survive typed codec");
        Check(completedState.Draws.Bindings.Length == 138, "all46 frozen bracket seats per cup are projected into qualification bindings");
        Check(completedState.UnknownSections[99].SequenceEqual(new byte[] { 4, 5, 6 })
            && completedState.Runs.Extra!["FutureRunNote"].GetBoolean(), "native publication preserves unknown sections and optional data");
        var finalPublisher = new UefaStatePublisher(newEpoch, completed.Frozen.Read(), baseline.Runs.World, 414);
        UefaNativeCheckpointBridge.Publish(finalPublisher, newEpoch, restoredNative.Epoch, 2007, restoredBytes);
        Check(finalPublisher.FreezeAtCheckpoint(newEpoch, 414).Revision == completed.Revision,
            "same logical state after native restore does not change revision at equal watermark");
        string fullSave = Path.Combine(output, "complete-control.fm");
        using (var file = new FileStream(fullSave, FileMode.CreateNew)) file.Write(Encoding.UTF8.GetBytes("OWNED_COMPLETED_SYNTHETIC_NONPLAYABLE_SAVE"));
        // Storage-only completed fixture; the earlier session test proves the
        // actual journal/receipt path independently for the same image format.
        UefaCompanionStore.CommitCompletedSave(fullSave, completed.Frozen.Read());
        var fullPair = UefaCompanionStore.Load(fullSave, career, Exe, Rules);
        byte[] restoreImage = UefaNativeCheckpointBridge.RestoreImage(fullPair, baseline.Runs.World);
        using (var file = new FileStream(Path.Combine(output, "managed-native-restore.bin"), FileMode.CreateNew)) file.Write(restoreImage);
        Check(restoreImage.SequenceEqual(finalBytes), "396-match complete companion emits exact bytes for independent native restore");
        PrivateBootstrapCases.Run(args[3], Check);
        PrivateSaveMonitorChecks.Run(partialBytes,baseline,args[2],output,Rules,Check);
        using (var file = new FileStream(Path.Combine(output, "RESULT.json"), FileMode.CreateNew))
            JsonSerializer.Serialize(file, new { Status = "PASS_OWNED_X86_TO_MANAGED_COMPANION_NOT_FM", Count = checks.Count, Checks = checks });
        Console.WriteLine("PASS " + checks.Count + " native/managed checkpoint bridge checks; no FM process");
    }

    internal static UefaDomainState Baseline(UefaNativeRuntimeImage image,int season=2007)
    {
        var world = new UefaWorldKey(338370, 0, 2007, 1, new string('A', 64), image.Cups.Select(c => c.Uid).Order().ToArray());
        var stages = new List<UefaStageState>(); var tables = new List<UefaPairTable>(); var fixtures = new List<UefaFixtureState>();
        var coefficients = new List<UefaFrozenTable>(); var seated = new List<UefaSeatedEntrant>();
        foreach (var c in image.Cups)
        {
            var phase = new UefaStageKey(c.Uid, season, 0); stages.Add(new(phase, UefaStageKind.LeaguePhase, UefaStageProgress.Built, c.Slots, Array.Empty<int>()));
            int[] matrix = new int[36 * c.Games];
            for (int day = 0; day < c.Games; day++)
            {
                int matchSlot = 0;
                for (int t = 0; t < 36; t++)
                {
                    int other = Array.IndexOf(c.Slots, c.Seeds.Single(r => r[0] == c.Slots[t])[11 + day]);
                    matrix[day * 36 + t] = (t < other ? 1 : -1) * (other + 1);
                    if (t < other) fixtures.Add(new(new(phase, day, matchSlot++, 1), c.Slots[t], c.Slots[other],
                        new DateOnly(season, 9, 12).AddDays(day * 21), null));
                }
            }
            tables.Add(new(phase, c.Slots, c.Games, matrix));
            coefficients.Add(new(Guid.NewGuid(), UefaRankingPurpose.Draw, UefaRankingEntity.Club, season, season-5, season-1,
                c.Seeds.OrderByDescending(r => r[9]).ThenBy(r => r[10]).Select((r, i) => new UefaRankingRow(i + 1, r[0], r[9])).ToArray()));
            seated.AddRange(c.Slots.Select((uid, i) => new UefaSeatedEntrant(c.Uid, season, i + 1, uid)));
        }
        return new(new(world, stages.ToArray()) { Extra = new() { ["FutureRunNote"] = JsonSerializer.SerializeToElement(true) } },
            new(tables.ToArray(), fixtures.ToArray(), Array.Empty<UefaQualifierBinding>(), Array.Empty<UefaExtraDraw>()),
            new(Array.Empty<UefaCardTotal>(), Array.Empty<UefaMatchKey>()),
            new(coefficients.ToArray(), Array.Empty<UefaHeldSize>(), seated.ToArray(), Array.Empty<UefaTitleholder>()),
            new(Array.Empty<UefaClubPoints>(), Array.Empty<UefaNationPoints>(), Array.Empty<UefaLedgerEntry>()))
            { UnknownSections = new Dictionary<int, byte[]> { [99] = new byte[] { 4, 5, 6 } } };
    }

    private static UefaNativeSaveEvent[] Trace(string path, string save, UefaWorldKey world)
    {
        var trace = new List<UefaNativeSaveEvent>();
        foreach (string line in File.ReadLines(path))
        {
            using var doc = JsonDocument.Parse(line); var r = doc.RootElement;
            if (r.GetProperty("Event").GetString() != "native-save-observation") continue;
            uint U(string n) => r.GetProperty(n).GetUInt32();
            string? S(string n) => r.GetProperty(n).GetProperty("Captured").GetBoolean() ? r.GetProperty(n).GetProperty("Text").GetString() : null;
            int kind = (int)U("Kind");
            trace.Add(new(kind, U("ThreadId"), U("Context"), U("Mode"), U("SavePhase"), S("Source"),
                kind == 5 ? save : kind is 1 or 2 or 4 ? Path.GetFileNameWithoutExtension(save) : S("Target"),
                U("NativeResultRaw"), U("ArchiveReferenceObserved"), world.Token, 0x07D700B4));
            if (trace.Count == 6) break;
        }
        if (!trace.Select(e => e.Kind).SequenceEqual(new[] { 1, 5, 2, 4, 6, 7 })) throw new InvalidDataException("Incomplete retained native trace");
        return trace.ToArray();
    }
}
