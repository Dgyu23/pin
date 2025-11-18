//用于在程序分析过程中动态过滤和选择特定类型的指令
#include <iostream>
#include <set>
#include <fstream>
#include "pin.H"
#include <sstream>
using namespace std;

static std::set<string> includeinst;
static std::set<string> excludeinst;
static const string CMP = "cmp";
static const string ALL = "all";
static const string LOAD = "load";
static const string STORE = "store";

static string configfile = "pin.config.instselector.txt";



// 将字符串 line_str 按空白字符（空格、制表符等）切分，存入 line_arr，最多切分 max_count 项
UINT32 Tokenize(const string &line_str, string *line_arr, UINT32 max_count) {
    std::istringstream iss(line_str);
    string token;
    UINT32 count = 0;

    while (iss >> token && count < max_count) {
        line_arr[count++] = token;
    }

    return count;
}


// INS_Mnemonic 函数技术说明
// ​​std::string INS_Mnemonic(INS ins)​​
// ​​功能​​：获取指令助记符的字符串表示形式
// ​​返回值​​：指令操作码的可读字符串（如"MOV"、"CALL"等）


bool _isLoadInst(INS ins) {
  string opcode = INS_Mnemonic(ins);
  //cerr << opcode << endl;

// INS_IsMemoryRead 函数技术说明
// ​​BOOL INS_IsMemoryRead(INS ins)​​
// ​​功能​​：检测指令是否包含内存读取操作
// ​​返回值​​：
// TRUE：指令执行内存读取
// FALSE：指令不涉及内存读取
  return INS_IsMemoryRead(ins) /*and opcode.find("MOV") != string::npos*/;
}

// INS_IsMemoryWrite 函数技术说明
// ​​BOOL INS_IsMemoryWrite(INS ins)​​
// ​​功能​​：检测指令是否包含内存写入操作
// ​​返回值​​：
// TRUE：指令执行内存写入
// FALSE：指令不涉及内存写入
bool _isStoreInst(INS ins) {
  return INS_IsMemoryWrite(ins);  
}

// INS_Valid 函数技术说明
// ​​BOOL INS_Valid(INS x)​​
// ​​功能​​：验证指令对象的有效性
// ​​返回值​​：
// TRUE：有效指令对象
// FALSE：无效指令对象（迭代边界或已释放对象）
// 使用INS_Prev()遍历到函数起始位置
// 使用INS_Next()遍历到函数结束位置
// 动态代码区域中被释放的指令对象
bool _isCmpInst(INS ins) {
  return INS_Valid(INS_Next(ins)) &&
         INS_Category(INS_Next(ins)) == XED_CATEGORY_COND_BR;
}
// INS_Category 函数技术说明
// ​​INT32 INS_Category(INS ins)​​
// ​​功能​​：获取指令的语义分类（比操作码更高层的抽象描述）
// ​​返回值​​：对应XED分类枚举值（定义于xed-category-enum.h）
// 相比操作码（INS_Opcode）提供更高级的语义抽象
// 避免枚举大量具体操作码（如20种条件分支指令统一为XED_CATEGORY_COND_BR）




bool _isCmpIncluded() {
  return includeinst.find(CMP) != includeinst.end() ||
         (includeinst.find(ALL) != includeinst.end() &&
          excludeinst.find(CMP) == excludeinst.end());
}

void configInstSelector() {
  std::ifstream ifs;
  ifs.open(configfile.c_str(), std::ifstream::in);

  if (!ifs.fail()) {
    unsigned line_num = 0;

    while (!ifs.eof()) {
      char line[1000];
      ifs.getline(line, 1000);
      // starting with '#' means comment
      if (line[0] == '#')
        continue;

      string line_str(line);
      string line_arr[100];
      UINT32 num = Tokenize(line_str, line_arr, 100);

      // first line include
      if (line_num == 0) {
        for (UINT32 i = 0; i < num; i++) {
          if (line_arr[i] != "") {
            includeinst.insert(line_arr[i]);
          }
        }
      } else if (line_num == 1) {
        for (UINT32 i = 0; i < num; i++) {
          if (line_arr[i] != "") {
            excludeinst.insert(line_arr[i]);
          }
        }
      }

      line_num++;
    }
    ifs.close();
  } else {
    includeinst.insert(ALL);
  }

// for debug
  // std::cerr << "include " << endl;
  // for (std::set<string>::const_iterator it = includeinst.begin();
  //      it != includeinst.end(); ++it) {
  //   std::cerr << *it << endl;  
  // }
  // std::cerr << "exclude " << endl;
  // for (std::set<string>::const_iterator it = excludeinst.begin();
  //      it != excludeinst.end(); ++it) {
  //   std::cerr << *it << endl;  
  // }
}


bool isInstFITarget(INS ins) {
  bool ret = false;

  // check include
  if (includeinst.find(ALL) != includeinst.end()) {
    ret = true;  
  } else {
    if (includeinst.find(LOAD) != includeinst.end() &&
        _isLoadInst(ins)) {
      ret = true;
    } else if (includeinst.find(STORE) != includeinst.end() &&
              _isStoreInst(ins)) {
      ret = true; 
    } else if (includeinst.find(CATEGORY_StringShort(INS_Category(ins))) != includeinst.end() ||
              includeinst.find(INS_Mnemonic(ins)) != includeinst.end()) {
      ret = true;  
    }
  }

  if (excludeinst.find(LOAD) != excludeinst.end() &&
      _isLoadInst(ins)) {
    ret = false;  
  } else if (excludeinst.find(STORE) != excludeinst.end() &&
             _isStoreInst(ins)) {
    ret = false;  
  } else if (excludeinst.find(CATEGORY_StringShort(INS_Category(ins))) != excludeinst.end() ||
            excludeinst.find(INS_Mnemonic(ins)) != excludeinst.end()) {
    ret = false;  
  }

  // cmp inst is treated differently because cmp inst and other categories are not mutually exclusive
  if (_isCmpIncluded()) {
    if (_isCmpInst(ins))
      ret = true;
  } else {
    if (_isCmpInst(ins))
      ret = false;
  }

// debug
  if (ret) {
    //std::cerr << "instruction to be included " << INS_Disassemble(ins) << endl;
    //LOG("INSTSELECTOR: instruction to be included " + INS_Disassemble(ins) + "\n");
  } else {
    //std::cerr << "instruction to be excluded " << INS_Disassemble(ins) << endl;
  }

  return ret;
}