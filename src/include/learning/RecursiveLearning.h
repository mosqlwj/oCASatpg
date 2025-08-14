// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef ICTEST_RECURSIVELEARNING_H
#define ICTEST_RECURSIVELEARNING_H
#include <vector>
#include <queue>
#include <unordered_set>
#include <stack>
#include <fstream>
#include <algorithm>

#include "common/Define.h"
#include "netlist/PrimNetlist.h"
#include "util/Log.h"

namespace ictest {
    struct LearnedNode {
        int32_t gid;
        LogicValue logic_val;
        bool conflict {false};
    };
    struct ImplyResult {
        int imply_cnt{0};
        bool conflict{false};
        std::vector<LearnedNode> learn_nodes;
    };

    class RecursiveLearning {
    public:
        RecursiveLearning() {}
        void Setup(PrimNetlist* primitive_netlist, int r_max = 5) {
          pnlist_ = primitive_netlist;
          gate_vals_.resize(pnlist_->GetPrimNetlist().size(), LogicValue::LOGIC_X);
          gate_visited_.resize(pnlist_->GetPrimNetlist().size(), false);
          imply_gate_visited_.resize(pnlist_->GetPrimNetlist().size(), false);
          r_max_ = r_max;
        }

				void SetReportOption(bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
					LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
										debug_mode, r_detail_time, r_mem_usage, r_func_flow)
					debug_mode_ = debug_mode;
					report_detail_time_ = r_detail_time;
					report_mem_usage_ = r_mem_usage;
					report_func_flow_ = r_func_flow;
				}

			void RunRecursiveLearning();
    private:

        enum class GateJustStatus {
            UNJUST = 0,
            JUST,
            CONFLICT
        };
        enum class SetValueStatus {
            SV_CONFLICT = 0,
            SV_SUCCESS,
            SV_SAME
        };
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

        auto GetGateValue(Gate* gptr) {
          return gate_vals_[gptr->GetGId()];
        }

        SetValueStatus SetGateValue(const Gate *gptr, LogicValue logic_val, bool cnt_calcu_gate = true) {
          SetValueStatus sv_status;
          if (gate_vals_[gptr->GetGId()] != logic_val
          && gate_vals_[gptr->GetGId()] != LogicValue::LOGIC_X
          && logic_val != LogicValue::LOGIC_X) {
            return SetValueStatus::SV_CONFLICT;
          }
          if (gate_vals_[gptr->GetGId()] == LogicValue::LOGIC_X && logic_val != LogicValue::LOGIC_X) {
            if (cnt_calcu_gate) {
              calculated_gates_.push(gptr->GetGId());
            }
            gate_vals_[gptr->GetGId()] = logic_val;
            sv_status = SetValueStatus::SV_SUCCESS;
          } else {
            sv_status = SetValueStatus::SV_SAME;
          }
          return sv_status;
        }

        void ResetGateValue(int reset_cnt = -1) {
          if (reset_cnt > calculated_gates_.size()) {
            LOG_ERROR("reset_cnt > calculated_gates_.size(), {} > {}", reset_cnt, calculated_gates_.size())
            assert(false);
          }
          int cnt = 0;
          while (!calculated_gates_.empty() && (cnt < reset_cnt || reset_cnt == -1)) {
            cnt++;
            auto gid = calculated_gates_.top();
            calculated_gates_.pop();
            gate_vals_[gid] = LogicValue::LOGIC_X;
          }
        }

