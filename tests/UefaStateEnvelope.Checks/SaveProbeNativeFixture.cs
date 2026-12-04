using System;
using System.IO;
using System.Runtime.InteropServices;

internal static class UefaSaveProbeNativeFixture
{
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern IntPtr VirtualAlloc(IntPtr address, UIntPtr size, uint type, uint protection);
    [DllImport("kernel32.dll")] private static extern uint GetCurrentThreadId();
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] private delegate int Invoke();
    public static int Main(string[] args)
    {
        try
        {
            using (var r = new BinaryReader(File.OpenRead(args[0])))
            {
                if (r.ReadInt32() != 0x55454641) throw new Exception("Bad fixture magic");
                int segments = r.ReadInt32();
                for (int i = 0; i < segments; i++)
                {
                    uint address = r.ReadUInt32(); int size = r.ReadInt32(), length = r.ReadInt32();
                    IntPtr wanted = new IntPtr(unchecked((int)address));
                    if (VirtualAlloc(wanted, new UIntPtr((uint)size), 0x3000, 0x40) != wanted)
                        throw new Exception("Allocation failed: " + address.ToString("X"));
                    byte[] bytes = r.ReadBytes(length); Marshal.Copy(bytes, 0, wanted, bytes.Length);
                }
                uint entry = r.ReadUInt32(); int kind = r.ReadInt32(), checks = r.ReadInt32();
                Invoke call = (Invoke)Marshal.GetDelegateForFunctionPointer(new IntPtr(unchecked((int)entry)), typeof(Invoke));
                if (call() != 0) throw new Exception("Invoker failed");
                for (int i = 0; i < checks; i++)
                {
                    uint address = r.ReadUInt32(), expected = r.ReadUInt32();
                    uint actual = unchecked((uint)Marshal.ReadInt32(new IntPtr(unchecked((int)address))));
                    if (actual != expected) throw new Exception("Mismatch at " + address.ToString("X") +
                        ": " + actual.ToString("X") + " != " + expected.ToString("X"));
                }
                uint flags = unchecked((uint)Marshal.ReadInt32(new IntPtr(0x10200020)));
                uint sp = unchecked((uint)Marshal.ReadInt32(new IntPtr(0x10200010)));
                uint original = unchecked((uint)Marshal.ReadInt32(new IntPtr(0x10200040)));
                uint mask = kind == 4 || kind == 7 ? 0x8C5u : 0x8D5u;
                uint expectedFlags = kind == 7 ? 0x246u : kind == 5 ? AddFlags(original - 16u, 8) :
                    kind == 4 && (Marshal.ReadInt32(new IntPtr(0x10200000)) & 255) != 0 ? 0x202u : 0x246u;
                if ((flags & mask) != (expectedFlags & mask)) throw new Exception("Flags changed");
                if (sp != original - (kind == 5 ? 8u : kind == 4 ? 32u : kind == 2 || kind == 7 ? 16u : 12u)) throw new Exception("Stack changed");
                if (kind == 5 && unchecked((uint)Marshal.ReadInt32(new IntPtr(0x10200004))) != original - 4u)
                    throw new Exception("Original LEA ECX,[ESP+4] was not replayed");
                if (kind == 1 && Marshal.ReadInt32(new IntPtr(0x10200000)) != Marshal.ReadInt32(new IntPtr(0x10200044)))
                    throw new Exception("Original MOV EAX, FS:[0] was not replayed");
            }
            Console.WriteLine("PASS actual x86 ABI, registers, flags, stack and observation: " + Path.GetFileName(args[0]));
            return 0;
        }
        catch (Exception e) { Console.Error.WriteLine(e); return 1; }
    }
    private static uint AddFlags(uint first, uint second)
    {
        uint result = unchecked(first + second), flags = 0;
        if (result < first) flags |= 1;
        int parity = 0; for (int i = 0; i < 8; i++) parity ^= (int)(result >> i & 1);
        if (parity == 0) flags |= 4;
        if (((first ^ second ^ result) & 16) != 0) flags |= 16;
        if (result == 0) flags |= 64;
        if ((result & 0x80000000) != 0) flags |= 128;
        if ((~(first ^ second) & (first ^ result) & 0x80000000) != 0) flags |= 2048;
        return flags;
    }
}
