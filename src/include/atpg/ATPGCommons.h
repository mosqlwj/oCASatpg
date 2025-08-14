// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_ATPGCOMMONS_H
#define ICTEST_ATPGCOMMONS_H

#include "atpg/ATPGDefine.h"
#include "atpg/LogicDrivenTable.h"
#include "fault/SAF.h"
#include "netlist/PrimNetlist.h"
#include "pattern/Pattern.h"
#include "simulation/SimEngine.h"
#include "util/TimeUtil.h"
#include <fstream>

namespace ictest {

struct FreeFanoutRegion {
  int id = -1;
  // ffr fanouts stem
  Gate *stem = nullptr;
  std::vector<FreeFanoutRegion *> fanins;
  std::vector<FreeFanoutRegion *> fanouts;
};

class ATPGCommons {
public:
  ATPGCommons() : prim_(nullptr), sim_(nullptr) {}
  ~ATPGCommons() = default;

  void FindFreeFanoutRegion(bool report_ffr = false);
  void GetRegisterInfo();
  void MarkClkCone();

	void SetReportOption(bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_time, r_mem_usage, r_func_flow)
		debug_mode_ = debug_mode;
		report_detail_time_ = r_detail_time;
		report_mem_usage_ = r_mem_usage;
		report_func_flow_ = r_func_flow;
	}
  // Common data structures.
public:
  PrimNetlist *prim_;
  SimEngine *sim_;
  // free fanout region
  std::vector<FreeFanoutRegion *> free_fanout_regions_;
  std::vector<int> gate_ffr_id_;
  // the index is ffr id, the value is fault id
  std::vector<int> fault_support_region_;
  std::vector<int> already_visited_ffr_;

  std::map<int, int> po_ids_;

public:
  std::map<Gate *, int> gate2scanchainid_;
  std::vector<bool> is_ppi_;
  std::vector<bool> is_observe_gate_;

  std::vector<int> is_seq_element_;
  std::vector<int> is_falling_edge_dff_;
  std::vector<int> is_clk_cone_;
  std::vector<bool> no_assign_;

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

#endif // ICTEST_ATPGCOMMONS_H
