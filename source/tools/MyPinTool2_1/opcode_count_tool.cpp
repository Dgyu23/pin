/*
 * Intel Pin Tool: Instruction Type Counter
 * Counts how many times each type of instruction (e.g., MOV, ADD, MUL) is executed.
 */
//用于分析程序执行过程中各类指令的执行频率
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include "pin.H"

using std::ofstream;
using std::cerr;
using std::endl;
using std::map;
using std::string;

map<UINT32, UINT64> opcode_count;
ofstream OutFile;

// Count per-instruction execution
VOID CountInstruction(UINT32 opcode)
{
    opcode_count[opcode]++;
}

// Instrument each instruction
VOID Instruction(INS ins, VOID *v)
{
    UINT32 opcode = INS_Opcode(ins);
    INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)CountInstruction,
                   IARG_UINT32, opcode,
                   IARG_END);
}

// Output results
VOID Fini(INT32 code, VOID *v)
{
    OutFile.open("opcode_count.txt");
    OutFile << "Instruction Type Execution Count:\n";
    OutFile << "----------------------------------\n";
    for (auto &entry : opcode_count)
    {
        string name = OPCODE_StringShort(entry.first);
        OutFile << name << ": " << entry.second << endl;
    }
    OutFile.close();
}

int main(int argc, char *argv[])
{
    if (PIN_Init(argc, argv))
    {
        cerr << "[Pin] Initialization Failed." << endl;
        return 1;
    }

    INS_AddInstrumentFunction(Instruction, 0);
    PIN_AddFiniFunction(Fini, 0);

    PIN_StartProgram();
    return 0;
}
