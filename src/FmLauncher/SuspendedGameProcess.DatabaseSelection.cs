namespace FmLauncher;

internal sealed partial class SuspendedGameProcess
{
    // A failed owned launch is left for the user to close. Unlike the legacy
    // Dispose path this releases handles only, even before the first Resume.
    // It does not send WM_CLOSE, terminate, resume or free remote allocations.
    internal void ReleaseHandlesOnly()
    {
        thread.Dispose();
        process.Dispose();
    }

    // Used only on this constructor's fresh suspended child. The launcher must
    // resolve/hash the compatible catalog and reject an empty selection before
    // creating the child. This method does not create/attach/resume/close FM.
    internal GameDatabaseFilterPatch.Installation ApplyDatabaseSelection(
        GameDatabaseCatalog.Selection selection, FileStream verifiedGame, string imageHash)
    {
        if(!imageHash.Equals(MatchRulePatch.SupportedHash,StringComparison.OrdinalIgnoreCase)
            ||selection.Mode is not ("CLASSIC" or "EXT")
            ||selection.Mode=="EXT"&&(selection.XmlPaths.Count==0||selection.ExcludeMatches)
            ||selection.Mode=="CLASSIC"&&!selection.ExcludeMatches)
            throw new LauncherException("UnexpectedGameMemory");
        foreach(var (site,original) in new[]{
            (GameDatabaseFilterPatch.EnumerationCall,GameDatabaseFilterPatch.EnumerationOriginal.ToArray()),
            (GameDatabaseFilterPatch.PreferredCall,GameDatabaseFilterPatch.PreferredOriginal.ToArray())})
        {
            verifiedGame.Position=site-0x400000;
            var actual=new byte[original.Length];verifiedGame.ReadExactly(actual);
            if(!actual.SequenceEqual(original)||!Read(site,original.Length).SequenceEqual(original))
                throw new LauncherException("UnexpectedGameMemory");
        }
        return GameDatabaseFilterPatch.Install(selection.XmlPaths,Read,Write,Allocate,
            (address,size,protection)=>{_ = Protect(address,size,protection);},Flush,Install,selection.ExcludeMatches);

        void Install(uint address,byte[] original,byte[] replacement)
        {
            if(!Read(address,original.Length).SequenceEqual(original))
                throw new LauncherException("UnexpectedGameMemory");
            uint previous=Protect(address,replacement.Length,0x40);
            Write(address,replacement);Protect(address,replacement.Length,previous);Flush(address,replacement.Length);
            if(!Read(address,replacement.Length).SequenceEqual(replacement))
                throw new LauncherException("UnexpectedGameMemory");
        }
    }
}
