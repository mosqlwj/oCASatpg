// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#include "stil/STILGenerator.h"

using namespace ictest;

void STILGenerator::GenerateSTIL() {
  std::string output_path = output_file_path_;
  if (access(output_file_path_.c_str(), F_OK) == -1) {
    mkdir(output_file_path_.c_str(), S_IRWXO | S_IRWXG | S_IRWXU);
  }
  if (output_path[output_path.size() - 1] != '/') {
    output_path += '/';
  }
  file_ofs_.open(output_path + pnlist_->GetTopModuleName() + ".stil", std::ios::out);
  GenSTILVerDes();
  GenSTILHeader();
  GenSTILSignals();
  GenSTILSignalGroups();
  GenSTILTiming();
  GenSTILScanStructures();
  GenSTILPatternBurst();
  GenSTILPatternExec();
  GenSTILProcedures();
  GenSTILMacroDefs();
  GenSTILPattern();
  file_ofs_.close();
}

void STILGenerator::GenSTILVerDes() {
  file_ofs_ << R"(STIL 1.0 { Design 2005; })";
}

void STILGenerator::GenSTILHeader() {
  file_ofs_ << R"(
Header {
  Title "  TetraMAX(R)  R-2020.09-i20200826_212051 STIL output";
  Date "Wed Dec  8 04:23:16 2021";
  Source "Minimal STIL for design `)"
            << pnlist_->GetTopModuleName() << R"('";
  History {
    Ann {*  Incoming_Date "Wed Nov 10 21:36:55 2021"  *}
    Ann {*  Incoming_Src "DFT Compiler R-2020.09-SP1"  *}
  }
})" << std::endl;
}

void STILGenerator::GenSTILSignals() {
  file_ofs_ << "Signals {" << std::endl;
  sstream_.clear();

  std::unordered_set<int> scan_gate_id;
  // 获取scanIn和scanOut gate
  for (auto scan_chain : pnlist_->ScanChains()) {
    scan_gate_id.insert(scan_chain->GetScanInGate()->GetGId());
    scan_gate_id.insert(scan_chain->GetScanOutGate()->GetGId());
  }
  for (auto gptr : pnlist_->GetPIGates()) {
    sstream_ << "\"" << gptr->GetInstName() << "\" ";
    if (scan_gate_id.find(gptr->GetGId()) != scan_gate_id.end()) {
      sstream_ << "In { ScanIn; } ";
    } else {
      sstream_ << "In; ";
    }
  }
  for (auto gptr : pnlist_->GetPOGates()) {
    sstream_ << "\"" << gptr->GetInstName() << "\" ";
    if (scan_gate_id.find(gptr->GetGId()) != scan_gate_id.end()) {
      sstream_ << "Out { ScanOut; } ";
    } else {
      sstream_ << "Out; ";
    }
  }

  ChopStrAndWrite("  ", {"; ", "} "});
  file_ofs_ << std::endl;

  file_ofs_ << "}" << std::endl;
}

