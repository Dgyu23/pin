#include "pin.H"
#include <cstdio>

// 使用 Pin 的字符串处理宏
#define OUT_FILE_NAME "main_instcount.out"

KNOB<CHAR*> KnobOutputFile(KNOB_MODE_WRITEONCE, "pintool",
    "o", OUT_FILE_NAME, "specify output file name");

FILE* OutFile;
UINT64 main_inst_count = 0;

BOOL IsInMainModule(ADDRINT addr) {
    IMG img = IMG_FindByAddress(addr);
    return IMG_Valid(img) && IMG_IsMainExecutable(img);
}

VOID CountInstruction() { main_inst_count++; }

VOID Instruction(INS ins, VOID *v) {
    if (IsInMainModule(INS_Address(ins))) {
        INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)CountInstruction, IARG_END);
    }
}

VOID Fini(INT32 code, VOID *v) {
    fprintf(OutFile, "Main module instruction count: %llu\n", main_inst_count);
    fclose(OutFile);
}

INT32 Usage() {
    PIN_ERROR("This tool counts instructions only in main executable\n");
    return -1;
}

int main(int argc, char *argv[]) {
    if (PIN_Init(argc, argv)) return Usage();
    
    OutFile = fopen(KnobOutputFile.Value(), "w");
    if (!OutFile) {
        fprintf(stderr, "ERROR: Could not open output file\n");
        return 1;
    }
    
    PIN_InitSymbols();
    INS_AddInstrumentFunction(Instruction, 0);
    PIN_AddFiniFunction(Fini, 0);
    
    PIN_StartProgram();
    return 0;
}