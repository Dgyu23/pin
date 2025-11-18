# 故障注入工具 (Fault Injection Tool)

基于Intel Pin框架的故障注入分析工具，用于评估程序在硬件故障影响下的可靠性。

## 项目概述

本项目实现了一个完整的故障注入分析框架，能够：
- 统计程序指令执行情况
- 在指定指令位置注入故障
- 分析故障对程序行为的影响
- 生成详细的故障注入报告

## 目录结构

```
fj/
├── README.md                    # 项目说明文档
├── fj.sh                       # 故障注入测试脚本
├── makefile                    # 主Makefile
├── makefile.rules              # 构建规则文件
├── obj-intel64/                # 编译输出目录
│   ├── instcount.so           # 指令计数工具
│   ├── faultinjection.so      # 故障注入工具
│   └── ...
├── 核心模块/
│   ├── instcount.cpp/.h       # 指令计数模块
│   ├── instcategory.cpp/.h    # 指令分类模块
│   ├── instselector.cpp/.h    # 故障注入点选择模块
│   ├── faultinjection.cpp/.h  # 故障注入核心模块
│   ├── utils.cpp/.h           # 工具函数模块
│   └── fi_cjmp_map.h          # 条件跳转故障映射
├── 测试工具/
│   ├── test.c                 # 测试程序源码
│   ├── test                    # 编译后的测试程序
│   ├── test.s                 # 汇编代码
│   └── ...
└── 输出文件/
    ├── fault_injection_results.csv  # 故障注入结果
    ├── output.normal.txt            # 正常程序输出
    ├── output.inject.txt            # 故障注入后输出
    ├── pin.instcount.txt            # 指令计数结果
    └── activation.log               # 激活日志
```

## 核心模块说明

### 1. 指令计数模块 (instcount)
- **功能**: 统计程序执行过程中的指令数量
- **输出**: 生成 `pin.instcount.txt` 文件，包含总指令数统计
- **用途**: 为故障注入提供指令位置索引

### 2. 指令分类模块 (instcategory)
- **功能**: 对指令进行分类管理（算术指令、分支指令、内存操作指令等）
- **用途**: 支持基于指令类型的故障注入策略

### 3. 故障注入点选择模块 (instselector)
- **功能**: 实现故障注入点的动态选择策略
- **用途**: 决定在哪些指令位置注入故障

### 4. 故障注入核心模块 (faultinjection)
- **功能**: 执行实际的故障注入逻辑
- **特性**:
  - 使用 `utils` 中的 `isValidInst()` 函数过滤无关指令
  - 基于 `instcount` 的统计结果计算故障注入位置
  - 使用 `instcategory` 获取指令分类信息
  - 通过 `instselector` 进行故障注入点选择

### 5. 工具函数模块 (utils)
- **功能**: 提供公共工具函数
- **特性**: 对指令进行初步筛选，去除与目标程序无关的指令

### 6. 条件跳转映射 (fi_cjmp_map.h)
- **功能**: 定义条件跳转指令与故障模型的映射关系
- **用途**: 支持针对特定指令类型的故障注入

## 使用方法

### 1. 编译工具

```bash
# 进入项目目录
cd /path/to/pinl/source/tools/fj

# 编译所有工具
make
```

### 2. 运行故障注入测试

```bash
# 使用测试程序运行故障注入
./fj.sh ./test

# 或使用其他程序
./fj.sh /path/to/your/program
```

### 3. 查看结果

故障注入完成后，会生成以下文件：
- `fault_injection_results.csv`: 详细的故障注入结果统计
- `output.normal.txt`: 程序正常运行时的输出
- `output.inject.txt`: 故障注入后的程序输出
- `pin.instcount.txt`: 指令计数统计结果

## 测试程序说明

项目包含一个简单的测试程序 (`test.c`)：

```c
#include <stdio.h>
int x = 10; 
int y = 11; 
int main(){
    int z = 12; 
    for (int i = 0;i < 10;i++){
        z *= x * y;
    }   
    printf("z=%d\n", z);
    return 0;
}
```

该程序执行简单的数学运算，便于观察故障注入的效果。

## 故障注入结果分析

### 结果分类

故障注入会产生三种类型的结果：

1. **程序异常退出 (Crash)**
   - 段错误 (返回值: 139)
   - 总线错误 (返回值: 135)

2. **程序正常运行 (Masked)**
   - 故障被掩盖，程序输出与正常情况相同

3. **静默数据损坏 (SDC - Silent Data Corruption)**
   - 程序正常结束，但输出结果与预期不同

### 结果文件格式

`fault_injection_results.csv` 文件格式：
```
crash_count,sdc_count,masked_count,sdc_ratio
```

其中：
- `crash_count`: 程序崩溃次数
- `sdc_count`: SDC错误次数  
- `masked_count`: 故障被掩盖次数
- `sdc_ratio`: SDC比率 (sdc_count / total_runs)

## 配置参数

### fj.sh 脚本参数

- `total_runs`: 每个注入位置的测试次数 (默认: 20)
- 注入位置范围: 从第9条指令到总指令数
- 测试程序: 通过命令行参数指定

### 故障注入参数

- `-fi_activation`: 激活日志文件
- `-fioption`: 故障注入选项 (all)
- `-fj_instance`: 故障注入位置

## 构建系统

### Makefile 结构

项目使用标准的Pin工具构建系统：

1. **makefile**: 主构建文件，包含Pin框架配置
2. **makefile.rules**: 自定义构建规则，定义：
   - 测试目标 (`TEST_TOOL_ROOTS`)
   - 对象文件 (`OBJECT_ROOTS`)
   - 编译和链接规则

### 依赖关系

```
utils -> instselector
instcount -> utils, instselector
instcategory -> utils, instselector
faultinjection -> utils, instselector, faultinjection.h, fi_cjmp_map.h
```

## 扩展功能

### 其他工具模块

项目还包含一些额外的分析工具：

1. **bblcount**: 基本块计数工具
2. **myprocount**: 例程计数工具
3. **opcode_count_tool**: 操作码计数工具
4. **multi_proc_instr_info**: 多进程指令信息工具

