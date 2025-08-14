// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "learning/RecursiveLearning.h"

#include "util/Log.h"
namespace ictest {
    void RecursiveLearning::RunRecursiveLearning() {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::RunRecursiveLearning")
			}
			auto start_time = std::chrono::steady_clock::now();
			for (auto &gptr: pnlist_->GetPrimNetlist()) {
        if (gptr->GetGType() == GType::G_TIE0) {
          SetGateValue(gptr, LogicValue::LOGIC_0);
          Imply(gptr, false);
        }
        if (gptr->GetGType() == GType::G_TIE1) {
          SetGateValue(gptr, LogicValue::LOGIC_1);
          Imply(gptr, false);
        }
      }

      for (auto &gptr: pnlist_->GetPrimNetlist()) {
        if (gptr->GetDPI() == -1 || !ShouldCountNode(gptr)) {
          continue;
        }
//        LOG_INFO("{:-^25}", fmt::format("Running Gate: {}", gptr->GetInstName()))
        LearnedNode root_if_node;
        auto RunLearnLoop = [&]()-> void {
            auto sv_status = SetGateValue(gptr, root_if_node.logic_val);
            int set_cnt = 0;
            if (sv_status == SetValueStatus::SV_SUCCESS) {
              set_cnt++;
            }
            if (sv_status != SetValueStatus::SV_CONFLICT) {
              auto imply_res = Imply(gptr);
              if (!imply_res.conflict) {
                auto rule = MakeAllImplications(0, gptr);
                if (!ExistConflictLearnedNode(rule) && !rule.empty()) {
                  learned_nodes_.emplace_back(std::pair<LearnedNode, std::vector<LearnedNode>>{root_if_node, rule});
									if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
										report_debug_mode_cnt_++;
										LOG_DEBUG("[DEBUG MODE] [RECURSIVE LEARNING] gid: {}, val: {} --> snode_id: {}, snode_val: {}",
															root_if_node.gid, LogicValue2Str[root_if_node.logic_val],
															rule[0].gid, LogicValue2Str[rule[0].logic_val])
									}
                }
              }
              ResetGateValue(set_cnt + imply_res.imply_cnt);
            }
        };
        root_if_node.gid = gptr->GetGId();
        if (gptr->GetGType() == GType::G_AND || gptr->GetGType() == GType::G_NOR) {
          root_if_node.logic_val = LogicValue::LOGIC_0;
          RunLearnLoop();
        } else if (gptr->GetGType() == GType::G_OR || gptr->GetGType() == GType::G_NAND) {
          root_if_node.logic_val = LogicValue::LOGIC_1;
          RunLearnLoop();
        } else {
          root_if_node.logic_val = LogicValue::LOGIC_0;
          RunLearnLoop();
          root_if_node.logic_val = LogicValue::LOGIC_1;
          RunLearnLoop();
        }
      }
      PrintAllLearnedNodes();
			auto end_time = std::chrono::steady_clock::now();
			if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::RunRecursiveLearning cost time: {:.5f}s", cost_time.count())
			}
    }

    std::vector<LearnedNode> RecursiveLearning::MakeAllImplications(int r, Gate *gptr) {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::MakeAllImplications")
			}
			auto start_time = std::chrono::steady_clock::now();
			std::vector<LearnedNode> learned_nodes;
      std::vector<std::vector<LearnedNode>> multi_learned_nodes;

      auto gjs = GetGateJustStatus(gptr);
      if (gjs == GateJustStatus::CONFLICT) {
        learned_nodes.emplace_back();
        learned_nodes[0].conflict = true;
        return learned_nodes;
      }
      if (r >= r_max_ || gjs == GateJustStatus::JUST || gate_visited_[gptr->GetGId()]) {
        return learned_nodes;
      }
      gate_visited_[gptr->GetGId()] = true;