        LogicValue Eval(Gate* gptr) {
          LogicValue tmp_val;
          switch(gptr->GetGType()) {
            case GType::G_PI:
              return gate_vals_[gptr->GetGId()];
            case GType::G_TIE0:
              return LogicValue::LOGIC_0;
            case GType::G_TIE1:
              return LogicValue::LOGIC_1;
            case GType::G_TIEX:
              return LogicValue::LOGIC_X;
            case GType::G_BUF:
            case GType::G_PO:
            case GType::G_ABUF:
            case GType::G_BRH:
              return BUF[LogicV2IntV(gate_vals_[gptr->FaninGates()[0]->GetGId()])];
            case GType::G_NOT:
              return NOT[LogicV2IntV(gate_vals_[gptr->FaninGates()[0]->GetGId()])];
            case GType::G_AND:
              tmp_val = gate_vals_[gptr->FaninGates()[0]->GetGId()];
              for (int i = 1; i < gptr->FaninSize(); i++) {
                tmp_val = AND[LogicV2IntV(tmp_val)]
                [LogicV2IntV(gate_vals_[gptr->FaninGates()[i]->GetGId()])];
              }
              return tmp_val;
            case GType::G_NAND:
              tmp_val = gate_vals_[gptr->FaninGates()[0]->GetGId()];
              for (int i = 1; i < gptr->FaninSize(); i++) {
                tmp_val = AND[LogicV2IntV(tmp_val)]
                [LogicV2IntV(gate_vals_[gptr->FaninGates()[i]->GetGId()])];
              }
              tmp_val = NOT[LogicV2IntV(tmp_val)];
              return tmp_val;
            case GType::G_OR:
              tmp_val = gate_vals_[gptr->FaninGates()[0]->GetGId()];
              for (int i = 1; i < gptr->FaninSize(); i++) {
                tmp_val = OR[LogicV2IntV(tmp_val)]
                [LogicV2IntV(gate_vals_[gptr->FaninGates()[i]->GetGId()])];
              }
              return tmp_val;
            case GType::G_NOR:
              tmp_val = gate_vals_[gptr->FaninGates()[0]->GetGId()];
              for (int i = 1; i < gptr->FaninSize(); i++) {
                tmp_val = OR[LogicV2IntV(tmp_val)]
                [LogicV2IntV(gate_vals_[gptr->FaninGates()[i]->GetGId()])];
              }
              tmp_val = NOT[LogicV2IntV(tmp_val)];
              return tmp_val;
            case GType::G_XOR:
              tmp_val = gate_vals_[gptr->FaninGates()[0]->GetGId()];
              for (int i = 1; i < gptr->FaninSize(); i++) {
                tmp_val = XOR[LogicV2IntV(tmp_val)]
                [LogicV2IntV(gate_vals_[gptr->FaninGates()[i]->GetGId()])];
              }
              return tmp_val;
            case GType::G_XNOR:
              tmp_val = gate_vals_[gptr->FaninGates()[0]->GetGId()];
              for (int i = 1; i < gptr->FaninSize(); i++) {
                tmp_val = XOR[LogicV2IntV(tmp_val)]
                [LogicV2IntV(gate_vals_[gptr->FaninGates()[i]->GetGId()])];
              }
              tmp_val = NOT[LogicV2IntV(tmp_val)];
              return tmp_val;
            case GType::G_MUX: {
              LogicValue in0 =
                      gate_vals_[gptr->FaninGates()[1]->GetGId()],
                      in1 =
                      gate_vals_[gptr->FaninGates()[2]->GetGId()],
                      se =
                      gate_vals_[gptr->FaninGates()[0]->GetGId()];
              if (se == LogicValue::LOGIC_0) {
                return in0;
              } else if (se == LogicValue::LOGIC_1) {
                return in1;
              } else if (in0 == in1) {
                return in0;
              }
              return LogicValue::LOGIC_X;
            }
            case GType::G_DLAT:
            case GType::G_DFF:{
              // just one frame
              // initial value is X
              LogicValue set, reset, clock, data_in;

              set =
                      gate_vals_[gptr->FaninGates()[0]->GetGId()];
              reset =
                      gate_vals_[gptr->FaninGates()[1]->GetGId()];
              clock =
                      gate_vals_[gptr->FaninGates()[2]->GetGId()];
              data_in =
                      gate_vals_[gptr->FaninGates()[3]->GetGId()];
              if (set == LogicValue::LOGIC_1) {
                return LogicValue::LOGIC_1;
              } else if (reset == LogicValue::LOGIC_1) {
                return LogicValue::LOGIC_0;
              } else if (clock == LogicValue::LOGIC_1) {
                return data_in;
              }
              return LogicValue::LOGIC_X;
            }
            default:
              assert(false);
              LOG_ERROR("gate type not supported, type: " +
                        std::to_string(static_cast<int>(gptr->GetGType())));
              exit(1);
          }
        }

