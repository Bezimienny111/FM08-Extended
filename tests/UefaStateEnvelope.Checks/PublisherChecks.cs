using System;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using FmLauncher;

internal static class UefaPublisherChecks
{
    internal static void Run(UefaDomainState sample, UefaStateSnapshot initial, Action<bool, string> check)
    {
        var epoch = Guid.NewGuid();
        var publisher = new UefaStatePublisher(epoch, initial, sample.Runs.World);
        var original = publisher.FreezeAtCheckpoint(epoch, 0);
        byte[] originalBytes = original.Frozen.CopyEncoded();
        void Refuse(Action action, string name)
        {
            try { action(); }
            catch (Exception error) when (error is InvalidOperationException or InvalidDataException)
            { check(true, name); return; }
            throw new Exception("Accepted: " + name);
        }
        Refuse(() => publisher.FreezeAtCheckpoint(epoch, 1), "save refuses unprocessed native events");
        Refuse(() => publisher.Apply(epoch, 2, 2007, s => s), "missing mod event refused");
        Refuse(() => publisher.Apply(Guid.NewGuid(), 1, 2007, s => s), "old or foreign runtime epoch refused");
        Refuse(() => publisher.FreezeAtCheckpoint(Guid.NewGuid(), 0), "save cannot reuse another loaded world's publisher");

        UefaDomainState? retained = null;
        using var insideUpdate = new ManualResetEventSlim();
        using var releaseUpdate = new ManualResetEventSlim();
        using var freezeCalled = new ManualResetEventSlim();
        var apply = Task.Run(() => publisher.Apply(epoch, 1, 2007, s =>
        {
            var fixture = s.Draws.Fixtures.First(f => f.Result is null && f.Key.Stage.Stage == 2);
            s.Runs.Stages[0] = s.Runs.Stages[0] with { CompletedChainOperations = new[] { 0, 1, 2 } };
            s.Draws.Fixtures[Array.IndexOf(s.Draws.Fixtures, fixture)] = fixture with { Result = new(1, 0) };
            s.Discipline.Totals[0] = s.Discipline.Totals[0] with { Yellow = 3 };
            s = s with {
                Discipline = s.Discipline with { AppliedFixtures = s.Discipline.AppliedFixtures.Append(fixture.Key).ToArray() },
                Seeding = s.Seeding with { Seated = s.Seeding.Seated.Append(new(1301394, 2007, 1, 1001)).ToArray() }
            };
            var club = s.Accounting.Clubs[0];
            s.Accounting.Clubs[0] = club with { MatchMilli = club.MatchMilli + 2000, Matches = club.Matches + 1 };
            s.Accounting.Nations[0] = s.Accounting.Nations[0] with { PointsMilli = 4000 };
            s = s with { Accounting = s.Accounting with { AppliedEvents = s.Accounting.AppliedEvents.Append(
                new(new(UefaLedgerKind.MatchCoefficient, fixture.Key.Stage, fixture.Key, fixture.HomeUid, "LP_WIN_V1"), 2000, 0, "")).ToArray() } };
            retained = s;
            insideUpdate.Set();
            if (!releaseUpdate.Wait(TimeSpan.FromSeconds(10))) throw new TimeoutException("Fixture release missing");
            return s;
        }));
        UefaPublishedCheckpoint after;
        try
        {
            if (!insideUpdate.Wait(TimeSpan.FromSeconds(10))) throw new TimeoutException("Update did not start");
            var freeze = Task.Run(() => { freezeCalled.Set(); return publisher.FreezeAtCheckpoint(epoch, 1); });
            if (!freezeCalled.Wait(TimeSpan.FromSeconds(10))) throw new TimeoutException("Freeze did not start");
            check(!freeze.IsCompleted, "save cannot capture a partially published update");
            releaseUpdate.Set();
            apply.GetAwaiter().GetResult();
            after = freeze.GetAwaiter().GetResult();
        }
        finally { releaseUpdate.Set(); }
        var decoded = UefaDomainCodec.Decode(after.Frozen.Read(), sample.Runs.World);
        check(after.ProcessedEvent == 1 && after.Revision != original.Revision
            && decoded.Runs.Stages[0].CompletedChainOperations.Length == 3
            && decoded.Draws.Fixtures.Count(f => f.Key.Stage.Stage == 2 && f.Result is not null) == 73
            && decoded.Discipline.Totals[0].Yellow == 3 && decoded.Seeding.Seated.Length == 2
            && decoded.Accounting.Clubs[0].Matches == 2 && decoded.Accounting.AppliedEvents.Length == 4,
            "all five families publish together after the complete update");
        retained!.Runs.Stages[0].EntrantUids[0] = 999999;
        check(UefaDomainCodec.Decode(after.Frozen.Read(), sample.Runs.World).Runs.Stages[0].EntrantUids[0] == 1000,
            "retained producer object cannot mutate a published revision");
        check(original.Frozen.CopyEncoded().SequenceEqual(originalBytes), "previous save checkpoint survives later state updates");
        Refuse(() => publisher.Apply(epoch, 1, 2007, s => s), "duplicate event cannot double-count points or awards");
        publisher.Apply(epoch, 2, 2007, s => s);
        check(publisher.FreezeAtCheckpoint(epoch, 2).Frozen.CopyEncoded().SequenceEqual(after.Frozen.CopyEncoded()),
            "no-op events preserve revision and bytes for identical-save binding");
        Refuse(() => publisher.FreezeAtCheckpoint(epoch, 1), "save cannot request a stale event watermark");
        Refuse(() => publisher.Apply(epoch, 3, 2007, s => s with { Runs = s.Runs with {
            World = s.Runs.World with { Token = 999999 } } }), "world change requires a fresh publisher");
        Refuse(() => publisher.Apply(epoch, 3, 2007, s => { s.Draws.Fixtures[0] = s.Draws.Fixtures[0] with { HomeUid = 999999 }; return s; }),
            "invalid update cannot publish corrupt references");
        check(publisher.FreezeAtCheckpoint(epoch, 2).Revision == after.Revision,
            "failed updates preserve the prior revision and event watermark");
        Refuse(() => publisher.Apply(epoch, 3, 2007, s => { publisher.Apply(epoch, 3, 2007, x => x); return s; }),
            "reentrant update cannot overwrite a nested publication");
        publisher.Apply(epoch, 3, 2008, s => s);
        var rollover = publisher.FreezeAtCheckpoint(epoch, 3);
        check(rollover.Frozen.Read().Season == 2008 && rollover.Frozen.Read().Sequence == initial.Sequence + 2,
            "season rollover publishes an explicit season instead of retaining the first year");
        check(original.Frozen.CopyEncoded().SequenceEqual(originalBytes), "season rollover leaves older career checkpoints intact");
    }
}
