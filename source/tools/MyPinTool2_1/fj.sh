#!/bin/bash

# 参数1：测试程序路径
testprog=$1

# 先运行instcount.so，生成 pin.instcount.txt
../../../pin -t obj-intel64/instcount.so -- "$testprog" > /dev/null 2>&1

# 从 pin.instcount.txt 读取 all 字段作为总指令数
total_inst=$(grep "^all:" pin.instcount.txt | head -1 | cut -d':' -f2)

echo "总指令数: $total_inst"

# 程序正常运行结果
$testprog > output.normal.txt

# 初始化计数器
crush=0
sdc=0
masked=0
total_runs=20
timeout_count=0
csv_file="fault_injection_results.csv"

# 生成随机数数组
# random_positions=($(shuf -i 9-"$total_inst" -n 10))

# for ((pos=9; pos<=total_inst; pos++)); do
# for pos in "${random_positions[@]}"; do
for ((pos=9; pos<=total_inst; pos++)); do
    echo "==== 注入位置: $pos ===="

    # 每个位置注入 20 次故障
    for ((i=1; i<=total_runs; i++)); do
        echo "注入次数: $i"
        # 运行 Pintool 并捕获输出和返回值
        timeout 120s ../../../pin -t obj-intel64/faultinjection.so -fi_activation activation.log -fioption all -fj_instance $pos -- "$testprog" > ./ModMult/output_"$pos"_"$i".inject.txt
        # ../../../pin -t obj-intel64/faultinjection.so -fi_activation activation.log -fioption all -fj_instance $pos -- "$testprog" > output.inject.txt
        ret=$?
        # 检查返回值和错误输出
        if [ $ret -eq 124 ]; then
            echo "[TIMEOUT] 程序执行超时，跳过本次注入"
            rm ./ModMult/output_"$pos"_"$i".inject.txt
            ((timeout_count++))
            continue  # 跳过本次循环，执行下一次注入
        elif [ $ret -ne 0 ]; then
            echo "[FI] 程序异常退出，返回值：$ret"
            rm ./ModMult/output_"$pos"_"$i".inject.txt
            ((crush++))
        elif diff ./ModMult/output_"$pos"_"$i".inject.txt output.normal.txt > /dev/null; then
            echo "程序正常运行"
            rm ./ModMult/output_"$pos"_"$i".inject.txt
            ((masked++))
        else
            echo "程序发生SDC错误"
            first_line=$(head -n 1 ./ModMult/output_"$pos"_"$i".inject.txt)
            read -r a b c <<< "$first_line"
            if [ -n "$a" ] && [ -n "$b" ] && [ -n "$c" ]; then
                if [ "$a" != "$b" ] && [ "$c" = "0" ]; then
                    echo "检出错误($a $b $c)"
                    rm ./ModMult/output_"$pos"_"$i".inject.txt

                elif [ "$a" != "$b" ] && [ "$c" = "1" ]; then
                    echo "未检出错误($a $b $c)"

                elif [ "$a" = "$b" ] && [ "$c" = "0" ]; then
                    echo "没有错误误判($a $b $c)"

                elif [ "$a" = "$b" ] && [ "$c" = "1" ]; then
                    echo "完全正确($a $b $c)"
                    rm ./ModMult/output_"$pos"_"$i".inject.txt
                fi
            else
                echo "第一行的元素数量不是 3"
            fi
            ((sdc++))
        fi
    done
    # 计算 SDC 比率
    sdcratio=$(echo "scale=4; $sdc/$total_runs" | bc)
    
    # 将结果写入 CSV 文件
    echo "$crush,$sdc,$masked,$sdcratio" >> "$csv_file"
    
    # 重置计数器，以便下一个位置使用
    crush=0
    sdc=0
    masked=0
    timeout_count=0
done

#TODO SDC错误检测
#TODO 注入失败处理