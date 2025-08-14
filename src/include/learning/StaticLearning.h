// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_STATICLEARNING_H
#define ICTEST_STATICLEARNING_H
#include <vector>
#include <queue>
#include <unordered_set>
#include <stack>
#include <fstream>
#include <algorithm>

#include "common/Define.h"
#include "netlist/PrimNetlist.h"

namespace ictest {
class StaticLearning {
private:
 /**
  * @brief return value of Imply function
  */
  enum ImplyFuncRet {
    CONFLICT = 0,
    FORWARD,
    BACKWARD
  };
public:
  /**
   * @brief the learned rule struct
   */
  struct imply_node{
    Gate* snode;
    int sval;
    imply_node(Gate* g, int v): snode(g), sval(v){
    }
  };

public:
	void SetReportOption(bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_time, r_mem_usage, r_func_flow)
		debug_mode_ = debug_mode;
		report_detail_time_ = r_detail_time;
		report_mem_usage_ = r_mem_usage;
		report_func_flow_ = r_func_flow;
	}
  /**
  * @brief construction
  */
  StaticLearning() {}
  /**
   * @brief init pnlist_
   * @param primitive_netlist
   */
  void SetupNetlist(PrimNetlist* primitive_netlist);

  /**
   * @brief based on "p->q => !q->!p" to learn new rules, find UT and UB faults
   */
  void RunStaticLearning();

  /**
   * @brief dump tie value and constraint value of all gates
   * @param filename dump file name
   */
  void DumpGateTieCTV(const std::string filename);

private:
 /**
  * @brief imply under the condition of logic_val is assigned to gptr
  * @param gptr
  * @param logic_val
  */
  void Learn(Gate* gptr, LogicValue logic_val);
  /**
   * @brief compute the value of gptr
   * @param gptr
   * @return computed value of gptr
   */
  LogicValue Eval(Gate *gptr);
  /**
   * @brief compute the value of gptr and imply forward or backward
   * @param gptr
   * @return
   */
  ImplyFuncRet Imply(Gate *gptr);
  /**
   * @brief store the learned rule
   * @param gptr
   * @param logic_val
   */
  void StoreLearning(Gate* gptr, LogicValue logic_val);
  /**
   * @brief invoke function Imply, and decide next imply direction(forward or backward)
   * @return is conflict
   */
  bool LearningLoop();
  /**
   * @brief imply tie gate
   * tie_gptr is tie_0 or tie_1, try to imply other connected gates, find out if
   * there is other gate has UT fault
   * @param tie_gptr
   */
  void ImplyTie(Gate* tie_gptr);
  /**
   * @brief imply blocked gate
   * if one gate (except brh gate) is blocked, then all its fanin gates are blocked
   * if branch gate is blocked,
   * we should first make sure all fanouts of its fanin gates are blocked
   */
  void ImplyBlocked();
  /**
   * @brief imply backward, compute value of fanin
   * @param gptr
   * @param symbol
   * @return
   */
  bool GetSingleInput(Gate* &gptr, int &symbol);
  /**
   * @brief find blocked gate of mux
   */
  void FindMuxSelBlock();

  /**
   * @brief push gate into event_list_, for next implication
   * @param gptr
   */
  void PushEvent(Gate* gptr) {
    if (!pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_) {
      event_list_[gptr->GetDPI()].push(gptr);
      pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
    }
  }
  /**
   * @brief push all the fanouts of gate into event_list_
   * @param gptr
   */
  void ScheduleOutput(Gate* gptr) {
    for (auto fanout_gptr : gptr->FanoutGates()) {
      PushEvent(fanout_gptr);
    }
  }

public:
 /// convert int to logic value (only support logic0, logic1 and logicx)
  const LogicValue int_v2logic_v[3] = { LogicValue::LOGIC_0,
                                  LogicValue::LOGIC_1,
                                  LogicValue::LOGIC_X};
  /**
   * @brief convert logic value to int(only support logic0, logic1 and logicx)
   * @param logic_v
   * @return
   */
  static inline int LogicV2IntV(LogicValue logic_v) {
    switch (logic_v) {
      case LogicValue::LOGIC_0:
        return 0;
      case LogicValue::LOGIC_1:
        return 1;
      default:
        return 2;
    }
  }
private:
  bool DEBUG = false;

  PrimNetlist* pnlist_;
  /// event_list_[level] is queue of gates that should be implied
  std::vector<std::queue<Gate*>> event_list_;
  /// tie_event_list_[level] is queue of tied gates that should be tie_implied
  std::vector<std::queue<Gate*>> tie_event_list_;
  /// block_event_list_[level] stores blocked gates that should be block_implied
  std::vector<std::unordered_set<Gate*>> block_event_list_;

  /// stores learned rule
  std::vector<std::vector<std::vector<imply_node*>>> static_learned_implications_;
  /// learned size
  int learned_size_ = 0;
  /// stands for the id of function Learn
  int learned_id_;
  /**
   * stores the gates which value are changed during the imply function
   * once learn is done, value of these gates should be restore to Logic_X
   */
  std::stack<Gate*> stack_;
  /// gate of learned rule
  Gate* snode_;
  /// value of learned rule
  int sval_;
  /// used for identify which learned_id_ this gate is in the learn process
  std::vector<int> gid2mark_id_;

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
}  // namespace ictest
#endif  // ICTEST_STATICLEARNING_H
