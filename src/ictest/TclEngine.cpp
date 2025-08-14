// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "ictest/TclEngine.h"
#include <ctime>

namespace ictest {
void TclEngine::StartTCL(const std::string& exe_file_path) {
  if (!exe_file_path.empty()) {
    EvalFile(exe_file_path);
  } else {
    MainLoop();
  }
}

std::unique_ptr<TclEngine> TclEngine::GetTclEngine(const std::string &file_path) {
  FILE *is{nullptr};
  if (!file_path.empty() && std::filesystem::exists(file_path)) {
    is = fopen(file_path.c_str(), "r");
  }
  if (is == nullptr) {
    is = stdin;
  }
  auto tcl = std::make_unique<TclEngine>(is);
  return tcl;
}

TclEngine::TclEngine(FILE *in)
        : prompt_{welcome, std::string(shell_prompt), "",//.dftcore_history
                  in, std::cout, std::cerr} {
  is_ = in;
  tcl_interp_ = Tcl_CreateInterp();
  // 初始化TCL解释器
  if (Tcl_Init(tcl_interp_) == TCL_ERROR) {
    LOG_ERROR("Tcl_Init error: {}", Tcl_GetStringResult(tcl_interp_))
    return;
  }
  InitDFTCoreMethods();
  for (const auto& kv : casdft_shell_.GetAllMethods()) {
    prompt_.autocomplete(kv.first);
  }
  prompt_.autocomplete("quit");
  prompt_.autocomplete("exit");
  prompt_.autocomplete("source");
//  prompt_.modify_prompt("Loading>");
}

void TclEngine::RegisterMethod(const std::string& func_name,const std::function<void()>& func) {
    casdft_shell_.RegisterMethod(func_name,func);
    Tcl_CreateCommand(tcl_interp_, func_name.c_str(), TclCallMethod,
                      (ClientData)this, nullptr);
}

void TclEngine::InitDFTCoreMethods() {
  for (const auto& methord : casdft_shell_.GetAllMethods()) {
    Tcl_CreateCommand(tcl_interp_, methord.first.c_str(), TclCallMethod,
                      (ClientData)this, nullptr);
  }
}

bool IsWithinTimePeriod(int start_hour, int start_minute, int end_hour, int end_minute) {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);

    int abs_start_min = start_hour * 60 + start_minute;
    int abs_end_min = end_hour * 60 + end_minute;
    if (abs_start_min >= abs_end_min) {
        return false;
    }
    std::tm local_tm{};
    localtime_r(&now_time,&local_tm);
    int current_min = (local_tm.tm_hour * 60) + local_tm.tm_min;
    return current_min >= abs_start_min && current_min <= abs_end_min;
}
// must define static methord
int TclEngine::TclCallMethod(ClientData clientData, Tcl_Interp* interp,
                             int argc, const char* argv[]) {
    auto* tcl_shell = reinterpret_cast<TclEngine*>(clientData);
    auto& shell = tcl_shell->casdft_shell_;
    CStyle2CppString(tcl_shell->curr_cmd_, argc, argv);
    if (!IsWithinTimePeriod(0, 0, 24, 0)) {
        LOG_WARN("The software is not currently within the available time period.")
        return TCL_OK;
    }
    shell.RunCMD(tcl_shell->curr_cmd_);
    return TCL_OK;
}


void TclEngine::MainLoop() {
  std::stringstream ss;
  std::string op;
  std::string curr_line;
  while (!quit_flag_ && prompt_.readline(curr_line)) {
    op.clear();
    ss.clear();
    ss.str(curr_line);
    // 获取执行指令
    ss >> op;
    // 空行
    if (!op.empty()) {
      if (op == "quit" || op == "exit") {
        quit_flag_ = true;
        return;
      } else {
        auto code=Tcl_Eval(tcl_interp_, curr_line.c_str());
        if(code!=TCL_OK){
          const char* err_msg = Tcl_GetStringResult(tcl_interp_);
          LOG_ERROR("Tcl Error: {} ( line: '{}')", err_msg, curr_line)
          return;
        }
      }
    }
  }
}
void TclEngine::EvalFile(const std::string& file_path) {
  std::cout << welcome << std::endl;
  std::ifstream file(file_path);
  if (!file.is_open() || !file.good()) {
    LOG_ERROR("Can't open file {}", file_path)
    return;
  }
  LOG_INFO("Exec file {} ...", file_path)
  // 一次性读取整个文件内容
  std::stringstream buffer;
  buffer << file.rdbuf();
  std::string script = buffer.str();

  // 统一执行
  int code = Tcl_Eval(tcl_interp_, script.c_str());
  if (code != TCL_OK) {
    const char* err_msg = Tcl_GetStringResult(tcl_interp_);
    LOG_ERROR("Tcl Error: {}\n(in file '{}')", err_msg, file_path);
    return;
  }
//  std::string cmd;
//  while (std::getline(file, cmd)) {
//    if (cmd.empty()) {
//      continue;
//    }
//    auto comment_pos = cmd.find('#');
//    if (comment_pos != std::string::npos) {
//      cmd.resize(comment_pos);
//    }
////    LOG_INFO("{}", cmd)
//    if (cmd == "quit" || cmd == "exit") {
//      quit_flag_ = true;
//      return;
//    } else {
//      auto code=Tcl_Eval(tcl_interp_, cmd.c_str());
//      if(code!=TCL_OK){
//        const char* err_msg = Tcl_GetStringResult(tcl_interp_);
//        LOG_ERROR("Tcl Error: {} \n(in file '{}', line: '{}')", err_msg, file_path, cmd)
//        return;
//      }
//    }
//  }
}
TclEngine::~TclEngine() {
  Tcl_DeleteInterp(tcl_interp_);
  if (is_ && is_ != stdin && is_ != stderr && !ferror(is_)) {
    fclose(is_);
  }
}

}  // namespace ictest