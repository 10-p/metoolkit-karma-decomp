//Give the MSVC run time's x87 intrinsics (_CIasin, ...) their real convention: argument and result in ST0.
//@category Karma
//
// Runs as a preScript AFTER ParseKarmaHeaders.java, and only for a Karma revision lifted out of an MSVC
// binary (decomp/tools/extract_dll_revision.py): the SDK's gcc objects call libm, never these.
//
// MSVC compiles `asin(x)` to `call __CIasin` with x already on the FPU stack, and the result comes back in
// ST0. No C prototype can say that, so Ghidra types the call from the header (`double _CIasin(double)`), finds
// no stack argument and prints `_CIasin()` — the value the caller loaded is dropped, and the C that follows
// would call asin with garbage. Custom storage puts the parameter where the code leaves it.
//
// Which names: KD_X87_INTRINSICS (comma-separated), default "_CIasin" — the one the lifted MdtSkeletal calls.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.lang.Register;
import java.util.*;

public class KarmaX87Intrinsics extends GhidraScript {
    @Override
    public void run() throws Exception {
        String spec = System.getenv("KD_X87_INTRINSICS");
        if (spec == null || spec.isEmpty()) spec = "_CIasin";
        Register st0 = currentProgram.getRegister("ST0");
        if (st0 == null) { println("KARMAX87: no ST0 register in this language"); return; }
        FunctionManager fm = currentProgram.getFunctionManager();
        int done = 0;
        for (String name : spec.split(",")) {
            for (Symbol sym : currentProgram.getSymbolTable().getSymbols(name.trim())) {
                Function f = fm.getFunctionAt(sym.getAddress());
                if (f == null) {
                    try { f = createFunction(sym.getAddress(), name.trim()); } catch (Exception e) { }
                }
                if (f == null) continue;
                DataType t = Float10DataType.dataType;
                // A named convention, so DumpDecomp's forceCdecl (which rewrites "unknown" to __cdecl and
                // drops custom storage on the way) leaves this function alone. Nothing is on the stack.
                f.setCallingConvention("__stdcall");
                f.setCustomVariableStorage(true);
                f.setReturn(t, new VariableStorage(currentProgram, st0), SourceType.USER_DEFINED);
                ParameterImpl p = new ParameterImpl("x", t, new VariableStorage(currentProgram, st0),
                                                    currentProgram, SourceType.USER_DEFINED);
                f.replaceParameters(Function.FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED, p);
                done++;
            }
        }
        println("KARMAX87: argument and result in ST0 for " + done + " function(s) (" + spec + ")");
    }
}
