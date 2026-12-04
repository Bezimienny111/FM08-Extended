using System;
using System.Linq;

namespace FmLauncher;

internal sealed record UefaPublishedCheckpoint(Guid RuntimeEpoch, ulong ProcessedEvent,
    Guid Revision, UefaFrozenSnapshot Frozen);

// Authoritative managed mod state: updates publish all five families together.
// Game adapters must send their complete, ordered event stream here. A save
// adapter must capture the required event watermark ON THE GAME THREAD and
// stop native serialization until FreezeAtCheckpoint succeeds. Polling an
// asynchronous diagnostic log is NOT that barrier; it is not installed here.
internal sealed class UefaStatePublisher
{
    private readonly object gate = new();
    private readonly Guid epoch;
    private readonly UefaWorldKey world;
    private UefaFrozenSnapshot current;
    private ulong processedEvent;
    private bool applying;

    internal UefaStatePublisher(Guid runtimeEpoch, UefaStateSnapshot initial,
        UefaWorldKey verifiedWorld, ulong initialEvent = 0)
    {
        if (runtimeEpoch == Guid.Empty) throw new ArgumentException("Runtime epoch is required");
        var owned = new UefaFrozenSnapshot(initial);
        var decoded = owned.Decode(verifiedWorld);
        if (decoded.Runs.NativeCheckpoint is { } native && native.EventWatermark != initialEvent)
            throw new InvalidOperationException("Publisher watermark differs from restored native checkpoint");
        epoch = runtimeEpoch; current = owned; world = decoded.Runs.World; processedEvent = initialEvent;
    }

    internal Guid RuntimeEpoch => epoch;
    // The authenticated envelope owns its season. A controller's original
    // seed year cannot override a later season when a career is reloaded.
    internal int Season { get { lock (gate) return current.Season; } }

    // Adapter inspection only. This does NOT acknowledge a native save request;
    // FreezeAtCheckpoint still requires its exact game-thread event watermark.
    internal UefaPublishedCheckpoint ReadPublished(Guid expectedEpoch)
    {
        lock(gate){
            if(applying||expectedEpoch!=epoch)throw new InvalidOperationException("Wrong publisher inspection lifecycle");
            return new(epoch,processedEvent,current.Revision,current);
        }
    }

    internal void Apply(Guid expectedEpoch, ulong eventNumber, int season,
        Func<UefaDomainState, UefaDomainState> update)
    {
        ArgumentNullException.ThrowIfNull(update);
        lock (gate)
        {
            if (applying || expectedEpoch != epoch || eventNumber != checked(processedEvent + 1))
                throw new InvalidOperationException("Wrong world epoch, duplicate or missing UEFA event");
            applying = true;
            try
            {
                var previous = current.Read();
                // A fresh decoded graph means retained caller references can never
                // mutate either the current or a previously frozen revision.
                var previousState = current.Decode(world);
                if (previousState.Runs.NativeCheckpoint is not null)
                    throw new InvalidOperationException("Native checkpoint state requires complete atomic exports");
                var changed = update(previousState);
                var next = UefaDomainCodec.FreezeCandidate(changed, previous.CareerId, Guid.NewGuid(),
                    season, checked(previous.Sequence + 1), previous.ExecutableSha256, previous.RulesSha256,world);
                var candidate = next.Read(); // Private serialized graph passed complete validation.
                bool same = previous.Season == candidate.Season
                    && previous.Sections.Count == candidate.Sections.Count && previous.Sections.All(p =>
                        candidate.Sections.TryGetValue(p.Key, out var bytes) && bytes.AsSpan().SequenceEqual(p.Value));
                // An unrelated/no-op event advances the observation watermark, but
                // must not create another mod revision for identical native bytes.
                if (!same) current = next;
                processedEvent = eventNumber;
            }
            finally { applying = false; }
        }
    }

    internal UefaPublishedCheckpoint FreezeAtCheckpoint(Guid expectedEpoch, ulong requiredEvent)
    {
        lock (gate)
        {
            if (applying || expectedEpoch != epoch || requiredEvent != processedEvent)
                throw new InvalidOperationException("UEFA events do not match the native save checkpoint");
            return new(epoch, processedEvent, current.Revision, current);
        }
    }