void STILGenerator::GenSTILSignalGroups() {
  file_ofs_ << "SignalGroups {" << std::endl;

  // pi
  sstream_.str("");
  sstream_ << R"(  "_pi" = ')";
  bool is_first = true;
  for (auto gptr : pnlist_->GetPIGates()) {
    if (!is_first) {
      sstream_ << " + ";
    } else {
      is_first = false;
    }
    sstream_ << "\"" << gptr->GetInstName() << "\"";
  }
  sstream_ << "\';";
  ChopStrAndWrite("  ", {"+"});
  file_ofs_ << std::endl;

  // in
  sstream_.str("");
  sstream_ << R"(  "_in" = ')";
  is_first = true;
  for (auto gptr : pnlist_->GetPIGates()) {
    if (!is_first) {
      sstream_ << " + ";
    } else {
      is_first = false;
    }
    sstream_ << "\"" << gptr->GetInstName() << "\"";
  }
  sstream_ << "\';";
  ChopStrAndWrite("  ", {"+"});
  file_ofs_ << std::endl;


  // all_inputs
  sstream_.str("");
  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    sstream_ << R"(  "all_inputs" = ')";
  } else {
    sstream_ << R"(  "_default_In_Timing_" = ')";
  }
  is_first = true;
  for (auto gptr : pnlist_->GetPIGates()) {
    if (!is_first) {
      sstream_ << " + ";
    } else {
      is_first = false;
    }
    sstream_ << "\"" << gptr->GetInstName() << "\"";
  }
  sstream_ << "\';";
  ChopStrAndWrite("  ", {"+"});
  file_ofs_ << std::endl;

  // _po
  sstream_.str("");
  sstream_ << R"(  "_po" = ')";
  is_first = true;
  for (auto gptr : pnlist_->GetPOGates()) {
    if (!is_first) {
      sstream_ << " + ";
    } else {
      is_first = false;
    }
    sstream_ << "\"" << gptr->GetInstName() << "\"";
  }
  sstream_ << "\';";
  ChopStrAndWrite("  ", {"+"});
  file_ofs_ << std::endl;

  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    // _si
    sstream_.str("");
    sstream_ << R"(  "_si" = ')";
    is_first = true;
    for (auto scan_chain : pnlist_->ScanChains()) {
      if (!is_first) {
        sstream_ << " + ";
      } else {
        is_first = false;
      }
      sstream_ << "\"" << scan_chain->GetScanInGate()->GetInstName() << "\"";
    }
    sstream_ << "\' { ScanIn; }";
    ChopStrAndWrite("  ", {"+"});
    file_ofs_ << std::endl;
  }

  // all_outputs
  sstream_.str("");
  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    sstream_ << R"(  "all_outputs" = ')";
  } else {
    sstream_ << R"(  "_default_Out_Timing_" = ')";
  }
  is_first = true;
  for (auto gptr : pnlist_->GetPOGates()) {
    if (!is_first) {
      sstream_ << " + ";
    } else {
      is_first = false;
    }
    sstream_ << "\"" << gptr->GetInstName() << "\"";
  }
  sstream_ << "\';";
  ChopStrAndWrite("  ", {"+"});
  file_ofs_ << std::endl;

  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    // all_ports
    sstream_.str("");
    sstream_ << R"(  "all_ports" = '"all_inputs" + "all_outputs"';)";
    ChopStrAndWrite("  ", {});
    file_ofs_ << std::endl;

    // _clk
    sstream_.str("");
    sstream_ << R"(  "_clk" = ')";
    is_first = true;
    for (const auto& clk_pair : stil_parser_->CLK2Offstate()) {
      if (!is_first) {
        sstream_ << " + ";
      } else {
        is_first = false;
      }
      sstream_ << "\"" << clk_pair.first << "\"";
    }
    sstream_ << "\';";
    ChopStrAndWrite("  ", {"+"});
    file_ofs_ << std::endl;

    // _so
    sstream_.str("");
    sstream_ << R"(  "_so" = ')";
    is_first = true;
    for (auto scan_chain : pnlist_->ScanChains()) {
      if (!is_first) {
        sstream_ << " + ";
      } else {
        is_first = false;
      }
      sstream_ << "\"" << scan_chain->GetScanOutGate()->GetInstName() << "\"";
    }
    sstream_ << "\' { ScanOut; }";
    ChopStrAndWrite("  ", {"+"});
    file_ofs_ << std::endl;
  }

  // _out
  sstream_.str("");
  sstream_ << R"(  "_out" = ')";
  is_first = true;
  for (auto gptr : pnlist_->GetPOGates()) {
    if (!is_first) {
      sstream_ << " + ";
    } else {
      is_first = false;
    }
    sstream_ << "\"" << gptr->GetInstName() << "\"";
  }
  sstream_ << "\';";
  ChopStrAndWrite("  ", {"+"});
  file_ofs_ << std::endl;


  file_ofs_ << "}" << std::endl;
}

