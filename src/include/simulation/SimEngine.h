// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_SIMENGINE_H
#define ICTEST_SIMENGINE_H
#include "SAFSimulator.h"
#include "SimData.h"
#include "common/Option.h"
#include "SimReporter.h"
#include "seq_simulation/ProofsFaultSimulation.h"
#include "seq_simulation/ProofsGoodSimulation.h"
#include "omp.h"

namespace ictest {
class SimEngine : public SimReporter{
 public:

  SimEngine(PrimNetlist* pnlist, ictest::Option& sim_option);
  ~SimEngine();

 public:
  // good simulation
  void RunGoodSimulation(std::vector<Pattern>& patterns);
  void RunProofsGoodSimulation(std::vector<Pattern>& patterns);

  // fault simulation
  void RunSAFSimulation(std::vector<Pattern>& patterns,
                        std::vector<SAF*>& saf_list);

  double RunSAFSimulation(std::vector<Pattern>& patterns,
                        std::vector<SAF*>& saf_list, bool is_report,
                        std::vector<SAF *> *total_saf_list = nullptr, bool run_ffr_sim = false);

  void RunProofsSAFSimulation(std::vector<Pattern>& patterns,
                        std::vector<SAF*>& saf_list, bool is_report);

  void RunSAFSimulationForProofs(std::vector<Pattern> &patterns,
                                 std::vector<SAF *> &saf_list);

  std::vector<int> RunPatternCompaction(std::vector<Pattern>& patterns,
                        std::vector<SAF*>& saf_list);

  void ReportSAFaultStatistics(std::vector<SAF *> &saflist);

  //for build new netlist
  void BuildSimData();
  void BuildFastSimulation();

  void SetReportOption(bool r_event_q, bool r_gsim, bool r_fsim,
                       bool debug_mode,
                       bool r_detail_runtime,
                       bool r_mem_usage,
                       bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)
    gsim_.SetReportOption(r_event_q, r_gsim, debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
    fsim_.SetReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
    proofs_fsim_.SetReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
    report_fsim_ = r_fsim;
    debug_mode_ = debug_mode;
    report_detail_time_ = r_detail_runtime;
    report_mem_usage_ = r_mem_usage;
    report_func_flow_ = r_func_flow;
  }

  void SaveLogicSimMeasurePO(std::vector<std::vector<val64_t>>& po_vals) {
    gsim_.SaveLogicSimMeasurePO(po_vals);
  }

  void SaveLogicSimMeasurePPO(std::vector<std::vector<std::vector<val64_t>>> &sc_out_values){
    gsim_.SaveLogicSimMeasurePPO(sc_out_values);
  }

  void SetSimThread(int thread_nums);

 public:
  ictest::SimData* simData_{nullptr};

 private:
  ictest::GoodSimulator gsim_;
  ictest::SAFSimulator fsim_;
  ictest::ProofsGoodSimulator<val64_t> proofs_gsim_;
  ictest::ProofsFaultSimulator<val64_t> proofs_fsim_;

  ictest::Option* sim_option_;
  PrimNetlist* pnlist_;

  bool report_fsim_{false};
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

  std::vector<std::unique_ptr<SAFSimulator>> single_point_sim_pools_;
  int m_sim_threads_{1};
};

}  // namespace ictest
#endif  // ICTEST_SIMENGINE_H
