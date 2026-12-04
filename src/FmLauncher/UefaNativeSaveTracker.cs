using System;
using System.IO;
using System.Text;

namespace FmLauncher;

// The pinned FM08 image uses this exact narrow literal for automatic saves,
// whereas manually entered names use its existing wide/count-prefixed form.
// Never guess an encoding from Unicode text or relax the filename correlation.
internal static class UefaNativeSaveText
{
    internal const uint AutoSaveLiteral = 0x0125B300;
    private const string AutoSave = "auto save";
    private static readonly byte[] AutoSaveBytes = Encoding.ASCII.GetBytes(AutoSave + "\0");
    private static readonly string OldWideCapture = Encoding.Unicode.GetString(AutoSaveBytes);

    internal static string ReadName(Func<uint,int,byte[]> read,uint reference)
    {
        if(reference<0x10000)throw new InvalidDataException("Missing native save name");
        if(reference==AutoSaveLiteral)
        {
            if(!read(reference,AutoSaveBytes.Length).AsSpan().SequenceEqual(AutoSaveBytes))
                throw new InvalidDataException("Pinned automatic-save literal changed");
            return AutoSave;
        }
        byte[] head=read(reference,4);uint packed=BitConverter.ToUInt32(head);
        if(head[0]==1)
        {
            uint count=packed>>8;
            if(count>=UefaSaveProbePatch.MaxPathCharacters)throw new InvalidDataException("Truncated native save name");
            return Encoding.Unicode.GetString(read(reference+4,checked((int)count*2)));
        }
        var text=new StringBuilder();
        for(int i=0;i<UefaSaveProbePatch.MaxPathCharacters;i++)
        {
            char ch=(char)BitConverter.ToUInt16(read(checked(reference+(uint)i*2),2));
            if(ch==0)return text.ToString();text.Append(ch);
        }
        throw new InvalidDataException("Unterminated native save name");
    }

    internal static UefaNativeSaveEvent NormalizeObservation(Func<uint,int,byte[]> read,
        uint targetReference,UefaNativeSaveEvent observation)
    {
        if(observation.Kind is not (1 or 2 or 4)||targetReference!=AutoSaveLiteral)return observation;
        string name=ReadName(read,targetReference);
        if(observation.Target!=OldWideCapture&&observation.Target!=name)
            throw new InvalidDataException("Automatic-save observation differs from its pinned literal");
        return observation with{Target=name};
    }
}

internal sealed record UefaNativeSaveEvent(int Kind, uint ThreadId, uint Context, uint Mode,
    uint Phase, string? Source, string? Target, uint Result, uint ArchiveOrFile,
    uint NativeToken, uint PackedDate);

// No pointers in a receipt: the FILE* is only used for transient correlation.
// This proves the observed native file lifecycle, not snapshot timing, native
// world uniqueness, a valid UEFA domain state or physical power-loss durability.
internal sealed record UefaNativeSaveReceipt(Guid RuntimeEpoch, ulong Transaction,
    string FullPath, uint NativeToken, uint PackedDate);

internal sealed class UefaNativeSaveTracker(Guid runtimeEpoch)
{
    private enum Stage { Prepared, Opened, Finalizing, Released, BeforeClose }
    private sealed class Pending(ulong transaction, UefaNativeSaveEvent first)
    {
        internal ulong Transaction = transaction;
        internal UefaNativeSaveEvent First = first;
        internal Stage Stage;
        internal string? Path;
        internal uint File;
    }
    private Pending? pending;
    private ulong sequence;
    private bool streamRejected;
    private Guid epoch = runtimeEpoch != Guid.Empty ? runtimeEpoch : throw new ArgumentException("Runtime epoch is required");
    internal string? LastRejection { get; private set; }
    internal ulong? PendingTransaction => pending?.Transaction;

    internal void RejectObservationStream(string reason)
    { streamRejected = true; pending = null; LastRejection = reason; }

    internal void ResetWorld(Guid newEpoch)
    {
        if (newEpoch == Guid.Empty || newEpoch == epoch) throw new ArgumentException("A fresh world epoch is required");
        epoch = newEpoch; pending = null; streamRejected = false; LastRejection = null;
    }

    internal UefaNativeSaveReceipt? Observe(UefaNativeSaveEvent e)
    {
        if (streamRejected) return null;
        if (e.Kind == 1)
        {
            pending = null; LastRejection = null;
            if (e.Phase != 0 || e.Context != 0x01911208 || string.IsNullOrWhiteSpace(e.Target))
                return Reject("Unsupported prepare identity or phase");
            pending = new Pending(checked(++sequence), e);
            return null;
        }
        if (pending is not { } p) return null;
        if (e.ThreadId != p.First.ThreadId || e.NativeToken != p.First.NativeToken || e.PackedDate != p.First.PackedDate)
            return Reject("Observation belongs to another thread or world state");
        if (e.Kind is 2 or 4 && e.Context != p.First.Context)
            return Reject("Different native save receiver");
        switch (e.Kind)
        {
            case 5:
                if (p.Stage != Stage.Prepared || e.Mode != 0 || e.Result < 0x10000 || e.Phase != 0
                    || e.Source != "wb" || string.IsNullOrEmpty(e.Target) || !Path.IsPathFullyQualified(e.Target))
                    return Reject("Missing, failed or ambiguous native save open");
                string path;
                try { path = Path.GetFullPath(e.Target); }
                catch (Exception error) when (error is ArgumentException or NotSupportedException or PathTooLongException)
                { return Reject("Invalid native save path"); }
                if (!Path.GetExtension(path).Equals(".fm", StringComparison.OrdinalIgnoreCase)
                    || !Path.GetFileNameWithoutExtension(path).Equals(p.First.Target, StringComparison.OrdinalIgnoreCase))
                    return Reject("Resolved native file does not match the prepared save name");
                p.Path = path; p.File = e.Result; p.Stage = Stage.Opened;
                return null;
            case 2:
                if (p.Stage != Stage.Opened || e.Phase != 37 || e.Mode != 1 || e.ArchiveOrFile == 0
                    || e.Target != p.First.Target) return Reject("Incomplete or cancelled native finalization");
                p.Stage = Stage.Finalizing;
                return null;
            case 4:
                if (p.Stage != Stage.Finalizing || e.Phase != 37 || e.Mode != 1 || e.Result != 0
                    || e.ArchiveOrFile != 0 || e.Target != p.First.Target) return Reject("Native archive release failed");
                p.Stage = Stage.Released;
                return null;
            case 6:
                if (p.Stage != Stage.Released || e.Phase != 37 || e.Mode != 0 || e.ArchiveOrFile != p.File
                    || (e.Result & 0x20) != 0) return Reject("Wrong FILE or a pending CRT write error");
                p.Stage = Stage.BeforeClose;
                return null;
            case 7:
                if (p.Stage != Stage.BeforeClose || e.Phase != 37 || e.Mode != 0 || e.ArchiveOrFile != p.File || e.Result != 0)
                    return Reject("Native file close failed or is unpaired");
                pending = null;
                return new(epoch, p.Transaction, p.Path!, p.First.NativeToken, p.First.PackedDate);
            default:
                return Reject("Unsupported event inside a native save transaction");
        }
    }
    private UefaNativeSaveReceipt? Reject(string reason)
    { pending = null; LastRejection = reason; return null; }
}