void STILGenerator::GenSTILSingleTiming(std::string table_name) {
  file_ofs_ << "   WaveformTable \"" << table_name << "\" {";
  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    file_ofs_ << R"(
      Period '100ns';
      Waveforms {
         "all_inputs" { 0 { '0ns' D; } }
         "all_inputs" { 1 { '0ns' U; } }
         "all_inputs" { Z { '0ns' Z; } }
         "all_inputs" { N { '0ns' N; } }
         "all_outputs" { X { '0ns' X; '40ns' X; } }
         "all_outputs" { H { '0ns' X; '40ns' H; } }
         "all_outputs" { L { '0ns' X; '40ns' L; } }
         "all_outputs" { T { '0ns' X; '40ns' T; } }
)";
  } else {
    file_ofs_ << R"(
      Period '100ns';
      Waveforms {
         "_default_In_Timing_" { 0 { '0ns' D; } }
         "_default_In_Timing_" { 1 { '0ns' U; } }
         "_default_In_Timing_" { Z { '0ns' Z; } }
         "_default_In_Timing_" { N { '0ns' N; } }
         "_default_Out_Timing_" { X { '0ns' X; } }
         "_default_Out_Timing_" { H { '0ns' X; '40ns' H; } }
         "_default_Out_Timing_" { T { '0ns' X; '40ns' T; } }
         "_default_Out_Timing_" { L { '0ns' X; '40ns' L; } }
)";
  }

  for (const auto& clk_pair : stil_parser_->CLK2Offstate()) {
    file_ofs_ << "         \"" << clk_pair.first << "\" ";
    if (clk_pair.second == "0") {
      file_ofs_ << "{ P { '0ns' D; '45ns' U; '55ns' D; } }" << std::endl;
    } else {
      file_ofs_ << "{ P { '0ns' U; '45ns' D; '55ns' U; } }" << std::endl;
    }
  }
  file_ofs_ << "      }\n"
               "   }" << std::endl;
}

void STILGenerator::GenSTILTiming() {
  file_ofs_ << "Timing {" << std::endl;
  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    GenSTILSingleTiming("_allclock_launch_capture_WFT_");
    GenSTILSingleTiming("_multiclock_capture_WFT_");
    GenSTILSingleTiming("_allclock_launch_WFT_");
    GenSTILSingleTiming("_allclock_capture_WFT_");
  }
  GenSTILSingleTiming("_default_WFT_");
  file_ofs_ << "}" << std::endl;
}

void STILGenerator::GenSTILScanStructures() {
  file_ofs_ << "ScanStructures {" << std::endl;
  int idx = 1;
  for (auto scan_chain : pnlist_->ScanChains()) {
    file_ofs_ << "   ScanChain \"" << idx++ << "\" {" << std::endl;
    file_ofs_ << "      ScanLength " << scan_chain->GetChainLength() << ";" << std::endl;
    file_ofs_ << "      ScanIn \"" << scan_chain->GetScanInGate()->GetInstName() << "\";" << std::endl;
    file_ofs_ << "      ScanOut \"" << scan_chain->GetScanOutGate()->GetInstName() << "\";" << std::endl;
    file_ofs_ << "      ScanInversion " << scan_chain->GetScanInversion() << ";" << std::endl;
    file_ofs_ << "      ScanCells ";
    std::unordered_set<std::string> cell_name;
    bool need_return = false;
    for (auto gptr : scan_chain->ScanChainDFFs()) {
      std::string c_name = gptr->GetInstName().substr(2);
      c_name = c_name.substr(0, c_name.find("=="));
      if (cell_name.find(c_name) == cell_name.end()) {
        cell_name.insert(c_name);
        if (need_return) {
          file_ofs_ << "\n      \"" << pnlist_->GetTopModuleName() << "." << c_name << ".SI\" ";
        } else {
          need_return = true;
          file_ofs_ << "\"" << pnlist_->GetTopModuleName() << "." << c_name << ".SI\" ";
        }
      }
    }
    file_ofs_ << ";" << std::endl;
//    file_ofs_ << "      ScanMasterClock \"" << scan_chain->GetScanClkGate()->GetInstName() << "\";" << std::endl;
    file_ofs_ << "      ScanMasterClock \"";
    for (const auto& clk_pair : stil_parser_->CLK2Offstate()) {
      if (clk_pair.second == "0") {
        file_ofs_ << clk_pair.first << "\" ;" <<std::endl;
        break;
      }
    }

    file_ofs_ << "   }" << std::endl;
  }
  file_ofs_ << "}" << std::endl;
}

