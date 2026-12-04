global using System;
global using System.Collections.Generic;
using System.IO;
using FmLauncher;

internal static class CompetitionPatchEmitter
{
    public static void Main(string[] args)
    {
        string output = args[0];
        Directory.CreateDirectory(output);
        using (var f = new FileStream(Path.Combine(output, "setup-stub.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildSetupTail(0x10000000, 0x10000100));
        using (var f = new FileStream(Path.Combine(output, "entrant-trampoline.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildEntrantTrampoline(0x10000200));
        using (var f = new FileStream(Path.Combine(output, "entrant-jump.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildEntryJump(UefaCompetitionPatch.EntrantEntry, 0x10000300, 6));
        using (var f = new FileStream(Path.Combine(output, "completion-trampoline.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildCompletionTrampoline(0x10000400));
        using (var f = new FileStream(Path.Combine(output, "completion-jump.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildEntryJump(UefaCompetitionPatch.CompletionEntry, 0x10000500, 7));
        using (var f = new FileStream(Path.Combine(output, "result-trampoline.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildResultTrampoline(0x10000600));
        using (var f = new FileStream(Path.Combine(output, "result-jump.bin"), FileMode.CreateNew))
            f.Write(UefaCompetitionPatch.BuildEntryJump(UefaCompetitionPatch.ResultEntry, 0x10000700, 6));
    }
}
