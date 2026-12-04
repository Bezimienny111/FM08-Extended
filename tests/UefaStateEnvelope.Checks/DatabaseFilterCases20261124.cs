using System.Text;
using System.Collections.Generic;
using FmLauncher;

internal static class DatabaseFilterCases20261124
{
    private const uint Code=0x10100000, Scratch=0x10200000, State=0x11000000, Context=0x12000000;
    private const uint List=Context, Slots=Context+0x100, Vtable=Context+0x800;
    private const uint Preferred=Code+0x2000, Enumerator=Code+0x3000, Properties=Code+0x3100,
        Find=Code+0x3200, String=Code+0x3300, Release=Code+0x3400, NativePreferred=Code+0x3500, FileCtor=Code+0x3600, Resolve=Code+0x3700, FolderPath=Code+0x3800,
        StringDtor=Code+0x3900, FileDtor=Code+0x3A00, BaseDtor=Code+0x3B00, MainCode=Code+0x4000;

    public static void Main(string[] args)
    {
        string output=Path.GetFullPath(args[0]);
        if(Directory.Exists(output)||File.Exists(output))throw new IOException("Fresh cases directory required");
        Directory.CreateDirectory(output);
        string classic=@"J:\FM08dev\Dane\db\TEST_X49\TEST_X49.xml";
        string ext=@"J:\FM08dev\Dane\db\TEST_X49EXT\TEST_X49EXT.xml";
        Write("zero-native",Array.Empty<string>(),Array.Empty<string>(),Array.Empty<int>());
        Write("off-classic-only",new[]{ext,classic,ext},new[]{classic},new[]{1});
        Write("on-ext-only",new[]{classic,ext,classic},new[]{ext},new[]{1});
        Write("many-stable",new[]{classic,ext,classic},new[]{classic,ext},new[]{0,1,2});
        Write("none-compatible",new[]{classic,ext},Array.Empty<string>(),Array.Empty<int>());
        Write("ascii-case-slash",new[]{classic.ToUpperInvariant().Replace('\\','/')},new[]{classic},new[]{0});
        Write("suffix-is-not-identity",new[]{@"J:\other\TEST_X49EXT\TEST_X49EXT.xml",ext},new[]{ext},new[]{1});
        Write("missing-folder-property",new[]{"",ext},new[]{ext},new[]{1},missingIndex:0);
        Write("overlong-native-path",new[]{"J:\\"+new string('a',1024)+"\\x.xml"},new[]{classic},Array.Empty<int>());
        Write("unknown-list-fails-closed",new[]{classic,ext},new[]{classic},Array.Empty<int>(),unknownList:true);
        Write("negative-count-fails-closed",Array.Empty<string>(),new[]{classic},Array.Empty<int>(),badCount:0xFFFF);
        Write("count-capacity-fails-closed",new[]{classic},new[]{classic},Array.Empty<int>(),badCapacity:0);
        Write("negative-capacity-fails-closed",new[]{classic},new[]{classic},Array.Empty<int>(),badCapacity:0xFFFF);
        Write("different-machine-root",new[]{classic},new[]{classic},Array.Empty<int>(),nativeHostOverride:"OTHER-MACHINE");
        Write("off-preserves-uncataloged-stock",new[]{classic,ext,@"J:\stock\802\802.xml"},new[]{ext},new[]{0,2},excludeMatches:true);
        Write("off-empty-deny-list-keeps-all",new[]{classic,ext},Array.Empty<string>(),new[]{0,1},excludeMatches:true);
        Write("off-all-modern-blocks-rescan",new[]{ext,ext},new[]{ext},Array.Empty<int>(),excludeMatches:true);
        Write("off-unclassified-folder-kept",new[]{"",ext},new[]{ext},new[]{0},missingIndex:0,excludeMatches:true);
        Write("off-suffix-does-not-hide-classic",new[]{@"J:\other\TEST_X49EXT\TEST_X49EXT.xml",ext},new[]{ext},new[]{0},excludeMatches:true);
        Console.WriteLine("Generated 19 owned x86 cases; no FM process access or hook installation");

        void Write(string name,string[] candidates,string[] allow,int[] kept,
            int missingIndex=-1,bool unknownList=false,ushort? badCount=null,ushort? badCapacity=null,string? nativeHostOverride=null,bool excludeMatches=false)
        {
            var targets=new GameDatabaseFilterPatch.NativeTargets(Enumerator,NativePreferred,Properties,Find,String,
                FileCtor,Resolve,FolderPath,StringDtor,FileDtor,BaseDtor,Vtable,Vtable+0x100);
            byte[] payload=new byte[0x10000],context=new byte[0x10000],scratch=new byte[4096];
            byte[] state=GameDatabaseFilterPatch.Data(State,allow,excludeMatches);
            Put(context,0,unknownList?Vtable+4:Vtable);Put(context,4,Slots);
            Put(context,8,badCount??(uint)candidates.Length);Put(context,12,badCapacity??(uint)candidates.Length);
            Put(context,0x800+0x34,Release);
            bool invalid=unknownList||badCount is not null||badCapacity is not null;
            for(int i=0;i<candidates.Length;i++){
                uint variant=Context+0x200+(uint)i*16, text=Context+0x2000+(uint)i*0x1000;
                Put(context,0x100+i*4,variant);Put(context,(int)(variant-Context),(uint)i+1);
                Put(context,(int)(variant-Context)+8,i==missingIndex?0:text);
                int at=(int)(text-Context);Put(context,at,Vtable+0x100);Put(context,at+8,text+0x20);
                string folder=candidates[i].Length==0?"":Path.TrimEndingDirectorySeparator(Path.GetDirectoryName(candidates[i])!);
                if(folder.Length!=0)folder=(nativeHostOverride??Environment.MachineName)+"/"+folder;
                Put(context,at+0x24,(uint)folder.Length);Put(context,at+0x28,text+0x40);
                Encoding.Unicode.GetBytes(folder+"\0").CopyTo(context,at+0x40);
            }
            Copy(Code,GameDatabaseFilterPatch.Build(Code,State,targets,excludeMatches));
            Copy(Preferred,GameDatabaseFilterPatch.BuildPreferred(Preferred,NativePreferred));
            var c=new NativeCode(Enumerator);Inc(c,Scratch+0x40);
            // Native enumerator contract: two cdecl arguments, no caller cleanup.
            c.Emit(0x81,0x7C,0x24,4);c.Dword(List);c.Branch(0x85,"bad");
            c.Emit(0x83,0x7C,0x24,8,1);c.Branch(0x85,"bad");
            c.Emit(0xB8);c.Dword(0xABCD0000u|(badCount??(uint)candidates.Length));c.Emit(0xC3);
            c.Mark("bad");Inc(c,Scratch+0x44);c.Emit(0x31,0xC0,0xC3);Copy(Enumerator,c.Finish());
            c=new NativeCode(Properties);c.Emit(0x8B,0xC1,0xC3);Copy(Properties,c.Finish());
            c=new NativeCode(Find);c.Emit(0x81,0x7C,0x24,4);c.Dword(0x666F6C64);c.Branch(0x85,"bad");
            c.Emit(0x8B,0x41,8,0xC2,4,0);c.Mark("bad");Inc(c,Scratch+0x44);c.Emit(0x31,0xC0,0xC2,4,0);Copy(Find,c.Finish());
            c=new NativeCode(String);c.Emit(0x8B,0xC1,0xC3);Copy(String,c.Finish());
            c=new NativeCode(FileCtor);Inc(c,Scratch+0x4C);c.Emit(0x89,0x0D);c.Dword(Scratch+0x64);
            c.Emit(0x83,0x7C,0x24,4,1);c.Branch(0x85,"bad");c.Emit(0xC7,1);c.Dword(0xAABBCCDD);c.Emit(0x8B,0xC1,0xC2,4,0);
            c.Mark("bad");Inc(c,Scratch+0x44);c.Emit(0xC2,4,0);Copy(FileCtor,c.Finish());
            c=new NativeCode(Resolve);Inc(c,Scratch+0x50);c.Emit(0x83,0x7C,0x24,0x0C,0);c.Branch(0x85,"bad");
            c.Emit(0x8B,0x44,0x24,4,0xC7,0,0,0,0,0,0x8B,0x54,0x24,8,0x89,0x51,0x1C,0xC2,0x0C,0);
            c.Mark("bad");Inc(c,Scratch+0x44);c.Emit(0xC2,0x0C,0);Copy(Resolve,c.Finish());
            c=new NativeCode(FolderPath);Inc(c,Scratch+0x54);c.Emit(0x83,0x7C,0x24,8,1);c.Branch(0x85,"bad");
            c.Emit(0x8B,0x51,0x1C,0x8B,0x44,0x24,4,0x8B,0x0A,0x89,8,0x8B,0x4A,4,0x89,0x48,4,0x8B,0x4A,8,0x89,0x48,8,0xC2,8,0);
            c.Mark("bad");Inc(c,Scratch+0x44);c.Emit(0xC2,8,0);Copy(FolderPath,c.Finish());
            c=new NativeCode(StringDtor);Inc(c,Scratch+0x58);c.Emit(0xC3);Copy(StringDtor,c.Finish());
            c=new NativeCode(FileDtor);Inc(c,Scratch+0x5C);c.Emit(0x81,0x39);c.Dword(0xAABBCCDD);c.Branch(0x84,"done");Inc(c,Scratch+0x44);c.Mark("done");c.Emit(0xC3);Copy(FileDtor,c.Finish());
            c=new NativeCode(BaseDtor);Inc(c,Scratch+0x60);c.Emit(0x8B,0x15);c.Dword(Scratch+0x64);c.Emit(0x83,0xC2,0x24,0x3B,0xCA);c.Branch(0x84,"done");Inc(c,Scratch+0x44);c.Mark("done");c.Emit(0xC3);Copy(BaseDtor,c.Finish());
            c=new NativeCode(Release);c.Emit(0x8B,0x44,0x24,4,0x8B,0x10,0x85,0xD2);c.Branch(0x84,"done");
            c.Emit(0x8B,0x12,0xFF,0x04,0x95);c.Dword(Scratch+0x80);
            c.Emit(0xC7,0,0,0,0,0);c.Mark("done");c.Emit(0xC2,4,0);Copy(Release,c.Finish());
            c=new NativeCode(NativePreferred);Inc(c,Scratch+0x48);
            c.Emit(0x81,0x7C,0x24,8);c.Dword(List);c.Branch(0x85,"bad");
            c.Emit(0xB8);c.Dword(0x12340000);c.Emit(0xC3);c.Mark("bad");Inc(c,Scratch+0x44);c.Emit(0xC3);Copy(NativePreferred,c.Finish());
            c=new NativeCode(MainCode);c.Emit(0x9C,0x60,0x89,0x25);c.Dword(Scratch);
            foreach(var (opcode,value) in new[]{((byte)0xBB,0x11223344u),((byte)0xBE,0x22334455u),((byte)0xBF,0x33445566u),((byte)0xBD,0x44556677u)}){c.Emit(opcode);c.Dword(value);}
            c.Emit(0x6A,1,0x68);c.Dword(List);c.Call(Code);c.Emit(0x83,0xC4,8,0xA3);c.Dword(Scratch+4);
            c.Emit(0x89,0x25);c.Dword(Scratch+8);
            foreach(var (modrm,offset) in new[]{((byte)0x1D,12u),((byte)0x35,16u),((byte)0x3D,20u),((byte)0x2D,24u)}){c.Emit(0x89,modrm);c.Dword(Scratch+offset);}
            c.Emit(0x68);c.Dword(List);c.Emit(0x6A,0);c.Call(Preferred);c.Emit(0x83,0xC4,8,0xA3);c.Dword(Scratch+28);
            c.Emit(0x89,0x25);c.Dword(Scratch+32);
            // Compare ESP values natively so address randomization does not
            // weaken stack checks or require a guessed initial stack address.
            c.Emit(0xA1);c.Dword(Scratch);c.Emit(0x33,0x05);c.Dword(Scratch+8);c.Emit(0x0B,0x05);c.Dword(Scratch+44);
            c.Emit(0xA3);c.Dword(Scratch+36);
            c.Emit(0xA1);c.Dword(Scratch);c.Emit(0x33,0x05);c.Dword(Scratch+32);c.Emit(0xA3);c.Dword(Scratch+40);
            c.Emit(0x61,0x9D,0x31,0xC0,0xC3);Copy(MainCode,c.Finish());
            var checks=new List<(uint,uint)>{(Scratch+4,invalid?0u:(uint)kept.Length),(Scratch+12,0x11223344),(Scratch+16,0x22334455),(Scratch+20,0x33445566),(Scratch+24,0x44556677),(Scratch+36,0),(Scratch+40,0),(Scratch+0x40,1),(Scratch+0x44,0),(State+32,invalid?1u:0)};
            bool nativePreferred=invalid?(badCount??(uint)candidates.Length)!=0:kept.Length!=0;
            checks.Add((Scratch+0x48,nativePreferred?1u:0));checks.Add((Scratch+28,nativePreferred?0x12340000u:0xFFFFu));
            checks.Add((List+8,invalid?(badCount??(uint)candidates.Length):(uint)kept.Length));
            uint resolved=invalid?0u:(uint)(candidates.Length-(missingIndex>=0?1:0));
            foreach(uint offset in new[]{0x4Cu,0x50u,0x54u,0x58u,0x5Cu,0x60u})checks.Add((Scratch+offset,resolved));
            for(int i=0;i<candidates.Length;i++){
                uint expectedSlot=invalid?Context+0x200+(uint)i*16:i<kept.Length?Context+0x200+(uint)kept[i]*16:0;
                checks.Add((Slots+(uint)i*4,expectedSlot));
                checks.Add((Scratch+0x84+(uint)i*4,!invalid&&!kept.Contains(i)?1u:0));
            }
            using var f=new BinaryWriter(File.Open(Path.Combine(output,name+".bin"),FileMode.CreateNew));
            f.Write(0x44424631);f.Write(4);
            foreach(var (at,size,bytes) in new[]{(Code,0x10000,payload),(Scratch,4096,scratch),(State,(state.Length+4095)&~4095,state),(Context,0x10000,context)}){f.Write(at);f.Write(size);f.Write(bytes.Length);f.Write(bytes);}
            f.Write(MainCode);f.Write(checks.Count);foreach(var (at,expected) in checks){f.Write(at);f.Write(expected);}
            void Copy(uint at,byte[] bytes)=>bytes.CopyTo(payload,(int)(at-Code));
        }
    }
    private static void Put(byte[] bytes,int at,uint value)=>BitConverter.GetBytes(value).CopyTo(bytes,at);
    private static void Inc(NativeCode c,uint at){c.Emit(0xFF,0x05);c.Dword(at);}
}