void STILGenerator::GenSTILPatternBurst() {
  file_ofs_ << R"(PatternBurst "_burst_" {
   PatList { "_pattern_" {
   }
}})";
}

void STILGenerator::GenSTILPatternExec() {
  file_ofs_ << R"(
PatternExec {
   PatternBurst "_burst_";
}
)";
}

void STILGenerator::GenSTILSingleProce(const std::string& name, const std::string& w_name) {
  // 获取inputs中有约束值的gate的下标
  int gate_idx = 0;
  for (auto gptr : pnlist_->GetPIGates()) {
    std::string g_out_val = "x";
    LogicValue g_val = LogicValue::LOGIC_X;
    if (pnlist_->GetTM2Values().count(gptr->GetGId()) > 0) {
      g_val = pnlist_->GetTM2Values()[gptr->GetGId()];
    }
    if (pnlist_->GetSE2Values().count(gptr->GetGId()) > 0) {
      g_val = pnlist_->GetSE2Values()[gptr->GetGId()];
    }
    if (g_val == LogicValue::LOGIC_0) {
      g_out_val = "0";
    }
    if (g_val == LogicValue::LOGIC_1) {
      g_out_val = "1";
    }
    if (stil_parser_->CLK2Offstate().count(gptr->GetInstName())) {
      g_out_val = stil_parser_->CLK2Offstate()[gptr->GetInstName()];
    }
    if (pnlist_->GetCT2Values().count(gptr->GetGId()) > 0) {
      if (pnlist_->GetCT2Values()[gptr->GetGId()] == ConstraintValue::CT_0) {
        g_out_val = "0";
      }
      if (pnlist_->GetCT2Values()[gptr->GetGId()] == ConstraintValue::CT_1) {
        g_out_val = "1";
      }
    }

    if (g_out_val != "x") {
      gate_idx2val_[gate_idx] = g_out_val;
    }
    gate_idx++;
  }

  // inputs
  file_ofs_ << "   \"" << name << "\" {" << std::endl;
  file_ofs_ << "      W \"" << w_name << "\";" << std::endl;
  file_ofs_ << "      C { \"all_inputs\"=";
  int last_print_idx = 0;
  for (const auto& g_pair : gate_idx2val_) {
    if (g_pair.first - last_print_idx > 2) {
      file_ofs_ << "\\r" << g_pair.first - last_print_idx << " N "
                << g_pair.second;
    } else {
      for (int i = 0; i < (g_pair.first - last_print_idx); i++) {
        file_ofs_ << "N";
      }
      file_ofs_ << g_pair.second;
    }
    last_print_idx = g_pair.first + 1;
  }
  if (pnlist_->NumPIs() - last_print_idx > 2) {
    file_ofs_ << "\\r" << pnlist_->NumPIs() - last_print_idx << " N ";
  } else {
    for (int i = 0; i < (pnlist_->NumPIs() - last_print_idx); i++) {
      file_ofs_ << "N";
    }
  }

  // outputs
  file_ofs_ << ";\n         \"all_outputs\"=";
  if (pnlist_->NumPOs() > 2) {
    file_ofs_ << "\\r" << pnlist_->NumPOs() << " X ";
  } else {
    for (int i = 0; i < pnlist_->NumPOs(); i++) {
      file_ofs_ << "X";
    }
  }
  file_ofs_ << "; }" << std::endl;

  for (auto gptr : pnlist_->GetTMGates()) {
    // F { "test_mode"=1; }
    std::string value;
    if (pnlist_->GetTM2Values()[gptr->GetGId()] == LogicValue::LOGIC_0) {
      value = "0";
    } else if (pnlist_->GetTM2Values()[gptr->GetGId()] == LogicValue::LOGIC_1) {
      value = "1";
    } else {
      continue ;
    }
    file_ofs_ << "      F { \"" << gptr->GetInstName() << "\"="
              << value << "; }" << std::endl;
  }

  // V { "_pi"=\r266 # ;
  // "_po"=\r 333 # ; }
  file_ofs_ << R"(      V { "_pi"=\r)" << pnlist_->NumPIs() << " # ;\n         \"_po\"=";
  if (pnlist_->NumPOs() > 2) {
    file_ofs_ << "\\r" << pnlist_->NumPOs() << " # ";
  } else {
    for (int i = 0; i < pnlist_->NumPOs(); i++) {
      file_ofs_ << "#";
    }
  }
  file_ofs_ << "; }" << std::endl;
  file_ofs_ << "   }" << std::endl;
}

