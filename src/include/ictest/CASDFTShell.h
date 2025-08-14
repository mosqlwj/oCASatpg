// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_SHELL_H

#include <string>
#include "common/Version.h"
#include "CLI11.hpp"
#include "prompt/prompt.hpp"
#include "CLI11.hpp"
#include "drc/DRC.h"
#include "netlist/CellNetlist.h"
#include "netlist/PrimNetlist.h"
#include "pattern/Pattern.h"
#include "simulation/SimEngine.h"
#include "util/Log.h"
#include "atpg/ATPGEngine.h"
#include "fault/SAFList.h"
#include "stil/STILParser.h"
#include "netlist/NetlistManager.h"
#include "learning/StaticLearning.h"
#include "learning/RecursiveLearning.h"
#include "stil/STILGenerator.h"

namespace ictest {
#ifndef CLI11_SHELL_PARSE
#define CLI11_SHELL_PARSE(cli_app, params, include_name) \
    try {                                            \
        (cli_app).parse(params, include_name);\
    } catch (const CLI::ParseError& e) {                 \
    if(e.get_name() == "CallForHelp"){        \
        LOG_INFO("\n{}",(cli_app).help())\
    }else if(e.get_name()== "CallForAllHelp"){\
        LOG_INFO("\n{}",(cli_app).help("", CLI::AppFormatMode::All))\
    }else{                                               \
       LOG_ERROR(std::string("Error: ")+e.what()) \
    }\
        return;                                      \
    }
#endif
const inline std::string_view shell_prompt = "oCAScore >";
const std::string welcome = fmt::format(
        "\n"
        "{title:^{w}}\n"
        "{ver:^{w}}\n"
        "{copyright:^{w}}\n\n",
        fmt::arg("title", fmt::format("CASDFT DFT tool - {}", "oCAScore")),
        fmt::arg("ver", fmt::format("Version {}.{}", ICTEST_ATPG_VER_MAJOR, ICTEST_ATPG_VER_MINOR)),
        fmt::arg("copyright", "Copyright CASTEST"),
        fmt::arg("w", 64));

    class CASDFTShell {
    public:
        CASDFTShell(const std::string &welcome, FILE *in, std::ostream &out,
                                 std::ostream &err){
          ConstructCMD();
          option_ = &m_option_;
        }
        
        CASDFTShell(){
          ConstructCMD();
          option_ = &m_option_;
        }
        
        void ConstructCMD() {
          RegisterInternalMethods();
        }

        void RegisterInternalMethods() {
          std::vector<std::pair<const char *, void (CASDFTShell::*)()>> internal_handles{
                  // atpg flow指令
//          {"help", &CASDFTShell::Help},
                  {"read_vy", &CASDFTShell::ReadVY},
                  {"run_drc", &CASDFTShell::RunDRC},
                  {"run_learning", &CASDFTShell::RunLearning},
                  {"test_four-value_logic_encoding_perf", &CASDFTShell::TestSimValPerf},
                  {"comb_loop_check", &CASDFTShell::CombLoopCheck},
                  {"add_pattern", &CASDFTShell::AddPattern},
                  {"report_pattern", &CASDFTShell::ReportPattern},
                  {"set_fault", &CASDFTShell::SetFault},
                  {"add_fault", &CASDFTShell::AddFault},
                  {"set_atpg", &CASDFTShell::SetATPG},
                  {"run_atpg", &CASDFTShell::RunATPG},
                  {"run_gsim", &CASDFTShell::RunGSim},
                  {"run_fsim", &CASDFTShell::RunFSim},
                  {"pattern_compaction", &CASDFTShell::PatternCompaction},
                  {"dump_eqv_flist", &CASDFTShell::DumpEqvFaultList},
                  {"dump_pattern", &CASDFTShell::DumpPattern},
                  {"dump_scoap", &CASDFTShell::DumpSCOAP},
                  {"dump_stil", &CASDFTShell::DumpStil},
                  // linux系统指令
                  {"ls", &CASDFTShell::ls},
                  {"cd", &CASDFTShell::cd},
                  {"pwd", &CASDFTShell::pwd},
                  {"rm", &CASDFTShell::rm},
                  {"cat", &CASDFTShell::cat},
                  {"head", &CASDFTShell::head},
                  {"tail", &CASDFTShell::tail},
                  {"clear", &CASDFTShell::clear},
                  {"echo", &CASDFTShell::echo},
                  {"which", &CASDFTShell::which},
                  //else linux cmd
                  {"sys", &CASDFTShell::SysCall},
                  //script
                  {"dofile", &CASDFTShell::Dofile},
                  //debug
          };
          for (auto &method: internal_handles) {
            auto f = [this, method]() {
                (this->*method.second)();
            };
            RegisterMethod(method.first, f);
          }
        }



