// Focused, read-only saved-project export. No import, full analysis, save or cleanup.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;

public class FmUefaFocusedRead extends GhidraScript {
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 3) throw new IllegalArgumentException("output expected-SHA entry...");
        if (!args[1].equalsIgnoreCase(currentProgram.getExecutableSHA256()))
            throw new IllegalArgumentException("Saved program SHA differs from pinned FM08");
        Path out = Paths.get(args[0]); Files.createDirectories(out);
        int transaction = currentProgram.startTransaction("UEFA focused temporary boundaries");
        DecompInterface decompiler = new DecompInterface();
        try {
            for (int i = 2; i < args.length; i++) {
                Address entry = toAddr(Long.parseUnsignedLong(args[i], 16));
                Function function = getFunctionAt(entry);
                if (function == null) {
                    Function containing = getFunctionContaining(entry);
                    if (containing != null)
                        throw new IllegalStateException("Requested entry lies inside " + containing.getEntryPoint());
                    disassemble(entry);
                    function = createFunction(entry, "uefa_research_" + args[i]);
                }
                if (function == null) throw new IllegalStateException("No function at " + entry);
                if (i == 2 && !decompiler.openProgram(currentProgram))
                    throw new IllegalStateException("Cannot initialize decompiler");
                DecompileResults result = decompiler.decompileFunction(function, 60, monitor);
                if (!result.decompileCompleted()) throw new IllegalStateException(result.getErrorMessage());
                String code = "/* SOURCE_SHA256=" + args[1] + " entry=" + entry
                    + " READ_ONLY_TEMPORARY_BOUNDARY_NOT_RUNTIME_ABI */\n" + result.getDecompiledFunction().getC();
                Files.writeString(out.resolve("ram_" + args[i] + ".c"), code, StandardCharsets.UTF_8, StandardOpenOption.CREATE_NEW);
                StringBuilder instructions = new StringBuilder();
                InstructionIterator iterator = currentProgram.getListing().getInstructions(function.getBody(), true);
                while (iterator.hasNext()) { Instruction instruction = iterator.next(); instructions.append(instruction.getAddress()).append(" ").append(instruction).append("\n"); }
                Files.writeString(out.resolve("ram_" + args[i] + ".asm"), instructions.toString(), StandardCharsets.UTF_8, StandardOpenOption.CREATE_NEW);
                println("EXPORTED " + entry + " " + function.getBody().getNumAddresses() + " bytes");
                decompiler.flushCache();
            }
        } finally {
            decompiler.dispose();
            currentProgram.endTransaction(transaction, false); // Never persist temporary boundaries.
        }
    }
}
