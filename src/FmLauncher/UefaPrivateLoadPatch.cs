using System;

namespace FmLauncher;

internal static class UefaPrivateLoadPatch
{
    internal const uint Begin=0x00465210,End=0x00466978;
    internal static readonly byte[] BeginOriginal={0x6A,0xFF,0x68,0x98,0x74,0x14,0x01};
    internal static readonly byte[] EndOriginal={0x8B,0x8C,0x24,0x4C,0x0C,0,0};
    internal static byte[] Build(uint address,uint callback,bool begin,uint diagnosticObserver=0)
    {
        if(address<0x10000||address>uint.MaxValue-512||callback<0x10000)throw new ArgumentOutOfRangeException(nameof(address));
        if(diagnosticObserver!=0&&diagnosticObserver<0x10000)throw new ArgumentOutOfRangeException(nameof(diagnosticObserver));
        var c=new NativeCode(address);
        // Begin telemetry invalidates ordinary league snapshots before UEFA
        // starts loading. Return telemetry follows the complete UEFA gate,
        // so no observer advertises a finished load while restoration waits.
        if(begin&&diagnosticObserver!=0)c.Call(diagnosticObserver);
        c.Emit(0x9C,0x60,0xFC);
        if(begin)c.Emit(0x0F,0xB6,0x44,0x24,44,0x50); // mode from original stack+8
        c.Call(callback);if(begin)c.Emit(0x83,0xC4,4);
        c.Emit(0x61,0x9D);
        if(!begin&&diagnosticObserver!=0)c.Call(diagnosticObserver);
        var original=begin?BeginOriginal:EndOriginal;c.Emit(original);
        c.Jump((begin?Begin:End)+(uint)original.Length);return c.Finish();
    }
}