void STILGenerator::GenSTILProcedures() {
  for (const auto& clk_pair : stil_parser_->CLK2Offstate()) {
    if (clk_pair.second != "0") {
      continue;
    }
    for (int i = 0; i < pnlist_->GetPIGates().size(); i++) {
      if (pnlist_->GetPIGates()[i]->GetInstName() == clk_pair.first) {
        clk_idx_ = i;
        break;
      }
    }
  }

  file_ofs_ << "Procedures {" << std::endl;

  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    GenSTILSingleProce("multiclock_capture", "_multiclock_capture_WFT_");
    GenSTILSingleProce("allclock_capture", "_allclock_capture_WFT_");
    GenSTILSingleProce("allclock_launch", "_allclock_launch_WFT_");
    GenSTILSingleProce("allclock_launch_capture", "_allclock_launch_capture_WFT_");

    file_ofs_ << "   \"" << "load_unload" << "\" {" << std::endl;
    file_ofs_ << "      W \"" << "_default_WFT_" << "\";" << std::endl;
    file_ofs_ << "      C { \"all_inputs\"=";
    int last_print_idx = 0;
    for (const auto& g_pair : gate_idx2val_) {
      if (g_pair.first - last_print_idx > 2) {
        file_ofs_ << "\\r" << g_pair.first - last_print_idx << " N "
                  << g_pair.second;
      } else {
        for (int i = 0; i < (g_pair.first - last_print_idx); i++) {
          file_ofs_ << "N";
        }
        file_ofs_ << g_pair.second;
      }
      last_print_idx = g_pair.first + 1;
    }
    if (pnlist_->NumPIs() - last_print_idx > 2) {
      file_ofs_ << "\\r" << pnlist_->NumPIs() - last_print_idx << " N ";
    } else {
      for (int i = 0; i < (pnlist_->NumPIs() - last_print_idx); i++) {
        file_ofs_ << "N";
      }
    }
    file_ofs_ << "; \"all_outputs\"=";
    if (pnlist_->NumPOs() > 2) {
      file_ofs_ << "\\r" << pnlist_->NumPOs() << " X ";
    } else {
      for (int i = 0; i < pnlist_->NumPOs(); i++) {
        file_ofs_ << "X";
      }
    }
    file_ofs_ << "; }" << std::endl;

    file_ofs_ << R"(      "Internal_scan_pre_shift": V { ")";
    std::string test_se_name;
    for (const auto& test_se_pair : stil_parser_->SE2Value()) {
      test_se_name = test_se_pair.first;
      break;
    }
    file_ofs_ << test_se_name << "\"=1; }" << std::endl;
    file_ofs_ << R"(      Shift {          W "_default_WFT_";
           V { "_clk"=)";
    for (const auto& clk_pair: stil_parser_->CLK2Offstate()) {
      if (clk_pair.second == "0") {
        file_ofs_ << "P";
      } else {
        file_ofs_ << "1";
      }
    }
    file_ofs_ << "; ";

    file_ofs_ << R"("_si"=#; "_so"=#; }
        })" << std::endl;

    file_ofs_ << "   }" << std::endl;
  } else {  // comb
    file_ofs_ << R"(   "capture" {
      W "_default_WFT_";
)";
    // C { "_po"=XXXXX; }
    file_ofs_ << "      C { \"_po\"=";
    if (pnlist_->NumPOs() <= 2) {
      for (int i = 0; i < pnlist_->NumPOs(); i++) {
        file_ofs_ << "X";
      }
    } else {
      file_ofs_ << "\\r" << pnlist_->NumPOs() << " X";
    }
    file_ofs_ << "; }" << std::endl;

    // "forcePI": V { "_pi"=\r11 # ; }
    file_ofs_ << R"(      "forcePI": V { "_pi"=)";
    if (pnlist_->NumPIs() <= 2) {
      for (int i = 0; i < pnlist_->NumPIs(); i++) {
        file_ofs_ << "#";
      }
    } else {
      file_ofs_ << "\\r" << pnlist_->NumPIs() << " #";
    }
    file_ofs_ << "; }" << std::endl;

    // "measurePO": V { "_po"=#####; }
    file_ofs_ << R"(      "measurePO": V { "_po"=)";
    if (pnlist_->NumPOs() <= 2) {
      for (int i = 0; i < pnlist_->NumPOs(); i++) {
        file_ofs_ << "#";
      }
    } else {
      file_ofs_ << "\\r" << pnlist_->NumPOs() << " #";
    }
    file_ofs_ << "; }" << std::endl;
    file_ofs_ << "   }" << std::endl;
  }

  file_ofs_ << "}" << std::endl;
}

