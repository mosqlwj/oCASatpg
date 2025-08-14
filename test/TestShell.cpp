// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#include "gtest/gtest.h"
#include "stil/STILParser.h"
#include "util/Log.h"
#include "ictest/TclEngine.h"


int OriRun(int argc, char** argv) {
//  ictest::Log log;
//  CLI::App cli_app{"CASDFT Shell"};
//  // 终端输入
//  std::string exefile_path;
//  std::string log_path;
//  // CLI解析指令
//  cli_app.add_option("-e, --exefile", exefile_path, "Execute script on startup");
//  cli_app.add_option("-o, --logfile", log_path, "Create logs or messages file");
//  cli_app.allow_extras(true);
//  try {
//    cli_app.parse(argc, argv);
//  } catch (const CLI::ParseError& e) {
//    return cli_app.exit(e);
//  }
//
//  if (!log_path.empty()) {
//    log.Init(log_path);
//  } else {
//    log.Init();
//  }
//
//  std::ifstream ifs;
//  if (!exefile_path.empty()) {
//    ifs.open(exefile_path);
//  }
//  ictest::CASDFTShell cas_shell;
//  LOG_INFO("Start Shell")
//  std::stringstream ss;
//  std::string cmd_line;
//  std::string op;
//  while (true) {
//    op.clear();
//    ss.clear();
//    if (exefile_path.empty()) {
//      std::cout << "casdft_shell> ";
//      std::getline(std::cin, cmd_line);
//    } else {
//      std::getline(ifs, cmd_line);
//    }
//    ss.str(cmd_line);
//    ss >> op;
//    // 空行
//    if (!op.empty()) {
//      if (op == "quit" || op == "exit") {
//        break;
//      } else if (op.find("//") != std::string::npos || op.find("#") != std::string::npos) {
//        continue;
//      } else {
//        if (op == "help") {
//          cas_shell.PrintHelp(cmd_line);
//        } else if (op == "read_vy") {
//          cas_shell.ReadVY(cmd_line);
//        } else if (op == "run_drc") {
//          cas_shell.RunDRC(cmd_line);
//        } else if (op == "set_fault") {
//          cas_shell.SetFault(cmd_line);
//        } else if (op == "add_fault") {
//          cas_shell.AddFault();
//        } else if (op == "add_pattern") {
//          cas_shell.AddPattern(cmd_line);
//        } else if (op == "set_atpg") {
//          cas_shell.SetATPG(cmd_line);
//        } else if (op == "run_atpg") {
//          cas_shell.RunATPG(cmd_line);
//        } else if (op == "dump_eqv_flist") {
//          cas_shell.DumpEqvFaultList(cmd_line);
//        } else if (op == "dump_pattern") {
//          cas_shell.DumpPattern(cmd_line);
//        } else if (op == "run_learning") {
//          cas_shell.RunLearning(cmd_line);
//        } else if (op == "comb_loop_check") {
//          cas_shell.CombLoopCheck(cmd_line);
//        } else if (op == "run_gsim") {
//          cas_shell.RunGSim(cmd_line);
//        } else if (op == "run_fsim") {
//          cas_shell.RunFSim(cmd_line);
//        } else if (op == "dump_scoap") {
//          cas_shell.DumpSCOAP(cmd_line);
//        } else if (op == "pattern_compaction") {
//          cas_shell.PatternCompaction(cmd_line);
//        } else {
//          std::cout << "command error" << std::endl;
//        }
//      }
//    }
//  }
//  log.ShutDown();
  return 0;
}

int TclRun(int argc, char** argv) {
  CLI::App cli_app{"CASDFT Shell"};
  bool flag_version{false};
  // 终端输入
  std::string exefile_path;
  std::string log_path;
  // CLI解析指令
  cli_app.add_flag("-v, --version", flag_version, "Print tool version");
  cli_app.add_option("-e, --exefile", exefile_path, "Execute script on startup");
  cli_app.add_option("-o, --logfile", log_path, "Create logs or messages file");
  cli_app.allow_extras(true);
  try {
    cli_app.parse(argc, argv);
  } catch (const CLI::ParseError& e) {
    return cli_app.exit(e);
  }
  std::ofstream log_of;
  ictest::Log log;

  if (!log_path.empty()) {
    log.Init(log_path);
    log_of.open(log_path);
  } else {
    log.Init("");
  }
  if(flag_version){
    LOG_INFO(fmt::format("CASDFT core Version {}.{}.{} for linux64",
                         ICTEST_ATPG_VER_MAJOR, ICTEST_ATPG_VER_MINOR,
                         ICTEST_ATPG_VER_PATCH))
    return 0;
  }
  auto tcl_engine = ictest::TclEngine::GetTclEngine(exefile_path);
  tcl_engine->StartTCL(exefile_path);
  log.ShutDown();
  return 0;
}

int main(int argc, char** argv) {
//  OriRun(argc, argv);
  TclRun(argc, argv);
}