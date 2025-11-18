//复杂的指令过滤和分类计数功能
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

#define INCLUDEALLINST
#define NOBRANCHES
#define NOSTACKFRAMEOP
#define ONLYFP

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

VOID countAllInst() {
    std::cout << "call countAllInst" << std::endl;
    fi_all++;}
VOID countCCSInst() {fi_ccs++;}
VOID countSPInst() {fi_sp++;}
VOID countBPInst() { fi_bp++;}


bool mayChangeControlFlow(INS ins){
	if(!INS_HasFallThrough(ins))
		return true;
	int numW = INS_MaxNumWRegs(ins);
	for(int i =0; i < numW; i++){
  	REG reg = INS_RegW(ins, i);
		if(reg == REG_RIP || reg == REG_EIP || reg == REG_IP) // conditional branches
			return true;
	}
	return false;
}

VOID CountInst(INS ins, VOID *v)
{
    // Check if the instruction is a valid target
    if (!isInstFITarget(ins))
        return;



    // Handle instructions that may change control flow
    if (mayChangeControlFlow(ins)) {
        INS_InsertPredicatedCall(
            ins, IPOINT_BEFORE, (AFUNPTR)countCCSInst, IARG_END);
    }
    // Handle stack pointer related instructions
    else if (INS_IsMemoryRead(ins) && INS_MemoryOperandIsStack(ins, 0)) {
        INS_InsertPredicatedCall(
            ins, IPOINT_AFTER, (AFUNPTR)countSPInst, IARG_END);
    }
    // Handle base pointer related instructions
    else if (INS_IsMemoryWrite(ins) && INS_MemoryOperandIsStack(ins, 0)) {
        INS_InsertPredicatedCall(
            ins, IPOINT_AFTER, (AFUNPTR)countBPInst, IARG_END);
    }
    else {
        // Count all other instructions
        INS_InsertPredicatedCall(
            ins, IPOINT_AFTER, (AFUNPTR)countAllInst, IARG_END);
    }
}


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