void STILGenerator::GenSTILMacroDefs() {
  file_ofs_ << R"(MacroDefs {)";
  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    file_ofs_ << R"(
   "test_setup" {
      W "_default_WFT_";
)";
    file_ofs_ << R"(      C { "all_inputs"=\r)" << pnlist_->NumPIs()
              << " N ; \"all_outputs\"=";
    if (pnlist_->NumPOs() > 2) {
      file_ofs_ << "\\r" << pnlist_->NumPOs() << " X ";
    } else {
      for (int i = 0; i < pnlist_->NumPOs(); i++) {
        file_ofs_ << "X";
      }
    }
    file_ofs_ << "; }\n";
    file_ofs_ << "      V { ";
    for (const auto& clk_pair : stil_parser_->CLK2Offstate()) {
      file_ofs_ << "\"" << clk_pair.first << "\"=" << clk_pair.second << "; ";
    }
    for (auto gptr : pnlist_->GetTMGates()) {
      if (pnlist_->GetTM2Values()[gptr->GetGId()] == LogicValue::LOGIC_0) {
        file_ofs_ << "\"" << gptr->GetInstName() << "\"="
                  << "0"
                  << "; ";
      }
      if (pnlist_->GetTM2Values()[gptr->GetGId()] == LogicValue::LOGIC_1) {
        file_ofs_ << "\"" << gptr->GetInstName() << "\"="
                  << "1"
                  << "; ";
      }
    }
    file_ofs_ << "}" << std::endl;
    file_ofs_ << "      V { }" << std::endl;
    file_ofs_ << "   }" << std::endl;
  } else {  // comb
    file_ofs_ << std::endl;
  }
  file_ofs_ << "}" << std::endl;
}

