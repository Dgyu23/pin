#include "utils.h"
#include <string>
using std::string;

bool isValidInst(INS ins) {
/**
 * IMPORTANT: This is to make sure fault injections are done at the .text 
 * of the compiled code, instead of at libraries or .init/.fini sections
 */
  //验证指令所属例程（RTN）有效性
  if (!RTN_Valid(INS_Rtn(ins))) { // some library instructions do not have rtn !?
    // LOG("Invalid RTN " + INS_Disassemble(ins) + "\n");
    return false;
  }
  
  //检查是否主可执行模块
  if (!IMG_IsMainExecutable(SEC_Img(RTN_Sec(INS_Rtn(ins))))) {
    //LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
    return false;
  }

  //检查是否在 .text 代码段
  if (SEC_Name(RTN_Sec(INS_Rtn(ins))) != ".text") {
    //LOG("Section: " + SEC_Name(RTN_Sec(INS_Rtn(ins))) + "\n");
    return false;
  }
  std::string rtnname = RTN_Name(INS_Rtn(ins));

  // if (rtnname != "main") {
  //   return false;
  // }

  if (rtnname.find("__libc") == 0 || rtnname.find("_start") == 0 ||
      rtnname.find("call_gmon_start") == 0 || rtnname.find("frame_dummy") == 0 ||
      rtnname.find("__do_global") == 0 || rtnname.find("__stat") == 0) {
    return false;
  }
  // LOG("Exe " + RTN_Name(INS_Rtn(ins)) + "\n");
  //LOG(INS_Disassemble(ins) + "\n");//打印汇编指令
	REG reg = INS_RegW(ins, 0);
	if(!REG_valid(reg))
		return false;
  
  return true;
}