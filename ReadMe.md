# ReadMe

## 自定义的pin工具

### Mypintool（pin/source/tools/MyPinTool）

#### 1. 迁移pinfi的工具

(1)instcount.cpp/.h

**作用**：对指令进行分类管理

(2)instcategory.cpp/.h

**作用**：对指令进行分类管理（如算术指令、分支指令、内存操作指令等）。

(3)instselector.cpp/.h

**作用**：实现故障注入点的动态选择策略，决定在哪些指令位置注入故障。

(4)fi_cjmp_map.h

**作用**：条件跳转指令（Conditional Jumps）与故障模型的映射关系表。

(5)utils.cpp/.h

**作用**：提供公共工具函数，对指令进行初步筛选，去除掉与目标程序无关的指令。

(6)faultinjection.cpp/.h

**作用：**

- 使用utilis中isValidInst()函数将与程序无关的指令去除；

- 使用instcount的统计结果，计算故障注入的指令的索引值；
- 使用instcategory的统计结果，获取指令目录；
- 使用instselector中的isInstFITarget对故障注入指令进行选择；
- 执行故障注入逻辑。

#### 2.测试用自实现工具(未验证可靠性)

(1)bblcount.cpp

**作用**：对程序连续块计算。

(2)myprocount.cpp 

**作用**：对某一image当中的routine进行计算。与ManualExamples当中imageload.cpp搭配使用。

(3)opcode_count_tool.cpp

**作用**：对程序的指令和该指令执行次数进行统计。

#### 3.makefile.rules写法

(1)cpp程序中无需添加其他头文件

在TEST_TOOL_ROOTS和OBJECT_ROOTS写入该cpp程序名称即可，之后make

(2)cpp程序中需添加其他头文件

举例说明：instcount文件需要添加头文件utils.h，instselector.h

**首先：**先将两个基础模块utils.h，instselector.h按照如下写法写入makefile.rules：

$(OBJDIR)instselector$(OBJ_SUFFIX): instselector.cpp instselector.h
	$(CXX) $(TOOL_CXXFLAGS) $(COMP_OBJ)$@ $<

$(OBJDIR)utils$(OBJ_SUFFIX): utils.cpp utils.h
	$(CXX) $(TOOL_CXXFLAGS) $(COMP_OBJ)$@ $<

**其次：**声明instcount与utils.h，instselector.h之间的关系：

$(OBJDIR)instcategory$(OBJ_SUFFIX): instcategory.cpp utils.h instselector.h
	$(CXX) $(TOOL_CXXFLAGS) $(COMP_OBJ)$@ $<

**最后：**将instcount与utils.h，instselector.h链接起来，写法如下：

$(OBJDIR)instcount$(PINTOOL_SUFFIX): $(OBJDIR)instcount$(OBJ_SUFFIX) $(OBJDIR)utils$(OBJ_SUFFIX) $(OBJDIR)instselector$(OBJ_SUFFIX)
	$(LINKER) $(TOOL_LDFLAGS_NOOPT) $(LINK_EXE)$@ $^ $(TOOL_LPATHS) $(TOOL_LIBS)

#### 4写在最后

时间原因faultinjection模块没有验证其是否正确。

其次，pin针对多进程的程序计数存在一点奇怪的问题，在使用官方提供的计算程序后，能够在vllm上得到两条统计结果，

而在使用pinfi迁移过来的程序计数程序中进行计数只会获得一条统计结果，pin对多进程程序的插桩一些机制我也没弄清楚。

