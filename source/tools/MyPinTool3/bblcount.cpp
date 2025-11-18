#include <iostream>
#include <fstream>
#include <unordered_map>
#include "pin.H"

using std::cerr;
using std::endl;
using std::ios;
using std::ofstream;
using std::string;
using std::unordered_map;

// 保存输出文件
ofstream OutFile;

// 每个 BBL 的运行次数统计
static unordered_map<ADDRINT, UINT64> bbl_exec_count;

// 每个 BBL 的基本信息
struct BBLInfo {
    string func_name;
    string img_name;
    ADDRINT bbl_addr;
    ADDRINT offset_in_img;
};

static unordered_map<ADDRINT, BBLInfo> bbl_info_map;

// 记录执行次数
VOID docount(ADDRINT bbl_addr) {
    bbl_exec_count[bbl_addr]++;
}

// 获取基本块的信息
BBLInfo GetBBLInfo(ADDRINT bbl_addr) {
    BBLInfo info;
    info.bbl_addr = bbl_addr;

    IMG img = IMG_FindByAddress(bbl_addr);
    info.img_name = IMG_Valid(img) ? IMG_Name(img) : "UNKNOWN_IMG";
    info.offset_in_img = IMG_Valid(img) ? bbl_addr - IMG_LowAddress(img) : 0;

    RTN rtn = RTN_FindByAddress(bbl_addr);
    info.func_name = RTN_Valid(rtn) ? RTN_Name(rtn) : "UNKNOWN_FUNC";

    return info;
}

// 在每个基本块前插入计数逻辑
VOID Trace(TRACE trace, VOID* v)
{
    for (BBL bbl = TRACE_BblHead(trace); BBL_Valid(bbl); bbl = BBL_Next(bbl)) {
        ADDRINT addr = BBL_Address(bbl);
        if (bbl_info_map.find(addr) == bbl_info_map.end()) {
            bbl_info_map[addr] = GetBBLInfo(addr);
        }

        BBL_InsertCall(
            bbl, IPOINT_BEFORE, (AFUNPTR)docount,
            IARG_ADDRINT, addr,
            IARG_END
        );
    }
}

// 输出 CSV 文件
VOID Fini(INT32 code, VOID* v)
{
    OutFile << "BBL_Address,Function,Image,Offset,ExecCount\n";
    for (const auto& entry : bbl_exec_count) {
        ADDRINT addr = entry.first;
        UINT64 count = entry.second;
        const BBLInfo& info = bbl_info_map[addr];

        OutFile << std::hex << "0x" << addr << ","
                << info.func_name << ","
                << info.img_name << ","
                << "0x" << info.offset_in_img << ","
                << std::dec << count << "\n";
    }
    OutFile.close();
}

// 帮助信息
INT32 Usage()
{
    cerr << "This Pin tool logs each BBL's execution count in CSV format." << endl;
    cerr << KNOB_BASE::StringKnobSummary() << endl;
    return -1;
}

// 支持 -o 参数指定输出文件名
KNOB<string> KnobOutputFile(KNOB_MODE_WRITEONCE, "pintool", "o", "bbl_exec.csv", "Specify CSV output file name");

int main(int argc, char* argv[])
{
    if (PIN_Init(argc, argv)) return Usage();

    OutFile.open(KnobOutputFile.Value().c_str());

    TRACE_AddInstrumentFunction(Trace, 0);
    PIN_AddFiniFunction(Fini, 0);

    PIN_StartProgram(); // never returns

    return 0;
}

