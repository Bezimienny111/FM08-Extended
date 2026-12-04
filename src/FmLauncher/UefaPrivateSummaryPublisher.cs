using System;
using System.IO;
using System.Linq;
using System.Xml;
using System.Xml.Linq;
namespace FmLauncher;

// Derived display channel only. Invoked at held, authenticated load/annual
// boundaries; never from money polling or every UI paint. No save mutation.
internal sealed class UefaPrivateSummaryPublisher
{
    internal const int HeaderBytes=32,Size=HeaderBytes+UefaAllocationSummaryImage.MaximumBytes;
    private readonly Func<uint,int,byte[]> read;
    private readonly Action<uint,byte[]> write;
    private readonly uint address;
    private readonly UefaAccessList access;
    private readonly Func<bool> polish;
    private uint generation;
    internal UefaPrivateSummaryPublisher(Func<uint,int,byte[]> read,Action<uint,byte[]> write,uint address,
        UefaAccessList access,Func<bool> polish)
    {this.read=read;this.write=write;this.address=address;this.access=access;this.polish=polish;
        var h=read(address,HeaderBytes);
        if(h.Length!=HeaderBytes||U(h,0)!=1||U(h,4)!=Size||h.AsSpan(8).IndexOfAnyExcept((byte)0)>=0)
            throw new InvalidDataException("Summary display channel is not fresh ABI1");}
    private static uint U(byte[] b,int at)=>BitConverter.ToUInt32(b,at);
    internal void Publish(UefaSeedingBook book,uint epoch,uint token,Action assertHeld)
    {
        ArgumentNullException.ThrowIfNull(assertHeld);assertHeld();
        if(epoch==0||token==0||generation>uint.MaxValue-2)throw new InvalidDataException("Invalid summary lifecycle/generation");
        var payload=UefaDisplayBundleImage.Encode(book,access);
        bool isPolish=polish();assertHeld();var old=read(address,HeaderBytes);
        if(old.Length!=HeaderBytes||U(old,0)!=1||U(old,4)!=Size||U(old,8)!=generation)
            throw new InvalidDataException("Summary display publication owner changed");
        uint pending=checked(generation+1),complete=checked(generation+2);
        write(address+8,BitConverter.GetBytes(pending));
        var metadata=new byte[20];BitConverter.GetBytes(epoch).CopyTo(metadata,0);BitConverter.GetBytes(token).CopyTo(metadata,4);
        BitConverter.GetBytes(payload.Length).CopyTo(metadata,8);BitConverter.GetBytes(isPolish?1:0).CopyTo(metadata,12);
        write(address+12,metadata);write(address+HeaderBytes,payload);
        if(!read(address+12,20).AsSpan().SequenceEqual(metadata)||!read(address+HeaderBytes,payload.Length).AsSpan().SequenceEqual(payload)
            ||U(read(address,HeaderBytes),8)!=pending)
            throw new InvalidDataException("Summary display readback failed; publication remains unavailable");
        assertHeld();write(address+8,BitConverter.GetBytes(complete));generation=complete;
    }
    // Same saved FM preference contract as GameLanguageResolver. This private
    // console controller has no Localizer/launcher configuration dependency.
    internal static bool SavedPolish()
    {
        string path=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
            "Sports Interactive","Football Manager 2008","settings","Version 800","current_language.xml");
        try{
            using var stream=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite);
            if(stream.Length>65536)return false;
            using var reader=XmlReader.Create(stream,new XmlReaderSettings{DtdProcessing=DtdProcessing.Prohibit,
                XmlResolver=null,MaxCharactersInDocument=65536,MaxCharactersFromEntities=0});
            var xml=XDocument.Load(reader);if(xml.Root?.Name!="record")return false;
            var names=xml.Root.Elements("string").Where(e=>(string?)e.Attribute("id")=="valu").ToArray();
            return names.Length==1&&string.Equals(((string?)names[0].Attribute("value"))?.Trim(),"polish",StringComparison.OrdinalIgnoreCase);
        }catch(Exception e)when(e is IOException or UnauthorizedAccessException or XmlException or System.Security.SecurityException){return false;}
    }
}