        GateJustStatus GetGateJustStatus(Gate *gptr) {
          auto gval = Eval(gptr);
          if (gval == LogicValue::LOGIC_X) {
            return GateJustStatus::UNJUST;
          }
          if (gate_vals_[gptr->GetGId()] == LogicValue::LOGIC_X) {
            return GateJustStatus::UNJUST;
          }
          if (gate_vals_[gptr->GetGId()] != gval) {
            return GateJustStatus::CONFLICT;
          }
          return GateJustStatus::JUST;
        }

        bool ExistConflictLearnedNode(std::vector<LearnedNode>& learned_nodes) {
          for (auto& learned_node: learned_nodes) {
            if (learned_node.conflict) {
              return true;
            }
          }
          return false;
        }

        void MergeLearnedNodes(std::vector<LearnedNode>& learned_nodes0, std::vector<LearnedNode>& learned_nodes1) {
          for (auto& ln: learned_nodes1) {
            learned_nodes0.emplace_back(ln);
          }
        }

        void PrintAllLearnedNodes(bool print_detail = false) {
          int learned_size = 0;
          for (auto& learned_pair: learned_nodes_) {
            if (!learned_pair.second.empty() && print_detail) {
              LOG_INFO("{:<25}", fmt::format("While gate {} is {}",
                                             pnlist_->GetPrimNetlist()[learned_pair.first.gid]->GetInstName(),
                                             LogicValue2Str[learned_pair.first.logic_val]))
            }
            if (print_detail) {
              for(auto& learned_node: learned_pair.second) {
                LOG_INFO("{:<20}", fmt::format("gate {} is {}",
                                               pnlist_->GetPrimNetlist()[learned_node.gid]->GetInstName(),
                                               LogicValue2Str[learned_node.logic_val]))
              }
            }
            learned_size += learned_pair.second.size();
          }
          LOG_INFO("{:<20}", fmt::format("Learned node size: {}, total gate size: {}",
                                         learned_size, pnlist_->GetPrimNetlist().size()))
        }

        bool ShouldCountNode(Gate* gptr) {
          if (gptr->GetGType() == GType::G_BUF
          || gptr->GetGType() == GType::G_ABUF
          || gptr->GetGType() == GType::G_TIE0
          || gptr->GetGType() == GType::G_TIE1
          || gptr->GetGType() == GType::G_TIEX
          || gptr->GetGType() == GType::G_BRH) {
            return false;
          }
          return true;
        }

        /// 类似and门且输出为1这种情况
        /// 输入的learned node不应当产生冲突
        /// 且这些learned node都应被满足

        /// 但如果是输出为0这种情况
        /// 只需要存在一个0即可
        /// 这些learned node是可以产生冲突的
        /// 但如果所有的learned node中都存在相同的gid-val
        /// 则说明如果要output为0，这个相同的gid-val也是成立的
        std::vector<LearnedNode> ProcMultiLearnedNodes(std::vector<std::vector<LearnedNode>>& multi_learned_nodes,
                                                       bool node_relation_is_and);
        std::vector<LearnedNode> ScheduleAndOrFanInGates(int r, Gate *gptr,
                                                         LogicValue out_ctrl_val,
                                                         LogicValue in_ctrl_val);
        std::vector<LearnedNode> ScheduleXORFanInGates(int r, Gate *gptr, bool is_xnor);
        std::vector<LearnedNode> ScheduleMUXFanInGates(int r, Gate *gptr);
        std::vector<LearnedNode> ScheduleDFFDLATFanInGates(int r, Gate *gptr);
        std::vector<LearnedNode> ScheduleFanInGates(int r, Gate *gptr);
        ImplyResult Imply(Gate* gptr, bool cnt_calcu_gate = true);
        std::vector<LearnedNode> MakeAllImplications(int r, Gate *gptr);

    private:
        PrimNetlist* pnlist_;
        std::vector<LogicValue> gate_vals_;
        std::stack<int32_t> calculated_gates_;
        std::vector<bool> gate_visited_;
        int r_max_{5};
        std::vector<std::pair<LearnedNode, std::vector<LearnedNode>>> learned_nodes_;

        // ---for imply---
        std::vector<bool> imply_gate_visited_;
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
}
#endif //ICTEST_RECURSIVELEARNING_H
