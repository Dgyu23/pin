//用于统计目标程序执行过程中各种指令类型的执行次数
#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include "pin.H"

using std::map;
using std::ofstream;
using std::string;
using std::endl;

static UINT64 total_count = 0;
static map<UINT32, UINT64> opcode_count;
static PIN_LOCK pinLock;
ofstream outFile;

VOID CountInstruction(UINT32 opcode) {
    PIN_GetLock(&pinLock, 0);
    total_count++;
    opcode_count[opcode]++;
    PIN_ReleaseLock(&pinLock);
}

VOID Instruction(INS ins, VOID* v) {
    INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)CountInstruction,
                   IARG_UINT32, INS_Opcode(ins),
                   IARG_END);
}

VOID Fini(INT32 code, VOID* v) {
    int pid = getpid();
    string filename = "inscount_" + std::to_string(pid) + ".log";
    outFile.open(filename);

    // 获取进程路径
    char buf[4096];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf)-1);
    string prog = (len != -1) ? string(buf, len) : "unknown";



    outFile << "PID: " << pid << endl;
    outFile << "Program: " << prog << endl;
    outFile << "Total Instructions: " << total_count << endl;
    outFile << "Instruction Breakdown:" << endl;
    outFile << "------------------------" << endl;

    for (auto &entry : opcode_count) {
        string opname = OPCODE_StringShort(entry.first);
        outFile << opname << ": " << entry.second << endl;
    }

    outFile.close();
}

INT32 Usage() {
    std::cerr << "Usage: pin -t <tool.so> -- <target app>" << endl;
    return -1;
}

int main(int argc, char *argv[]) {
    if (PIN_Init(argc, argv)) return Usage();

    PIN_InitSymbols();
    PIN_InitLock(&pinLock);

    INS_AddInstrumentFunction(Instruction, 0);
    PIN_AddFiniFunction(Fini, 0);

    PIN_StartProgram(); // never returns
    return 0;
}
