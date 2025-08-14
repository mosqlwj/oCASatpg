// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_ATPGENGINE_H
#define ICTEST_ATPGENGINE_H

#include "atpg/ATPGCommons.h"
#include "atpg/SAFTest.h"
#include "fault/SAF.h"
#include "fault/SAFList.h"
#include "netlist/PrimNetlist.h"
#include "pattern/Pattern.h"
#include "simulation/SimEngine.h"
#include "util/TimeUtil.h"

namespace ictest {

class ATPGEngine {
public:
  ATPGEngine(PrimNetlist *prim, SimEngine *sim, SAFList *saf_list,
             std::string dump_path, Option *global_option) {
    prim_ = prim;
    sim_ = sim;
    saf_list_ = saf_list;
    if (!dump_path.empty()) {
      dump_path_ = std::move(dump_path);
    }
    global_option_ = global_option;
  }

  ~ATPGEngine() = default;

  // ====================================================================
  //                SINGLE FAULT TEST ATPG ENGINE
  // ====================================================================
  void GenerateTestPatternForEveryFaultInList();

  // ====================================================================
  //                        ATPG REPORT DUMP
  // ====================================================================
  void DumpSAFList();
  static void ReportSAFaultStatistics(
      std::vector<SAF *> &saflist,
      const std::string &meg = "Stuck-at Fault Summary Report");

  // ====================================================================
  //                          Pattern Handler
  // ====================================================================
  void GenerateSCPatForSA(SAFTest *saf_test_generator,
                          std::vector<std::vector<int>> &atpg_sc_pat);

  void GeneratePIPatForSA(SAFTest *saf_test_generator,
                          std::vector<std::vector<int>> &atpg_pi_pat);

  void GenerateFinalSCPatternForSimulation(
      std::vector<std::vector<std::vector<int>>> &atpg_sc_pats);

  void SetReportOption(bool r_event_q, bool r_gsim,
                       bool r_fsim, bool r_ffr,
                       bool r_spop, bool debug_mode,
                       bool r_detail_runtime,
                       bool r_mem_usage,
                       bool r_func_flow) {
    if (sim_) {
      sim_->SetReportOption(r_event_q, r_gsim, r_fsim, debug_mode,
                            r_detail_runtime, r_mem_usage, r_func_flow);
    }
    report_fsim_ = r_fsim;
    report_ffr_ = r_ffr;
    report_spop_ = r_spop;
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)
    debug_mode_ = debug_mode;
    report_detail_time_ = r_detail_runtime;
    report_mem_usage_ = r_mem_usage;
    report_func_flow_ = r_func_flow;
  }

  void DumpATPGPattern(const std::string& file_path) {
    pattern_parser_.SetReportOption(report_detail_time_, report_mem_usage_, report_func_flow_);
    pattern_parser_.DumpPatternFile(file_path);
  }

  auto GetPatternParser() {
    return &pattern_parser_;
  }

private:
  PrimNetlist *prim_;
  SimEngine *sim_;
  SAFList *saf_list_;
  std::string dump_path_;
  Option *global_option_;

  PatternParser pattern_parser_;

  bool report_fsim_{false};
  bool report_ffr_{false};
  bool report_spop_{false};
  bool debug_mode_{false};
  bool report_detail_time_{false};
  bool report_mem_usage_{false};
  bool report_func_flow_{false};
  int report_debug_mode_cnt_ = 0;
  int report_debug_mode_max_cnt_ = 1000;
	int report_detail_time_cnt_ = 0;
	int report_detail_time_max_cnt_ = 1000;
	int report_func_flow_cnt_ = 0;
	int report_func_flow_max_cnt_ = 1000;
};
} // namespace ictest

#endif // ICTEST_ATPGENGINE_H
