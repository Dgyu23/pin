#include<iostream>
#include<fstream>

#include <set>
#include <map>
#include <string>

#include "pin.H"
#include "utils.h"
#include "instselector.h"

//#include "faultinjection.h"
//#include "commonvars.h"

// #define INCLUDEALLINST
#define NOBRANCHES
//#define NOSTACKFRAMEOP
//#define ONLYFP

using std::cerr;
using std::endl;
using std::ofstream;
using std::string;
using std::ios;

KNOB<string> instcount_file(KNOB_MODE_WRITEONCE, "pintool",
    "o", "pin.instcount.txt", "specify instruction count file name");
	
static UINT64 fi_all = 0;
static UINT64 fi_ccs = 0;
static UINT64 fi_sp = 0;
static UINT64 fi_bp = 0;

VOID countAllInst() {fi_all++;}
VOID countCCSInst() {fi_ccs++;}
VOID countSPInst() {fi_sp++;}
VOID countBPInst() { fi_bp++;}


// Pin calls this function every time a new instruction is encountered
VOID CountInst(INS ins, VOID *v)
{
  if (!isValidInst(ins))
    return;

#ifdef INCLUDEALLINST

// INS_MaxNumWRegs:
// 返回最大写入操作数数量​
// 写入操作数（Write Operands）​​：指一条指令执行时​​被修改的目标寄存器或内存位置​​。
// ​​最大数量（Maximum Number）​​：表示指令可同时写入的操作数上限，由硬件架构或指令集规范决定。

    int numW = INS_MaxNumWRegs(ins), mayChangeControlFlow = 0;

// INS_HasFallThrough：
// 当INS_HasFallThrough(INS)返回TRUE时，表示该指令​​可能​​会执行其"自然"的下一条指令（即内存中紧接着的下一条指令）；
// 返回FALSE时，则表示该指令之后的下一条指令​​通常不会​​被执行。
// 若指令类型基于操作码存在顺序执行路径，则返回 true​

    if(!INS_HasFallThrough(ins))
		mayChangeControlFlow = 1;

// 检查当前指令是否可能改变控制流（即跳转、调用、返回等），方法是看它是否写了 PC 寄存器
// 判断是否是程序计数器寄存器（PC）：
// REG_RIP：x86-64 架构下的指令指针（64位）
// REG_EIP：x86 架构下的指令指针（32位）
// REG_IP：可能是 x86-16 位，或某些抽象名称
// 如果当前指令写入了这些寄存器，说明它可能会修改程序执行的控制流，如：
// 跳转（jmp / je / jne 等）
// 调用（call）
// 返回（ret）
// 甚至是 indirect jump (jmp rax)


// 根据指令是否改变控制流，来选择不同的插桩时机（IPOINT_BEFORE or IPOINT_AFTER），以精确统计或注入控制流/非控制流指令。
// INS_HasFallThrough(ins) 是什么意思？
// true：当前指令执行后会顺序执行下一条指令
// false：说明这是一个控制流终结指令（如 jmp、ret、exit），不会顺序执行下一条


// 条件	                              插桩点	                                      原因
// 是控制流指令（jmp、call、ret）	IPOINT_BEFORE	            在跳转前执行统计/注入逻辑，防止跳转后无法继续执行插桩代码。
// 普通指令	                       IPOINT_AFTER	               可以在执行后安全统计，说明这条指令顺序执行完了，没改变流程。
	for(int i =0; i < numW; i++){
		int  reg = INS_RegW(ins, i);
		if(reg == REG_RIP || reg == REG_EIP || reg == REG_IP) // conditional branches
		{	mayChangeControlFlow = 1; break;}
	}
	if(mayChangeControlFlow) {
		INS_InsertPredicatedCall(
				ins, IPOINT_BEFORE, (AFUNPTR)countAllInst,
				IARG_END);	
		//LOG("No through\n");
	}
	else{
		INS_InsertPredicatedCall(
				ins, IPOINT_AFTER, (AFUNPTR)countAllInst,
				IARG_END);	
// 		LOG("ins SP:" + INS_Disassemble(ins) + "\n"); 
// 		LOG("reg:" + REG_StringShort(reg) +"\n");
		//LOG(numW+"\n"); 
	}
#else

#ifdef NOBRANCHES

  if(INS_IsBranch(ins) || !INS_HasFallThrough(ins)) {
    LOG("instcount: branch/ret inst: " + INS_Disassemble(ins) + "\n");
		return;
  }
#endif

// NOSTACKFRAMEOP must be used together with NOBRANCHES, IsStackWrite 
// has a bug that does not put pop into the list
#ifdef NOSTACKFRAMEOP

  if(INS_IsStackWrite(ins) || OPCODE_StringShort(INS_Opcode(ins)) == "POP") {
    LOG("instcount: stack frame change inst: " + INS_Disassemble(ins) + "\n");    
    return;
  }
#endif

#ifdef ONLYFP
 	int numW = INS_MaxNumWRegs(ins);
  bool hasfp = false;
  for (int i = 0; i < numW; i++){
    if (reg_map.isFloatReg(reg)) {
      hasfp = true;
      break;
    }
  }
  if (!hasfp){
    return;  
  }
#endif

  
// select instruction based on instruction type
if(!isInstFITarget(ins))
    return;

    // LOG("ADD  SUB  " + INS_Disassemble(ins) + "\n");    
INS_InsertPredicatedCall(
			ins, IPOINT_AFTER, (AFUNPTR)countAllInst,
			IARG_END);	
#endif
}

// bool mayChangeControlFlow(INS ins){
// 	REG reg;
// 	if(!INS_HasFallThrough(ins))
// 		return true;
// 	int numW = INS_MaxNumWRegs(ins);
// 	for(int i =0; i < numW; i++){
// 		if(reg == REG_RIP || reg == REG_EIP || reg == REG_IP) // conditional branches
// 			return true;
// 	}
// 	return false;
// }
// This function is called when the application exits
VOID Fini(INT32 code, VOID *v)
{
    // Write to a file since cout and cerr maybe closed by the application
    ofstream OutFile;
    OutFile.open(instcount_file.Value().c_str());
    OutFile.setf(ios::showbase);
    OutFile <<"AllInst:"<< fi_all << endl;
	OutFile <<"CCSavedInst:"<< fi_ccs  << endl;
	OutFile << "SPInst:"<< fi_sp << endl;
    OutFile << "FPInst:"<< fi_bp << endl;
    
	OutFile.close();
}

/* ===================================================================== */
/* Print Help Message                                                    */
/* ===================================================================== */

INT32 Usage()
{
    cerr << "This tool counts the number of dynamic instructions executed" << endl;
    cerr << endl << KNOB_BASE::StringKnobSummary() << endl;
    return -1;
}



int main(int argc, char * argv[])
{
    PIN_InitSymbols();
	// Initialize pin
    if (PIN_Init(argc, argv)) return Usage();

  
  
    configInstSelector();



    // Register Instruction to be called to instrument instructions
    INS_AddInstrumentFunction(CountInst, 0);

    // Register Fini to be called when the application exits
    PIN_AddFiniFunction(Fini, 0);
    
    // Start the program, never returns
    PIN_StartProgram();
    
    return 0;
}