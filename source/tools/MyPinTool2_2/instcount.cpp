// 复杂的指令过滤和分类计数功能
#include <iostream>
#include <fstream>

#include <set>
#include <map>
#include <string>

#include "pin.H"
#include "utils.h"
#include "instselector.h"

// #include "faultinjection.h"
// #include "commonvars.h"

// #define INCLUDEALLINST
#define NOBRANCHES
// #define NOSTACKFRAMEOP
// #define ONLYFP

using std::cerr;
using std::endl;
using std::ios;
using std::ofstream;
using std::string;

#include <map>
static std::map<ADDRINT, std::string> addr2asm;

KNOB<string> instcount_file(KNOB_MODE_WRITEONCE, "pintool",
                            "o", "pin.instcount.txt", "specify instruction count file name");

static UINT64 fi_all = 0;
static UINT64 fi_ccs = 0;
static UINT64 fi_sp = 0;
static UINT64 fi_bp = 0;

VOID countAllInst(ADDRINT addr)
{
  //std::cerr << addr2asm[addr] << std::endl; // 打印动态执行指令
  //std::cerr << "DYNAMIC(e.jump): " << addr2asm[addr] << std::endl; // 打印动态执行指令
  fi_all++;
}
VOID countCCSInst() { fi_ccs++; }
VOID countSPInst() { fi_sp++; }
VOID countBPInst() { fi_bp++; }

// Pin calls this function every time a new instruction is encountered
VOID CountInst(INS ins, VOID *v)
{
  if (!isValidInst(ins))
    return;
  std::cerr << INS_Disassemble(ins) << std::endl;//打印静态执行指令
  // std::cerr << "STATIC:" + INS_Disassemble(ins) << std::endl;//打印静态执行指令
#ifdef INCLUDEALLINST
  // int numW = INS_MaxNumWRegs(ins), mayChangeControlFlow = 0;


  // if(!INS_HasFallThrough(ins))
  // mayChangeControlFlow = 1;

  // 条件	                              插桩点	                                      原因
  // 是控制流指令（jmp、call、ret）	IPOINT_BEFORE	            在跳转前执行统计/注入逻辑，防止跳转后无法继续执行插桩代码。
  // 普通指令	                       IPOINT_AFTER	               可以在执行后安全统计，说明这条指令顺序执行完了，没改变流程。
  // for(int i =0; i < numW; i++){
  // 	int  reg = INS_RegW(ins, i);
  // 	if(reg == REG_RIP || reg == REG_EIP || reg == REG_IP) // conditional branches
  // 	{	mayChangeControlFlow = 1; break;}
  // }
  if (mayChangeControlFlow)
  {
    INS_InsertPredicatedCall(
        ins, IPOINT_BEFORE, (AFUNPTR)countAllInst,
        IARG_END);
    // LOG("No through\n");
  }
  else
  {
    INS_InsertPredicatedCall(
        ins, IPOINT_AFTER, (AFUNPTR)countAllInst,
        IARG_END);
    // 		LOG("ins SP:" + INS_Disassemble(ins) + "\n");
    // 		LOG("reg:" + REG_StringShort(reg) +"\n");
    // LOG(numW+"\n");
  }
#endif

#ifdef NOBRANCHES

  if (INS_IsBranch(ins) || !INS_HasFallThrough(ins))
  {
    // LOG("instcount: branch/ret inst: " + INS_Disassemble(ins) + "\n");
    return;
  }
#endif

// NOSTACKFRAMEOP must be used together with NOBRANCHES, IsStackWrite
// has a bug that does not put pop into the list
#ifdef NOSTACKFRAMEOP

  if (INS_IsStackWrite(ins) || OPCODE_StringShort(INS_Opcode(ins)) == "POP")
  {
    LOG("instcount: stack frame change inst: " + INS_Disassemble(ins) + "\n");
    return;
  }
#endif

#ifdef ONLYFP
  int numW = INS_MaxNumWRegs(ins);
  bool hasfp = false;
  for (int i = 0; i < numW; i++)
  {
    if (reg_map.isFloatReg(reg))
    {
      hasfp = true;
      break;
    }
  }
  if (!hasfp)
  {
    return;
  }
#endif

  // select instruction based on instruction type
  if (!isInstFITarget(ins))
    return;

  //std::cerr << INS_Disassemble(ins) << std::endl;//打印静态执行指令（除跳转）
  //std::cerr << "Static(e.jump):"+INS_Disassemble(ins) << std::endl;//打印静态执行指令（除跳转）
  // 保存地址到汇编的映射
  addr2asm[INS_Address(ins)] = INS_Disassemble(ins);
  // LOG("ADD  SUB  " + INS_Disassemble(ins) + "\n");
  INS_InsertPredicatedCall(
      ins, IPOINT_AFTER, (AFUNPTR)countAllInst,
      IARG_ADDRINT, INS_Address(ins),
      IARG_END);
}


// This function is called when the application exits
VOID Fini(INT32 code, VOID *v)
{
  // Write to a file since cout and cerr maybe closed by the application
  ofstream OutFile;
  OutFile.open(instcount_file.Value().c_str());
  OutFile.setf(ios::showbase);
  OutFile << "all:" << fi_all << endl;
  // OutFile << "ccs:" << fi_ccs << endl;
  // OutFile << "sp:" << fi_sp << endl;
  // OutFile << "bp:" << fi_bp << endl;
  OutFile.close();
}


INT32 Usage()
{
  cerr << "This tool counts the number of dynamic instructions executed" << endl;
  cerr << endl
       << KNOB_BASE::StringKnobSummary() << endl;
  return -1;
}

int main(int argc, char *argv[])
{
  PIN_InitSymbols();
  // Initialize pin
  if (PIN_Init(argc, argv))
    return Usage();

  configInstSelector();

  // Register Instruction to be called to instrument instructions
  INS_AddInstrumentFunction(CountInst, 0);

  // Register Fini to be called when the application exits
  PIN_AddFiniFunction(Fini, 0);

  // Start the program, never returns
  PIN_StartProgram();

  return 0;
}