//      auto gval = Eval(gptr);
      auto gval = GetGateValue(gptr);
      if (gval == LogicValue::LOGIC_X) {  // 这个gate没有输出值，假设它的输出
        SetGateValue(gptr, LogicValue::LOGIC_0);  // 假设它的输出为0
        learned_nodes = ScheduleFanInGates(r, gptr);
        multi_learned_nodes.emplace_back(learned_nodes);
				if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
					report_debug_mode_cnt_++;
					LOG_DEBUG("[DEBUG MODE] [RECURSIVE LEARNING] Assume gate: {} = 0", gptr->GetInstName())
				}
        SetGateValue(gptr, LogicValue::LOGIC_1);  // 假设它的输出为1
        learned_nodes = ScheduleFanInGates(r, gptr);
        multi_learned_nodes.emplace_back(learned_nodes);
				if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
					report_debug_mode_cnt_++;
					LOG_DEBUG("[DEBUG MODE] [RECURSIVE LEARNING] Assume gate: {} = 1", gptr->GetInstName())
				}
        learned_nodes = ProcMultiLearnedNodes(multi_learned_nodes, false);
      } else {  // 这个gate有输出，但是输入不确定，确定它的输入
        learned_nodes = ScheduleFanInGates(r, gptr);
      }
      gate_visited_[gptr->GetGId()] = false;
			auto end_time = std::chrono::steady_clock::now();
			if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::MakeAllImplications cost time: {:.5f}s", cost_time.count())
			}
      return learned_nodes;
    }

    std::vector<LearnedNode> RecursiveLearning::ScheduleAndOrFanInGates(int r, Gate *gptr,
                                                                        LogicValue out_ctrl_val,
                                                                        LogicValue in_ctrl_val) {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::ScheduleAndOrFanInGates")
			}
			auto start_time = std::chrono::steady_clock::now();
			/// and: out non ctrl val 1, out ctrl val 0, in non ctrl val 1, in ctrl val 0
      /// nand: out non ctrl val 0, out ctrl val 1, in non ctrl val 1, in ctrl val 0
      /// or: out non ctrl val 0, out ctrl val 1, in non ctrl val 0, in ctrl val 1
      /// nor: out non ctrl val 1, out ctrl val 0, in non ctrl val 0, in ctrl val 1
      std::vector<LearnedNode> learned_nodes;
      LearnedNode tmp_node;
      SetValueStatus sv_status;
      ImplyResult imply_res;
      auto out_non_ctrl_val = out_ctrl_val == LogicValue::LOGIC_1 ? LogicValue::LOGIC_0 : LogicValue::LOGIC_1;
      auto in_non_ctrl_val = in_ctrl_val == LogicValue::LOGIC_1 ? LogicValue::LOGIC_0 : LogicValue::LOGIC_1;
      std::vector<SetValueStatus> all_sv_status;
      if (GetGateValue(gptr) == out_non_ctrl_val) {  // 所有input都应该是1
        int set_cnt = 0;
        for (auto fanin_gptr: gptr->FaninGates()) { // set value conflict
          sv_status = SetGateValue(fanin_gptr, in_non_ctrl_val);
          tmp_node.gid = fanin_gptr->GetGId();
          tmp_node.logic_val = in_non_ctrl_val;
          all_sv_status.emplace_back(sv_status);
          if (sv_status == SetValueStatus::SV_SUCCESS) {
            set_cnt++;
          }
          if (sv_status == SetValueStatus::SV_CONFLICT) {
            ResetGateValue(set_cnt);
            learned_nodes.clear();
            learned_nodes.emplace_back();
            learned_nodes[0].conflict = true;
            return learned_nodes;
          }
          if (ShouldCountNode(fanin_gptr)) {
            learned_nodes.emplace_back(tmp_node);
          }
        }
        int imply_set_cnt = 0;
        for (int sv_idx = 0; sv_idx < all_sv_status.size(); sv_idx++) { // imply conflict
          if (all_sv_status[sv_idx] != SetValueStatus::SV_CONFLICT) {
            imply_res = Imply(gptr->FaninGates()[sv_idx]);
            imply_set_cnt += imply_res.imply_cnt;
            if (imply_res.conflict) {  // 如果有一个input不能是1，则output不能是1
              ResetGateValue(set_cnt + imply_set_cnt);
              learned_nodes.clear();
              learned_nodes.emplace_back();
              learned_nodes[0].conflict = true;
              return learned_nodes;
            }
            MergeLearnedNodes(learned_nodes, imply_res.learn_nodes);
          }
        }
        std::vector<std::vector<LearnedNode>> multi_learned_nodes;
        multi_learned_nodes.emplace_back(learned_nodes);
        for (int sv_idx = 0; sv_idx < all_sv_status.size(); sv_idx++) { // make_all_implications conflict
          if (all_sv_status[sv_idx] == SetValueStatus::SV_SUCCESS) {
            learned_nodes = MakeAllImplications(r + 1, gptr->FaninGates()[sv_idx]);
            multi_learned_nodes.emplace_back(learned_nodes);
          }
        }
        learned_nodes = ProcMultiLearnedNodes(multi_learned_nodes, true); // 如果有一个input不能是1，则output不能是1
        ResetGateValue(set_cnt + imply_set_cnt);
        if (ExistConflictLearnedNode(learned_nodes)) {  // 如果有一个input不能是1，则output不能是1
          learned_nodes.clear();
          learned_nodes.emplace_back();
          learned_nodes[0].conflict = true;
        }
        return learned_nodes;
      } else if (GetGateValue(gptr) == out_ctrl_val) {   // 存在一个0即可
        for (auto fanin_gptr: gptr->FaninGates()) {
          if (GetGateValue(fanin_gptr) == in_ctrl_val) {
            return learned_nodes;
          }
        }
        int set_cnt = 0;
        std::vector<std::vector<LearnedNode>> multi_learned_nodes;
        for (auto fanin_gptr: gptr->FaninGates()) { // 存在一个0即可
          sv_status = SetGateValue(fanin_gptr, in_ctrl_val);
          all_sv_status.emplace_back(sv_status);
          if (sv_status == SetValueStatus::SV_SUCCESS) {
            imply_res = Imply(fanin_gptr);
            if (imply_res.conflict) {
              ResetGateValue(1 + imply_res.imply_cnt);
              continue;
            }
            learned_nodes = MakeAllImplications(r + 1, fanin_gptr);
            tmp_node.gid = fanin_gptr->GetGId();
            tmp_node.logic_val = in_ctrl_val;
            if (ShouldCountNode(fanin_gptr)) {
              learned_nodes.emplace_back(tmp_node);
            }
            MergeLearnedNodes(learned_nodes, imply_res.learn_nodes);
            if (ExistConflictLearnedNode(learned_nodes)) {
              ResetGateValue(1 + imply_res.imply_cnt);
              continue;
            }
            multi_learned_nodes.emplace_back(learned_nodes);
            set_cnt++;
            ResetGateValue(1 + imply_res.imply_cnt);
          }
        }
        if (set_cnt > 0) {
          learned_nodes = ProcMultiLearnedNodes(multi_learned_nodes, false); // 存在一个0即可
        } else {
          learned_nodes.clear();
          learned_nodes.emplace_back();
          learned_nodes[0].conflict = true;
        }
				auto end_time = std::chrono::steady_clock::now();
				if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
					auto cost_time = std::chrono::duration<double>(end_time - start_time);
					LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::ScheduleAndOrFanInGates cost time: {:.5f}s", cost_time.count())
				}
        return learned_nodes;
      } else {
        LOG_ERROR("fanout value is {}", LogicValue2Str[GetGateValue(gptr)]);
        assert(false);
        exit(1);
      }
		}

    std::vector<LearnedNode> RecursiveLearning::ScheduleXORFanInGates(int r, Gate *gptr, bool is_xnor) { // 奇数个1为1，偶数个1为0
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::ScheduleXORFanInGates")
			}
			auto start_time = std::chrono::steady_clock::now();
			bool odd_one_cnt = false;
      if (is_xnor) {
        if (GetGateValue(gptr) == LogicValue::LOGIC_0) {
          odd_one_cnt = true;
        }
      } else {
        if (GetGateValue(gptr) == LogicValue::LOGIC_1) {
          odd_one_cnt = true;
        }
      }
      std::vector<std::vector<LearnedNode>> multi_ret_learned_nodes;
      LearnedNode tmp_node;
      for (int i = 0; i < pow(2, gptr->FaninSize()); i++) {
        std::vector<std::vector<LearnedNode>> multi_learned_nodes;
        std::vector<LearnedNode> learned_nodes;
        int one_cnt = 0;
        for (int j = 0; j < gptr->FaninSize(); j++) {
          if ((1 << j) & i) {
            one_cnt++;
          }
        }
        int set_cnt = 0;
        int all_imply_cnt = 0;
        std::vector<SetValueStatus> all_sv_status;
        if ((one_cnt % 2 == 1 && !odd_one_cnt) || (one_cnt % 2 != 0 && odd_one_cnt)) {
          continue;
        }
        bool acceptable_xor_input = true;
        // set value
        for (int j = 0; j < gptr->FaninSize(); j++) {
          auto st_val = (1 << j) & i ? LogicValue::LOGIC_1 : LogicValue::LOGIC_0;
          auto sv_status = SetGateValue(gptr->FaninGates()[j], st_val);
          tmp_node.gid = gptr->FaninGates()[j]->GetGId();
          tmp_node.logic_val = st_val;
          all_sv_status.emplace_back(sv_status);
          if (sv_status == SetValueStatus::SV_SUCCESS) {
            set_cnt++;
            if (ShouldCountNode(gptr->FaninGates()[j])) {
              learned_nodes.emplace_back(tmp_node);
            }
          }
          if (sv_status == SetValueStatus::SV_CONFLICT) {
            ResetGateValue(set_cnt);
            acceptable_xor_input = false;
            break;
          }
        }
        if (!acceptable_xor_input) {
          continue;
        }

        // imply
        for (int j = 0; j < gptr->FaninSize(); j++) {
          if (all_sv_status[j] == SetValueStatus::SV_SUCCESS) {
            auto imply_res = Imply(gptr->FaninGates()[j]);
            all_imply_cnt += imply_res.imply_cnt;
            if (imply_res.conflict) {
              ResetGateValue(set_cnt + all_imply_cnt);
              acceptable_xor_input = false;
              break;
            }
            MergeLearnedNodes(learned_nodes, imply_res.learn_nodes);
          }
        }
        if (!acceptable_xor_input) {
          continue;
        }

        // next level
        for (int j = 0; j < gptr->FaninSize(); j++) {
          if (all_sv_status[j] == SetValueStatus::SV_SUCCESS) {
            auto next_level_learned_nodes = MakeAllImplications(r + 1, gptr->FaninGates()[j]);
            MergeLearnedNodes(learned_nodes, next_level_learned_nodes);
            multi_learned_nodes.emplace_back(learned_nodes);
          }
        }
        // 如果有一个input不能是指定的值，则该情况不成立（取and）
        learned_nodes = ProcMultiLearnedNodes(multi_learned_nodes, true);
        ResetGateValue(set_cnt + all_imply_cnt);
        if (ExistConflictLearnedNode(learned_nodes)) {  // 如果有一个input不能是指定的值，则该情况不成立（取and）
          continue;
        }
        multi_ret_learned_nodes.emplace_back(learned_nodes);
      }
      if (multi_ret_learned_nodes.empty()) {
        std::vector<LearnedNode> learned_nodes;
        learned_nodes.emplace_back();
        learned_nodes[0].conflict = true;
				auto end_time = std::chrono::steady_clock::now();
				if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
					auto cost_time = std::chrono::duration<double>(end_time - start_time);
					LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::ScheduleXORFanInGates cost time: {:.5f}s", cost_time.count())
				}
        return learned_nodes;
      } else {
				auto end_time = std::chrono::steady_clock::now();
				if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
					auto cost_time = std::chrono::duration<double>(end_time - start_time);
					LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::ScheduleXORFanInGates cost time: {:.5f}s", cost_time.count())
				}
        return ProcMultiLearnedNodes(multi_ret_learned_nodes, false); // 这些情况取or
      }
    }

    std::vector<LearnedNode> RecursiveLearning::ScheduleMUXFanInGates(int r, Gate *gptr) {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::ScheduleMUXFanInGates")
			}
			auto start_time = std::chrono::steady_clock::now();
			std::vector<std::vector<LearnedNode>> multi_ret_learned_nodes;
      auto out_value = GetGateValue(gptr);
      auto MuxFanInGatesFunc = [&](int data_pin_idx) -> std::vector<LearnedNode> {
        std::vector<std::vector<LearnedNode>> multi_learned_nodes;
        std::vector<LearnedNode> learned_nodes;
        LearnedNode tmp_node;
        int set_cnt = 0;
        auto sv_status0 = SetGateValue(gptr->FaninGates()[data_pin_idx], out_value);
        if (sv_status0 == SetValueStatus::SV_SUCCESS) {
          set_cnt++;
        }
        tmp_node.gid = gptr->FaninGates()[data_pin_idx]->GetGId();
        tmp_node.logic_val = out_value;
        if (ShouldCountNode(gptr->FaninGates()[data_pin_idx])) {
          learned_nodes.emplace_back(tmp_node);
        }
        auto sel_val = data_pin_idx == 0 ? LogicValue::LOGIC_0 : LogicValue::LOGIC_1;
        auto sv_status2 = SetGateValue(gptr->FaninGates()[2], sel_val);
        if (sv_status2 == SetValueStatus::SV_SUCCESS) {
          set_cnt++;
        }
        tmp_node.gid = gptr->FaninGates()[2]->GetGId();
        tmp_node.logic_val = sel_val;
        if (ShouldCountNode(gptr->FaninGates()[2])) {
          learned_nodes.emplace_back(tmp_node);
        }
        if (sv_status0 == SetValueStatus::SV_CONFLICT || sv_status2 == SetValueStatus::SV_CONFLICT) {
          ResetGateValue(set_cnt);
          learned_nodes.clear();
          learned_nodes.emplace_back();
          learned_nodes[0].conflict = true;
          return learned_nodes;
        }
        int imply_cnt = 0;
        auto imply_res = Imply(gptr->FaninGates()[data_pin_idx]);
        imply_cnt += imply_res.imply_cnt;
        if (imply_res.conflict) {
          ResetGateValue(set_cnt + imply_cnt);
          learned_nodes.clear();
          learned_nodes.emplace_back();
          learned_nodes[0].conflict = true;
          return learned_nodes;
        }
        MergeLearnedNodes(learned_nodes, imply_res.learn_nodes);
        imply_res = Imply(gptr->FaninGates()[2]);
        imply_cnt += imply_res.imply_cnt;
        if (imply_res.conflict) {
          ResetGateValue(set_cnt + imply_cnt);
          learned_nodes.clear();
          learned_nodes.emplace_back();
          learned_nodes[0].conflict = true;
          return learned_nodes;
        }
        MergeLearnedNodes(learned_nodes, imply_res.learn_nodes);
        auto next_level_learned_nodes = MakeAllImplications(r + 1, gptr->FaninGates()[data_pin_idx]);
        MergeLearnedNodes(learned_nodes, next_level_learned_nodes);
        multi_learned_nodes.emplace_back(learned_nodes);
        next_level_learned_nodes = MakeAllImplications(r + 1, gptr->FaninGates()[2]);
        multi_learned_nodes.emplace_back(next_level_learned_nodes);
        return ProcMultiLearnedNodes(multi_learned_nodes, true);
      };
      auto learned_nodes = MuxFanInGatesFunc(0);
      multi_ret_learned_nodes.emplace_back(learned_nodes);
      learned_nodes = MuxFanInGatesFunc(1);
      multi_ret_learned_nodes.emplace_back(learned_nodes);
			auto end_time = std::chrono::steady_clock::now();
			if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::ScheduleMUXFanInGates cost time: {:.5f}s", cost_time.count())
			}
      return ProcMultiLearnedNodes(multi_ret_learned_nodes, false); // 这些情况取or
    }

    std::vector<LearnedNode> RecursiveLearning::ScheduleDFFDLATFanInGates(int r, Gate *gptr) {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::ScheduleDFFDLATFanInGates")
			}
			auto start_time = std::chrono::steady_clock::now();
			std::vector<LearnedNode> learned_nodes;
      return learned_nodes;
    }

    std::vector<LearnedNode> RecursiveLearning::ScheduleFanInGates(int r, Gate *gptr) {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::ScheduleFanInGates")
			}
			if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
				report_debug_mode_cnt_++;
				LOG_DEBUG("[DEBUG MODE] [RECURSIVE LEARNING] loop depth: {}, gid: {}, gtype: {}", r, gptr->GetGId(), GType2Name[gptr->GetGType()])
			}
			auto start_time = std::chrono::steady_clock::now();
			int set_cnt = 0;
      std::vector<LearnedNode> learned_nodes;
      LearnedNode tmp_node;
      SetValueStatus sv_status;
      ImplyResult imply_res;
      switch(gptr->GetGType()) {
        case GType::G_PI:
        case GType::G_TIE0:
        case GType::G_TIE1:
        case GType::G_TIEX:
          return learned_nodes;
        case GType::G_BUF:
        case GType::G_PO:
        case GType::G_ABUF:
        case GType::G_BRH:
          sv_status = SetGateValue(gptr->FaninGates()[0], GetGateValue(gptr));
          tmp_node.gid = gptr->FaninGates()[0]->GetGId();
          tmp_node.logic_val = GetGateValue(gptr);
          if (sv_status == SetValueStatus::SV_SUCCESS) {
            set_cnt++;
          } else if (sv_status == SetValueStatus::SV_CONFLICT) {
            learned_nodes.emplace_back();
            learned_nodes[0].conflict = true;
            return learned_nodes;
          }
          imply_res = Imply(gptr->FaninGates()[0]);
          if (imply_res.conflict) {
            ResetGateValue(set_cnt + imply_res.imply_cnt);
            learned_nodes.emplace_back();
            learned_nodes[0].conflict = true;
            return learned_nodes;
          }
          learned_nodes = MakeAllImplications(r + 1, gptr->FaninGates()[0]);
          if (ShouldCountNode(gptr->FaninGates()[0])) {
            learned_nodes.emplace_back(tmp_node);
          }
          ResetGateValue(1);
          return learned_nodes;
          break;
        case GType::G_NOT:
          sv_status = SetGateValue(gptr->FaninGates()[0], NOT[LogicV2IntV(GetGateValue(gptr))]);
          tmp_node.gid = gptr->FaninGates()[0]->GetGId();
          tmp_node.logic_val = NOT[LogicV2IntV(GetGateValue(gptr))];
          if (sv_status == SetValueStatus::SV_SUCCESS) {
            set_cnt++;
          } else if (sv_status == SetValueStatus::SV_CONFLICT) {
            learned_nodes.emplace_back();
            learned_nodes[0].conflict = true;
            return learned_nodes;
          }
          imply_res = Imply(gptr->FaninGates()[0]);
          if (imply_res.conflict) {
            ResetGateValue(set_cnt + imply_res.imply_cnt);
            learned_nodes.emplace_back();
            learned_nodes[0].conflict = true;
            return learned_nodes;
          }
          learned_nodes = MakeAllImplications(r + 1, gptr->FaninGates()[0]);
          if (ShouldCountNode(gptr->FaninGates()[0])) {
            learned_nodes.emplace_back(tmp_node);
          }
          ResetGateValue(1);
          return learned_nodes;
          break;
        case GType::G_AND:
          return ScheduleAndOrFanInGates(r, gptr, LogicValue::LOGIC_0, LogicValue::LOGIC_0);
        case GType::G_NAND:
          return ScheduleAndOrFanInGates(r, gptr, LogicValue::LOGIC_1, LogicValue::LOGIC_0);
        case GType::G_OR:
          return ScheduleAndOrFanInGates(r, gptr, LogicValue::LOGIC_1, LogicValue::LOGIC_1);
        case GType::G_NOR:
          return ScheduleAndOrFanInGates(r, gptr, LogicValue::LOGIC_0, LogicValue::LOGIC_1);
        case GType::G_XOR:
          return ScheduleXORFanInGates(r, gptr, false);
        case GType::G_XNOR:
          return ScheduleXORFanInGates(r, gptr, true);
        case GType::G_MUX:
          return ScheduleMUXFanInGates(r, gptr);
        case GType::G_DLAT:
        case GType::G_DFF:
          return ScheduleDFFDLATFanInGates(r, gptr);
        default:
          LOG_ERROR("gate type not supported, type: " +
                    std::to_string(static_cast<int>(gptr->GetGType())));
          assert(false);
          exit(1);
      }
			auto end_time = std::chrono::steady_clock::now();
			if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::ScheduleFanInGates cost time: {:.5f}s", cost_time.count())
			}
    }

    /// 类似and门且输出为1这种情况
    /// 输入的learned node不应当产生冲突
    /// 且这些learned node都应被满足

    /// 但如果是输出为0这种情况
    /// 只需要存在一个0即可
    /// 这些learned node是可以产生冲突的
    /// 但如果所有的learned node中都存在相同的gid-val
    /// 则说明如果要output为0，这个相同的gid-val也是成立的
    std::vector<LearnedNode> RecursiveLearning::ProcMultiLearnedNodes(std::vector<std::vector<LearnedNode>>& multi_learned_nodes,
                                                   bool node_relation_is_and) {   // and/or
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::ProcMultiLearnedNodes")
			}
			auto start_time = std::chrono::steady_clock::now();
			std::unordered_map<int32_t, LogicValue> gid2val;
      std::unordered_map<int32_t, int> gid_val_same_cnt;
      std::vector<LearnedNode> learned_nodes;
      for (auto & multi_learned_node : multi_learned_nodes) {
        std::unordered_map<int32_t, LogicValue> gid2val_in_one_iter;
        for (auto& learned_node: multi_learned_node) {
          if (node_relation_is_and) {
            learned_nodes.emplace_back(learned_node);
          }
          if (learned_node.conflict) {
            if (node_relation_is_and) {
              learned_nodes.clear();
              learned_nodes.emplace_back();
              learned_nodes[0].conflict = true;
              return learned_nodes;
            } else {
              break;
            }
          }
//          if (gid2val_in_one_iter.find(learned_node.gid) != gid2val_in_one_iter.end()) {
//            LOG_ERROR("gid2val_in_one_iter find repeated gid, gid: {}, val1: {}, val2: {}",
//                      learned_node.gid, LogicValue2Str[gid2val_in_one_iter[learned_node.gid]],
//                      LogicValue2Str[learned_node.logic_val])
//            assert(false);
//          }
//          gid2val_in_one_iter[learned_node.gid] = learned_node.logic_val;
          if (gid2val.find(learned_node.gid) == gid2val.end()) {
            gid2val[learned_node.gid] = learned_node.logic_val;
          } else if (gid2val[learned_node.gid] != learned_node.logic_val) {
            if (node_relation_is_and) { // 冲突
              learned_nodes.clear();
              learned_nodes.emplace_back();
              learned_nodes[0].conflict = true;
              return learned_nodes;
            }
          } else {
            gid_val_same_cnt[learned_node.gid]++;
          }
        }
      }
      if (!node_relation_is_and) { // 取相同的
        for (auto& gid_mp_iter: gid_val_same_cnt) {
          if (gid_mp_iter.second == multi_learned_nodes.size()) {
            LearnedNode tmp_node;
            tmp_node.gid = gid_mp_iter.first;
            tmp_node.logic_val = gid2val[tmp_node.gid];
            learned_nodes.emplace_back(tmp_node);
          }
        }
      }
			auto end_time = std::chrono::steady_clock::now();
			if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::ProcMultiLearnedNodes cost time: {:.5f}s", cost_time.count())
			}
      return learned_nodes;
    }

    ImplyResult RecursiveLearning::Imply(Gate* gptr, bool cnt_calcu_gate) {
			if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
				report_func_flow_cnt_++;
				LOG_INFO("[REPORT FUNCTION FLOW] RecursiveLearning::Imply")
			}
			auto start_time = std::chrono::steady_clock::now();
			ImplyResult imply_res;
      LearnedNode tmp_node;
      std::queue<Gate*> gid_q;
      for (auto& fanout_gptr: gptr->FanoutGates()) {
        if (!imply_gate_visited_[fanout_gptr->GetGId()]) {
          gid_q.push(fanout_gptr);
          imply_gate_visited_[fanout_gptr->GetGId()] = true;
        }
      }
      while(!gid_q.empty()) {
        auto t_gptr = gid_q.front();
        gid_q.pop();
        auto new_gval = Eval(t_gptr);
        auto sv_status = SetGateValue(t_gptr, new_gval, cnt_calcu_gate);
        tmp_node.gid = t_gptr->GetGId();
        tmp_node.logic_val = new_gval;
        if (ShouldCountNode(t_gptr)) {
          imply_res.learn_nodes.emplace_back(tmp_node);
        }
        if (sv_status == SetValueStatus::SV_SUCCESS) {
          for (auto& fanout_gptr: t_gptr->FanoutGates()) {
            if (!imply_gate_visited_[fanout_gptr->GetGId()]) {
              gid_q.push(fanout_gptr);
              imply_gate_visited_[fanout_gptr->GetGId()] = true;
            }
          }
          imply_res.imply_cnt++;
        } else if (sv_status == SetValueStatus::SV_CONFLICT) {
          if (!cnt_calcu_gate) { // calcu tie or cons
            LOG_ERROR("Error while calculate tie or constraint, gate: {}, ori val: {}, new val: {}",
                      t_gptr->GetInstName(), LogicValue2Str[GetGateValue(t_gptr)], LogicValue2Str[new_gval])
            assert(false);
          }
          imply_res.conflict = true;
          imply_res.learn_nodes.clear();
					auto end_time = std::chrono::steady_clock::now();
					if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
						auto cost_time = std::chrono::duration<double>(end_time - start_time);
						LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::Imply cost time: {:.5f}s", cost_time.count())
					}
          return imply_res;
        }
      }
			auto end_time = std::chrono::steady_clock::now();
			if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [RECURSIVE LEARNING] RecursiveLearning::Imply cost time: {:.5f}s", cost_time.count())
			}
      return imply_res;
    }
}