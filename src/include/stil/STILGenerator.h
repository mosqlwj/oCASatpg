// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_STILGENERATE_H
#define ICTEST_STILGENERATE_H

#include <string>
#include <fstream>
#include <vector>
#include <sstream>
#include <initializer_list>

#include "pattern/Pattern.h"
#include "netlist/CellNetlist.h"
#include "stil/STILParser.h"

namespace ictest{

    class STILGenerator {
    public:
        /**
         * @brief 设置.stil文件输出路径
         * @param output_path .stil文件输出路径，应以/结尾
         */
        void SetOutputPath(std::string output_path) {
          output_file_path_ = output_path;
        }
        /**
         * @brief 初始化
         * @param primitive_netlist
         * @param stil_parser
         * @param serial_pattern_set
         */
        void Setup(PrimNetlist* primitive_netlist, STILParser* stil_parser,
                   std::vector<Pattern>& serial_pattern_set) {
          pnlist_ = primitive_netlist;
          stil_parser_ = stil_parser;
          serial_pattern_set_ = serial_pattern_set;
        }

        /**
         * @brief 生成.stil文件
         */
        void GenerateSTIL();

    private:
        /**
         * @brief 生成stil版本号
         */
        void GenSTILVerDes();
        /**
         * @brief 生成stil文件说明头块
         */
        void GenSTILHeader();
        /**
         * @brief 生成stil信号块
         */
        void GenSTILSignals();
        /**
         * @brief 生成stil信号组块
         */
        void GenSTILSignalGroups();
        /**
         * @brief 生成单个时序块
         * @param table_name WaveformTable名字
         */
        void GenSTILSingleTiming(std::string table_name);
        /**
         * @brief 时序块
         */
        void GenSTILTiming();
        /**
         * @brief 扫描链结构块
         */
        void GenSTILScanStructures();
        /**
         * @brief PatternBurst
         */
        void GenSTILPatternBurst();
        /**
         * @brief 指定要使用的PatternBurst
         */
        void GenSTILPatternExec();
        /**
         * @brief 单个测试过程块
         */
        void GenSTILSingleProce(const std::string& name, const std::string& w_name);
        /**
         * @brief 测试过程块
         */
        void GenSTILProcedures();
        /**
         * @brief 宏定义块
         */
        void GenSTILMacroDefs();
        /**
         * @brief 测试向量块
         */
        void GenSTILPattern();

    private:
        /**
         * 把sstream_中的字符截断写入file，使每一行不超过STIL_MAX_LINE_LEN
         * @param start_with_str 截断后每行行首字符串
         * @param split_str 需要截断的字符，防止"test_se"类的名称被从中间截断，这里则传入";"，使str在;后被截断
         */
        void ChopStrAndWrite(std::string start_with_str, std::initializer_list<std::string> split_str);

    private:
        /// stil文件中一行最长长度
        const int STIL_MAX_LINE_LEN = 200;
        /// .stil文件输出路径
        std::string output_file_path_;
        /// primitives指针
        PrimNetlist* pnlist_{nullptr};
        /// STILParser指针
        STILParser* stil_parser_{nullptr};
        /// 文件句柄
        std::ofstream file_ofs_;
        /// string stream用于辅助字符串处理
        std::stringstream sstream_;
        /// 向量
        std::vector<Pattern> serial_pattern_set_;
        /// 时钟在pi的位置
        int clk_idx_;
        /// inputs中有约束值的gate的下标
        std::map<int, std::string> gate_idx2val_;
    };

} // namespace ictest

#endif  // ICTEST_STILGENERATE_H