    // Domestic result observations are not cup events. They may add immutable
    // evidence without inventing an event or changing any native checkpoint.
    // This narrowly typed path cannot modify scores, payments or cup state.
    internal int RetainDomesticTables(Guid expectedEpoch,UefaDomesticTableRetention.Observation[] observations)
    {
        ArgumentNullException.ThrowIfNull(observations);
        if(observations.Length>53)throw new InvalidOperationException("Oversized domestic observation batch");
        var detached=System.Text.Json.JsonSerializer.Deserialize<UefaDomesticTableRetention.Observation[]>(
            System.Text.Json.JsonSerializer.SerializeToUtf8Bytes(observations))!;
        lock(gate){
            if(applying||expectedEpoch!=epoch)throw new InvalidOperationException("Wrong domestic publisher lifecycle");
            var previous=current.Read();var state=current.Decode(world);
            var changed=UefaDomesticTableRetention.Merge(state,previous.CareerId,detached);
            if(ReferenceEquals(state,changed))return 0;
            var before=UefaDomesticTableRetention.Read(state,previous.CareerId).Tables.Length;
            var next=UefaDomainCodec.FreezeCandidate(changed,previous.CareerId,Guid.NewGuid(),previous.Season,
                checked(previous.Sequence+1),previous.ExecutableSha256,previous.RulesSha256,world);
            current=next;
            return UefaDomesticTableRetention.Read(changed,previous.CareerId).Tables.Length-before;
        }
    }

    // Unlike Apply's individual-event stream, this accepts a COMPLETE atomic
    // native export captured at a game-thread barrier. It must include every
    // event through its watermark; an asynchronous log is not such a source.
    internal void PublishNativeCheckpoint(Guid expectedEpoch, ulong watermark, int season,
        Func<UefaDomainState, UefaDomainState> project)
    {
        ArgumentNullException.ThrowIfNull(project);
        lock (gate)
        {
            if (applying || expectedEpoch != epoch || watermark < processedEvent)
                throw new InvalidOperationException("Stale native checkpoint or wrong world epoch");
            applying = true;
            try
            {
                var previous = current.Read();
                var changed = project(current.Decode(world));
                if (changed.Runs.NativeCheckpoint is not { } native || native.EventWatermark != watermark)
                    throw new InvalidOperationException("Missing complete native checkpoint");
                var next = UefaDomainCodec.FreezeCandidate(changed, previous.CareerId, Guid.NewGuid(), season,
                    checked(previous.Sequence + 1), previous.ExecutableSha256, previous.RulesSha256,world);
                var candidate = next.Read();
                bool same = previous.Season == candidate.Season && previous.Sections.Count == candidate.Sections.Count
                    && previous.Sections.All(p => candidate.Sections.TryGetValue(p.Key, out var bytes)
                        && bytes.AsSpan().SequenceEqual(p.Value));
                // Equal watermark may introduce the first checkpoint at zero;
                // afterwards it cannot silently replace an existing revision.
                // The previous domain was fully validated before projection.
                // Parse a detached graph of its certified immutable bytes for
                // the equal-watermark guard. Never reuse the graph given to the
                // projector, which may have retained or mutated its references.
                var oldNative = !same && watermark == processedEvent
                    ? current.Decode(world).Runs.NativeCheckpoint : null;
                if (!same && watermark == processedEvent && oldNative is not null)
                {
                    var normalized = changed with { Runs = changed.Runs with { NativeCheckpoint = oldNative } };
                    var compare = UefaDomainCodec.Encode(normalized, previous.CareerId, previous.RevisionId,
                        previous.Season, previous.Sequence, previous.ExecutableSha256, previous.RulesSha256);
                    if (season != previous.Season || !previous.Sections.All(p => compare.Sections.TryGetValue(p.Key,
                        out var body) && body.AsSpan().SequenceEqual(p.Value))
                        || native.NativeSaveDate is null || oldNative.NativeSaveDate is uint oldDate && native.NativeSaveDate < oldDate)
                        throw new InvalidOperationException("Native state changed without a processed event");
                    // Only an actual later save date may change at an equal
                    // cup-event watermark. All five state families stay equal.
                }
                if (!same) current = next;
                processedEvent = watermark;
            }
            finally { applying = false; }
        }
    }
}
