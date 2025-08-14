// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_SAFTEST_H
#define ICTEST_SAFTEST_H

#include "ATPGCommons.h"
#include "SplitDecisionTree.h"

namespace ictest {

class SAFTest : public ATPGCommons {
public:
  SAFTest(PrimNetlist *prim, SimEngine *sim) {
    prim_ = prim;
    sim_ = sim;
  }

  ~SAFTest() {
    delete driven_table_;
    delete dec_tree_;
    for (auto fanout_region : free_fanout_regions_) {
      delete fanout_region;
    }
  }

  void InitSAFTestStatus();

  void ResetSAFTestStatus();

  void MarkFaultCone();

  void FindFaultSupportRegion();

  bool InjectFaultEffectAndMandatory();

  int TestGen(SAF *target_fault, int max_allowed_backtracks);

  // Decision making.
  bool MakeDecision(SplitSiblingTreeNode *dec_node);

  bool Backtrack();

  std::vector<std::pair<Gate *, Gate *>>
  PathOfTransitiveFanout(Gate *last_path, bool report_spop);

  void EliminateUnjustified(
      std::vector<std::pair<Gate *, uint8_t>> &unjustified, bool is_good);

  void
  AddToChildrenUnjustified(SplitSiblingTreeNode *dec_node,
                           std::vector<std::pair<Gate *, uint8_t>> &uj_good,
                           std::vector<std::pair<Gate *, uint8_t>> &uj_bad);

  void AddToChildrenPropagation(SplitSiblingTreeNode *dec_node, Gate *dec_gate);

  static void MergeImplications(std::vector<Gate *> &imply_good,
                                std::vector<Gate *> &imply_bad,
                                std::vector<Gate *> &imply_good_new,
                                std::vector<Gate *> &imply_bad_new);

  void AddImplicationsToNode(std::vector<Gate *> &imply_good,
                             std::vector<Gate *> &imply_bad,
                             SplitSiblingTreeNode *dec_node);

  // Implications.
  bool Imply(std::vector<Gate *> &imply_good, std::vector<Gate *> &imply_bad,
             std::vector<std::pair<Gate *, uint8_t>> &uj_good,
             std::vector<std::pair<Gate *, uint8_t>> &uj_bad);

  std::vector<std::pair<bool, std::pair<Gate *, uint8_t>>>
  BackwardImply(Gate *backward_gate, uint8_t backward_val,
                bool backward_gate_is_good);

  inline int GetGateValue(Gate *gate, bool is_good);

  inline bool TargetImplyIsGood(Gate *gate, bool is_good);

  void AssignImplyValue(Gate *gate, uint8_t val, bool is_good,
                        std::vector<Gate *> &imply_good,
                        std::vector<Gate *> &imply_bad,
                        std::vector<std::pair<Gate *, bool>> &imply_queue);

  void AssignGateValue(Gate *gate, uint8_t val, bool is_good);

  void ResetImply(std::vector<Gate *> &imply_good,
                  std::vector<Gate *> &imply_bad);

  int EvalGate(Gate *gate, bool is_good);

  inline bool OutFaultCone(const int &gate_id);

  void ImplyATPGConstraints();

  void SetReportOption(bool r_spop, bool r_ffr, bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_time, r_mem_usage, r_func_flow)
  	report_spop_ = r_spop;
    report_ffr_ = r_ffr;
		debug_mode_ = debug_mode;
		report_detail_time_ = r_detail_time;
		report_mem_usage_ = r_mem_usage;
		report_func_flow_ = r_func_flow;
  }

  auto GetStoredPPath() {
    return stored_ppath_;
  }

public:
  std::vector<int> good_;
  std::vector<int> bad_;

  int backtracks_;
  int total_backtracks_;
  int max_backtracks_;
  int max_allowed_backtracks_;
  int atpg_invokes_;

private:
  SAF *fault_under_test_;
  Gate *faulty_gate_;

  std::vector<SplitSiblingTreeNode *> dec_stack_;
  SplitDecisionTree *dec_tree_;
  LogicDrivenTable *driven_table_;
  std::vector<int> fault_cone_;
  bool fault_observed_;

  std::vector<std::pair<Gate *, bool>> imply_queue_;
  std::vector<int> atpg_constrain_value_;
  bool pre_imply_;

  bool report_spop_ {false};
  std::vector<std::vector<std::pair<Gate *, Gate *>>> stored_ppath_;
  bool report_ffr_{false};
//	bool debug_mode_{false};
//	bool report_detail_time_{false};
//	bool report_mem_usage_{false};
//	bool report_func_flow_{false};
//	int report_debug_mode_cnt_ = 0;
//	int report_debug_mode_max_cnt_ = 1000;
//	int report_detail_time_cnt_ = 0;
//	int report_detail_time_max_cnt_ = 1000;
//	int report_func_flow_cnt_ = 0;
//	int report_func_flow_max_cnt_ = 1000;
};
} // namespace ictest

#endif // ICTEST_SAFTEST_H