void STILGenerator::GenSTILPattern() {
  file_ofs_ << "Pattern \"_pattern_\" {" << std::endl;
  if (pnlist_->GetNetlistType() == NetlistType::COMB_CIRCUIT) {
    file_ofs_ << "   W \"_default_WFT_\";" << std::endl;
  } else {
    file_ofs_ << "   W \"_multiclock_capture_WFT_\";" << std::endl;
  }
  file_ofs_ << R"(   "precondition all Signals": C { "_pi"=\r)";
  file_ofs_ << pnlist_->NumPIs() << " 0 ; \"_po\"=";
  if (pnlist_->NumPOs() > 2) {
    file_ofs_ << "\\r" << pnlist_->NumPOs() << " X ";
  } else {
    for (int i = 0; i < pnlist_->NumPOs(); i++) {
      file_ofs_ << "X";
    }
  }
  file_ofs_ << "; }" << std::endl;
  if (pnlist_->GetNetlistType()!= NetlistType::COMB_CIRCUIT) {
    file_ofs_ << R"(   Macro "test_setup";)" << std::endl;
  }

  // pattern
  struct pat_cyc_t{
      int type = 0;       // 0 load 1 capture
      std::string p_in = "";
      std::string p_out = "";
  };
  std::vector<std::vector<pat_cyc_t>> pat_cycles;
  pat_cycles.resize(serial_pattern_set_.size());
  for (int i = 0; i < serial_pattern_set_.size(); i++) {
    for (auto & pc : serial_pattern_set_[i].GetPattern()) {
      auto& inputs = pc.GetInputVal();
      auto& outputs = pc.GetOutputVal();
      for (int k = 0; k < inputs.size(); k++) {
        pat_cycles[i].emplace_back();
        if (pc.GetPatternCycleType() == PatternCycleType::LOAD_UNLOAD_PCT) {
          pat_cycles[i][pat_cycles[i].size() - 1].type = 0;
        } else if (pc.GetPatternCycleType() == PatternCycleType::CAPTURE_PCT) {
          pat_cycles[i][pat_cycles[i].size() - 1].type = 1;
        }
        for (auto& val : outputs[k]) {
          char c = val.GetSerialValue()[0];
          pat_cycles[i][pat_cycles[i].size() - 1].p_out += c;
        }
        for (auto& val : inputs[k]) {
          pat_cycles[i][pat_cycles[i].size() - 1].p_in += val.GetSerialValue();
        }
      }
    }
  }

  for (auto & pat_cycle : pat_cycles) {
    for (auto & j : pat_cycle) {
      // 把输出的10换成HL
      for (char & k : j.p_out) {
        if (k == '1') {
          k = 'H';
        }
        if (k == '0') {
          k = 'L';
        }
      }
    }

    std::vector<std::vector<pat_cyc_t>::iterator> need_del_idx;
    if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
      for (auto iter = pat_cycle.begin(); iter != pat_cycle.end(); ) {
        // 连续三个capture向量需要折叠为一个
        if (iter->type == 0) {
          iter++;
          continue;
        }
        if (iter->type == 1 &&
            (iter + 1)->type == 1 &&
            (iter + 2)->type == 1) {
          need_del_idx.emplace_back(iter+1);
          need_del_idx.emplace_back(iter+2);
          // 判断clk是否有跳变，并替换为P
          for (int k = 0; k < iter->p_in.size(); k++) {
            if (iter->p_in[k] != (iter + 1)->p_in[k]) {
              iter->p_in[k] = 'P';
            }
          }
          iter += 3;
        }
      }
      for (auto iter : need_del_idx) {
        pat_cycle.erase(iter);
      }
    }
  }

  // 统计test_so和test_si名称
  std::vector<std::string> test_so_names, test_si_names;
  for (auto scan_chain : pnlist_->ScanChains()) {
    if (std::find(test_so_names.begin(),
                  test_so_names.end(),
                  scan_chain->GetScanInGate()->GetInstName())
        == test_so_names.end()) {
      test_so_names.push_back(scan_chain->GetScanOutGate()->GetInstName());
    }
    if (std::find(test_si_names.begin(),
                  test_si_names.end(),
                  scan_chain->GetScanInGate()->GetInstName())
        == test_si_names.end()) {
      test_si_names.push_back(scan_chain->GetScanInGate()->GetInstName());
    }
  }

  // 用pat_cycles写测试向量块
  // load-capture-capture -> stil Call allclock
  int pattern_idx = 0;
  for (int i = 0; i < pat_cycles.size(); i++) {
    file_ofs_ << R"(   "pattern )" << pattern_idx++ << R"(": Call )";
    bool already_write_load = false;
    bool need_write_call = false;
    for (int j = 0; j < pat_cycles[i].size(); j++) {
      // load 直接Call load_unload
      if (pat_cycles[i][j].type == 0) {
        if (already_write_load) {
          continue ;
        }
        already_write_load = true;
        if (need_write_call) {
          file_ofs_ << "   Call ";
        }
        need_write_call = true;
        file_ofs_ << R"("load_unload" {)" << "\n      ";
        int name_idx = 0;
        if (i != 0) {     // 上一个pattern的test_so
          for (auto & k : pat_cycles[i - 1]) {
            if (k.type != 0) {
              continue ;
            }
            file_ofs_ << "\"" << test_so_names[name_idx++] << "\"=\n";
            sstream_.str(k.p_out);
            ChopStrAndWrite("", {});
            file_ofs_ << "; " << std::endl;
          }
        }
        // 自己的test_si
        name_idx = 0;
        for (auto & k : pat_cycles[i]) {
          if (k.type != 0) {
            continue ;
          }
//          file_ofs_ << "\"" << test_si_names[name_idx++] << "\"="
//                    << k.p_in << "; ";
          file_ofs_ << "      \"" << test_si_names[name_idx++] << "\"=\n";
          sstream_.str(k.p_in);
          ChopStrAndWrite("", {});
          file_ofs_ << "; ";
        }
        file_ofs_ << "}" << std::endl;
      } else {    // capture
        if (need_write_call) {
          file_ofs_ << "   Call ";
        }
        need_write_call = true;

        std::string call_cap_name = "multiclock_capture";
        // 应用allclock_capture
        if ((j > 0 && pat_cycles[i][j - 1].type == 1) ||
            (j < pat_cycles[i].size() - 1 && pat_cycles[i][j + 1].type == 1)) {
          call_cap_name = "allclock_capture";
        }
        if (pnlist_->GetNetlistType() == NetlistType::COMB_CIRCUIT) {
          call_cap_name = "capture";
        }
//        file_ofs_ << "\"" << call_cap_name << "\" {" << std::endl;
//        file_ofs_ << "      \"_pi\"=" << pat_cycles[i][j].p_in
//                  << "; \"_po\"=" << pat_cycles[i][j].p_out << "; }" << std::endl;
        file_ofs_ << "\"" << call_cap_name << "\" {" << std::endl;
        file_ofs_ << "      \"_pi\"=\n";
        sstream_.str(pat_cycles[i][j].p_in);
        ChopStrAndWrite("", {});
        file_ofs_ << ";\n      \"_po\"=\n";
        sstream_.str(pat_cycles[i][j].p_out);
        ChopStrAndWrite("", {});
        file_ofs_ << "; }" << std::endl;
      }
    }
  }

  if (pnlist_->GetNetlistType() != NetlistType::COMB_CIRCUIT) {
    // end unload
    file_ofs_ << "   \"end " << pat_cycles.size() - 1
              << R"( unload": Call "load_unload" {
      )";
    int name_idx = 0;
    for (auto& k : pat_cycles[pat_cycles.size() - 1]) {
      if (k.type != 0) {
        continue;
      }
      file_ofs_ << "\"" << test_so_names[name_idx++] << "\"=\n";
      sstream_.str(k.p_out);
      ChopStrAndWrite("", {});
      file_ofs_ << ";\n";
    }
    file_ofs_ << "}\n";
  }
  file_ofs_ << "\n}" << std::endl;
}

void STILGenerator::ChopStrAndWrite(std::string start_with_str, std::initializer_list<std::string> split_str) {
  for (int i = 0; i < sstream_.str().size();) {
    if (i != 0) {
      file_ofs_ << std::endl;
    }
    if (!start_with_str.empty()) {
      file_ofs_ << start_with_str;
    }
    int print_size = std::min(static_cast<int>(sstream_.str().size() - i), STIL_MAX_LINE_LEN);
    int line_end_pos = -1;
    if (print_size == STIL_MAX_LINE_LEN) {
      // 剪裁
      auto sub_s = sstream_.str().substr(i, print_size);
      for (const auto& sp_str : split_str) {
        if (sub_s.find_last_of(sp_str) != std::string::npos) {
          line_end_pos = std::max(
                  static_cast<int>(sub_s.find_last_of(sp_str) + 1),
                  line_end_pos
          );
        }
      }
    }
    if (line_end_pos == -1) {
      line_end_pos = print_size;
    }

    for (int j = i; j < i + line_end_pos; j++) {
      file_ofs_ << sstream_.str()[j];
    }
    i += line_end_pos;
  }
}