#include "utils.h"
#include <string>
using std::string;


bool isValidInst(INS ins) {
/**
 * IMPORTANT: This is to make sure fault injections are done at the .text 
 * of the compiled code, instead of at libraries or .init/.fini sections
 */
  if (!RTN_Valid(INS_Rtn(ins))) { // some library instructions do not have rtn !?
    LOG("Invalid RTN " + INS_Disassemble(ins) + "\n");
    return false;
  }

  if(IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "/data/data3/renjie/Anaconda/bin/python3.12"){
    LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
    return false;
  }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "/data/data3/renjie/myvllm/lib/python3.12/site-packages/vllm/_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // } 
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_flashmla_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "/data/data3/renjie/myvllm/lib/python3.12/site-packages/vllm/_moe_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "/data/data3/renjie/myvllm/lib/python3.12/site-packages/vllm/cumem_allocator.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }  
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_vllm_fa2_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_vllm_fa3_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }

  // if (SEC_Name(RTN_Sec(INS_Rtn(ins))) != ".text") {
  //   //LOG("Section: " + SEC_Name(RTN_Sec(INS_Rtn(ins))) + "\n");
  //   return false;
  // }

// rtnname.find("__libc") == 0 ||   libc 函数，如 __libc_start_main
// rtnname.find("_start") == 0 ||   ELF程序的入口点函数
// rtnname.find("call_gmon_start") == 0 ||   profiling相关（gcc生成）
// rtnname.find("frame_dummy") == 0 ||       编译器生成的frame修复函数
// rtnname.find("__do_global") == 0 ||       全局构造器/析构器调用封装
// rtnname.find("__stat") == 0)              stat相关的syscall wrapper

  // std::string rtnname = RTN_Name(INS_Rtn(ins));
  // if (rtnname.find("__libc") == 0 || rtnname.find("_start") == 0 ||
  //     rtnname.find("call_gmon_start") == 0 || rtnname.find("frame_dummy") == 0 ||
  //     rtnname.find("__do_global") == 0 || rtnname.find("__stat") == 0) {
  //   return false;
  // }
  // LOG("Exe " + RTN_Name(INS_Rtn(ins)) + "\n");

	REG reg = INS_RegW(ins, 0);
	if(!REG_valid(reg))
		return false;
  
  return true;
}







// bool isValidInst1(INS ins) {

//   if (!INS_Valid(ins)) return false;

//   IMG img = IMG_Invalid();
//   if (INS_Sec(ins) && SEC_Valid(INS_Sec(ins))) {
//       img = SEC_Img(INS_Sec(ins));
//     }
//   if (!IMG_Valid(img)) return false;
//   string img_name = IMG_Name(img);

//   if (img_name != "/data/data3/renjie/Anaconda/bin/python3.12")
//     return false;


  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "data/data3/renjie/Anaconda/bin/python3.12" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != " _C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_flashmla_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_moe_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "cumem_allocator.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }  
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_vllm_fa2_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }
  // if (IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins))))  != "_vllm_fa3_C.abi3.so" ) {
  //   LOG("Libraries " + IMG_Name(SEC_Img(RTN_Sec(INS_Rtn(ins)))) + "\n");
  //   return false;
  // }


//   REG reg = INS_RegW(ins, 0);
//   if(!REG_valid(reg))
//     return false;
// return true;
// }