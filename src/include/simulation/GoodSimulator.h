// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_PPGOODSIMULATOR_H
#define ICTEST_PPGOODSIMULATOR_H

#include <util/TimeUtil.h>

#include "Evaluation.h"
#include "EventsQueue.h"
#include "SimData.h"
#include "SimVal.h"
#include "common/Option.h"
#include "netlist/PrimNetlist.h"
#include "pattern/Pattern.h"
#include <fstream>
#include <iomanip>
#include <queue>
#include <sstream>

namespace ictest {
class GoodSimulator {
public:
  GoodSimulator(const GoodSimulator &) = delete;

  GoodSimulator operator=(const GoodSimulator &) = delete;

  explicit GoodSimulator(PrimNetlist *prim_netlist)
      : prim_netlist_(prim_netlist),
        event_queue_(prim_netlist->MaxLevel() + 1, prim_netlist->NumGates()) {
    po_ids_.resize(prim_netlist->NumPOs());
    for (int i = 0; i < prim_netlist->NumPOs(); ++i) {
      po_ids_[i] = prim_netlist->GetPOGates()[i]->GetGId();
    }
    constexpr int max_fanin_nums = 8;

    evaluate_.AllocFaninMem(max_fanin_nums);

    AllocAllMem();
  }

  ~GoodSimulator() = default;

  ///////////////////////////////////////
  // main func
  void GoodSimulation(Pattern &sp);

  void ResetGoodMachine();

  // scan chain
  void ScanChainAnalyse();

  uint64_t GetEventsCount() const { return events_count_; }

  ////////////////////////////
  // option
  void SetSimData(SimData *simData) { simdata_ = simData; }

  void SetReportOption(bool r_event_q, bool r_gsim,
											 bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_time, r_mem_usage, r_func_flow)
  	report_event_queue_ = r_event_q;
  	report_gsim_ = r_gsim;
	  debug_mode_ = debug_mode;
	  report_detail_time_ = r_detail_time;
	  report_mem_usage_ = r_mem_usage;
	  report_func_flow_ = r_func_flow;
  }

  void SaveLogicSimMeasurePO(std::vector<std::vector<val64_t>>& po_vals) {
    po_vals.emplace_back();
    for (int po_idx = 0; po_idx < prim_netlist_->GetPOGates().size(); po_idx++) {
      po_vals.back().emplace_back(good_machine_vals_[0][prim_netlist_->GetPOGates()[po_idx]->GetGId()]);
    }
  }

  void SaveLogicSimMeasurePPO(std::vector<std::vector<std::vector<val64_t>>> &sc_out_values){
    sc_out_values.emplace_back();
    for (int sc_num = 0; sc_num < prim_netlist_->ScanChains().size(); sc_num++) {
      sc_out_values.back().emplace_back();
      auto &scan_chain = prim_netlist_->ScanChains()[sc_num];
      auto test_so_gate = scan_chain->GetScanOutGate();
      auto &inv_flags = prim_netlist_->GetDffInvFlag();
      for (int unload_cycle = 0; unload_cycle < scan_chain->GetChainLength(); unload_cycle++) {
        auto good_dff_val = good_machine_vals_[2][scan_chain->ScanChainDFFs()[unload_cycle]->GetGId()];
        auto val_str = good_dff_val.ToString();
        if (inv_flags[scan_chain->ScanChainDFFs()[unload_cycle]->GetGId()]
        != inv_flags[test_so_gate->GetGId()]) {
          good_dff_val = ~good_dff_val;
        }
        sc_out_values.back().back().emplace_back(good_dff_val);
      }
    }
  }

protected:
  void AllocAllMem();

  void ResetDLatch(const val64_t &init_val, int frame_id);

  void ResetNonScanDFF(const val64_t &init_val, int frame_id);

  void ResetAllDFF(const val64_t &init_val, int frame_id);

  //////////////////////////////////////////////////////////
  // load scan DFFs
  void LoadScanDFFs(PatternCycle &load_pc, int frame_id);

  void Load(std::vector<std::vector<val64_t>> &load_vals, int shift_nums);

  void ParallelAssignDffs(const std::vector<std::vector<val64_t>> &load_vals,
                          int shift_nums);

  //////////////////////////////////////////////////////////
  // capture
  void Capture(PatternCycle &pc);

  void ForcePIs(PatternCycle &pc, int frame_id);

  void ForcePIs(const std::vector<val64_t> &pi_vals, int frame_id);

  void InitTieVal(int useful_bits, int frame_id);

  void PulseCaptureClock(PatternCycle &pc, int frame_id);

  void EventDriveSim(int frame_id);

  void AddGateToEventQueue(Gate &gptr);

  void SetGateInputVal(Gate &gptr, int frame_id);

  /**
   * @brief 计算之后更新good machine 的逻辑值
   * @param gid 当前待更新的逻辑门索引
   * @param frame_id 更新到值数组的哪个frame
   */
  bool UpdateGoodVal(const val64_t &new_value, gid_t gid, int frame_id);

  bool EvalAndUpdate(Gate &gptr, int frame_id);

  /////////////////////////////////////////////////////////
  // scan chain check
  void ForcePIs(std::vector<std::pair<int, val64_t>> &pi2vals, int frame_id);

  void MarkActiveNSC();

  void StatisticChains();

  void
  TraceAndMarkMasterClkPath(const std::vector<std::pair<int, val64_t>> &sigs);

  void TraceAndMarkHoldSigPath(const std::vector<std::pair<int, val64_t>> &sigs,
                               GateClassify mark_val);

  void TraceScanChainsSo2Si();

  void EventDrivenPathMark(GateClassify marks_val);

private:
  EventsQueue event_queue_;
  Evaluation<val64_t> evaluate_;
  PrimNetlist *prim_netlist_{nullptr};

  std::vector<int> po_ids_;
  std::vector<int> slave2master_;
  std::vector<std::vector<val64_t>> good_machine_vals_;
  std::vector<std::vector<val64_t>> good_master_vals_;

  uint64_t events_count_ = 0;
  SimData *simdata_{nullptr};

  bool report_gsim_{false};
  bool report_event_queue_{false};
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
	friend class SAFSimulator;
};
} // namespace ictest
#endif // ICTEST_PPGOODSIMULATOR_H
