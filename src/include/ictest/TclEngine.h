// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef CASDFT_TCL_ENGINE_H
#define CASDFT_TCL_ENGINE_H
#include <tcl.h>
#include "CASDFTShell.h"
#include "util/StringUtil.h"

namespace ictest {
template<class T, class = std::enable_if_t<std::is_pointer<T>::value>>
using casdft_pointer_owner = T;
 class TclEngine{
 public:
  TclEngine(FILE* in);
  ~TclEngine();

  static std::unique_ptr<TclEngine> GetTclEngine(const std::string &exec_file_path);

  void StartTCL(const std::string& exe_file_path);

  void MainLoop();

  void EvalFile(const std::string& file_path);

  void RegisterMethod(const std::string& func_name,const std::function<void()>& func);
 private:
  static void CStyle2CppString(std::string& ret, int argc,const char** argv) {
     ret.clear();
     for (int i = 0; i < argc; ++i) {
       ret += " " + std::string(argv[i]);
     }
   }

  void InitDFTCoreMethods();

  // must define static methord
  static int TclCallMethod(ClientData clientData, Tcl_Interp* interp, int argc,
                           const char* argv[]);

 private:
  CASDFTShell casdft_shell_;
  prompt::Prompt prompt_;
  std::string curr_cmd_;
  casdft_pointer_owner<FILE*> is_;
  casdft_pointer_owner<Tcl_Interp*> tcl_interp_{nullptr};
  bool quit_flag_{false};
};
}  // namespace ictest
#endif  // CASDFT_TCL_ENGINE_H