        void RegisterMethod(const std::string &cmd_name, std::function<void()> func) {
          if (cmd_mapping_.find(cmd_name) != cmd_mapping_.end()) {
            LOG_WARN("Cmd {} has been register yet ,now will cover it with new function", cmd_name)
          }
          cmd_mapping_[cmd_name] = std::move(func);
//          prompt_.autocomplete(cmd_name);
        }

        const auto &GetAllMethods() {
          return cmd_mapping_;
        }

        void Call(const std::pair<std::string, std::function<void()>> &methord);
        void RunCMD(const std::string &line);


        void TestSimValPerf();
        void ReadVY();
        void RunDRC();
        void SetFault();
        void AddFault();
        void AddPattern();
        void ReportPattern();
        void SetATPG();
        void BuildSimEngine();
        bool BuildAtpgSystem();
        void RunATPG();
        void DumpEqvFaultList();
        void RunLearning();
        void CombLoopCheck();
        void DumpPattern();
        void RunGSim();
        void RunFSim();
        void DumpSCOAP();
        void DumpStil();
        void PatternCompaction();
        
        // Linux系统指令
        void ls();
        void cd();
        void pwd();
        void rm();
        void cat();
        void head();
        void tail();
        void clear();
        void echo();
        void which();

        void SysCall();
        void Dofile();
        void DumpHistory();

        void DoDumpHistory(const std::string& path);
        bool OpenAndWrite(
                const std::filesystem::path &file_path,
                const std::function<bool(std::ostream &os)> &writter,
                std::_Ios_Openmode write_mode = std::ios_base::out | std::ios_base::trunc)noexcept;
    private:
        /// Shell终端命令行，可以实现从终端或者文件读取指令
//        prompt::Prompt prompt_;
        std::unordered_map<std::string,std::function<void()>> cmd_mapping_;
        /// 命令行字符串
        std::string line_;
        /// 操作指令，比如read_vy
        std::string op_;
        /// 字符流，保存解析的指令及其选项
        std::stringstream iss_;
        ///void quit flag
        bool quit_{false};
        std::vector<std::string> history_;
        struct perf_meta_data {
            std::string function_name_;
            double time{0};
        };
        std::unordered_map<std::string, perf_meta_data> perf_history_;
        double m_time_second_{0};

        NetlistManager netlist_manager_;
        Option m_option_{};
        /// 参数选项
        std::unique_ptr<DRC> drc_{nullptr};
        std::unique_ptr<StaticLearning> static_learning_{nullptr};
        std::unique_ptr<RecursiveLearning> recur_learning_{nullptr};
        std::unique_ptr<SAFList> saf_flist_{nullptr};
        std::unique_ptr<STILParser> stil_parser_{nullptr};
        std::unique_ptr<PatternParser> pat_parser_{nullptr};
        std::unique_ptr<SimEngine> sim_engine_{nullptr};
        std::unique_ptr<ictest::ATPGEngine> atpg_engine_{nullptr};
        Option*  option_{nullptr};
        std::string atpg_flist_dump_path_;
        bool is_collapsed_{false};

        bool report_levelize_{false};
        bool report_event_queue_{false};
        bool report_gsim_{false};
        bool report_fsim_{false};
        bool report_ffr_{false};
        bool report_spop_{false};

        int pattern_per_sim_{64};
    };

}  // namespace ictest

#define ICTEST_SHELL_H

#endif  // ICTEST_SHELL_H
