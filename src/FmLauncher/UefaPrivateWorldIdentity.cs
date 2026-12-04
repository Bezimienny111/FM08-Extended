using System;
using System.IO;
using System.Linq;
using System.Text.Json;

namespace FmLauncher;

internal static class UefaPrivateWorldIdentity
{
    private const string Scheme="FM08_UEFA_PRIVATE_REGISTRATION_V1";
    private static readonly int[] Cups={1301394,1301396,99000001};
    // Created* is the actual date our mod world was first registered, read at
    // the first save gate. It is NOT an inferred original FM career birth date.
    // Marker1 identifies this mod identity scheme, not an unverified FM byte.
    internal static UefaWorldKey Register(UefaSaveRequest request,string databaseSourceSha256)
        =>Register(request.NativeToken,request.PackedDate,databaseSourceSha256);
    internal static UefaWorldKey Register(uint nativeToken,uint packedDate,string databaseSourceSha256)
        =>new(nativeToken,(ushort)packedDate,(ushort)(packedDate>>16),1,
            databaseSourceSha256,Cups.ToArray()) { Extra=new(){["IdentityScheme"]=JsonSerializer.SerializeToElement(Scheme)} };
    internal static UefaWorldKey Current(UefaWorldKey? registration,UefaSaveRequest request,string databaseSourceSha256)
        =>Current(registration,request.NativeToken,request.PackedDate,databaseSourceSha256);
    internal static UefaWorldKey Current(UefaWorldKey? registration,uint nativeToken,uint packedDate,string databaseSourceSha256)
        =>registration is null?Register(nativeToken,packedDate,databaseSourceSha256):registration with {
            Token=nativeToken,DatabaseSha256=databaseSourceSha256,CompetitionUids=Cups.ToArray() };

    // Caller first obtains the exact native-byte-bound companion through the
    // store. Its registration facts remain authoritative; native token/current
    // date and configured source/rules binding must then match the loaded world.
    internal static UefaWorldKey VerifyLoaded(UefaDomainState saved,uint nativeToken,uint currentDate,string databaseSourceSha256)
    {
        var w=saved.Runs.World;
        if(w.Extra is null||!w.Extra.TryGetValue("IdentityScheme",out var scheme)||scheme.GetString()!=Scheme
            ||w.Marker!=1||w.Token!=nativeToken||!w.CompetitionUids.SequenceEqual(Cups)
            ||!w.DatabaseSha256.Equals(databaseSourceSha256,StringComparison.OrdinalIgnoreCase)
            ||saved.Runs.NativeCheckpoint?.NativeSaveDate!=currentDate)
            throw new InvalidDataException("Loaded native world/date does not match its registered UEFA companion");
        return w;
    }
}
