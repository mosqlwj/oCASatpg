// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "learning/StaticLearning.h"

#include "util/Log.h"

namespace ictest {
void StaticLearning::SetupNetlist(ictest::PrimNetlist* primitive_netlist) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::SetupNetlist")
	}
	auto start_time = std::chrono::steady_clock::now();
  LOG_ASSERT(primitive_netlist, "ERROR: primitive netlist is nullptr");
  pnlist_ = primitive_netlist;
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::SetupNetlist cost time: {:.5f}s", cost_time.count())
	}
}

static bool TmpCmp(Gate* a, Gate* b) {
  return a->GetInstName() < b->GetInstName();
}

void StaticLearning::RunStaticLearning() {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::RunStaticLearning")
	}
	auto start_time = std::chrono::steady_clock::now();
  static_learned_implications_ = std::vector<
      std::vector<std::vector<imply_node*>>>
      (pnlist_->NumGates(), std::vector<std::vector<imply_node *> >(2));
  // *_list_ 结构存储了用于bfs的门，event_list_存储用于Learn的门
  // tie/block_event_list_存储用于ImplyTie/ImplyBlocked的门
  event_list_ = std::vector<std::queue<Gate*>>(pnlist_->MaxLevel() + 1);
  tie_event_list_ = std::vector<std::queue<Gate*>>(pnlist_->MaxLevel() + 1);
  block_event_list_ = std::vector<std::unordered_set<Gate*>>(pnlist_->MaxLevel() + 1);
  // 当调用了一次Learn学习了一个新的(gptr,logic_val)对时，learned_id++
  // 该结构用于标记一个门是否在一次Learn中已经被访问了
  learned_id_ = 0;
  // 初始化所有的门的值为X
  for (auto gptr : pnlist_->GetPrimNetlist()) {
    pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ = LogicValue::LOGIC_X;
  }
  // 对tie住的门进行蕴含
  for (auto gptr : pnlist_->GetTieGates()) {
    GateStatus &gate_status = pnlist_->GetGateStatus()[gptr->GetGId()];
    if (gptr->GetGType() == GType::G_TIE0) {
      gate_status.logic_value_ = LogicValue::LOGIC_0;
      gate_status.tie_value_ = TieValue::TIE_0;
      ImplyTie(gptr);
    }
    if (gptr->GetGType() == GType::G_TIE1) {
      gate_status.logic_value_ = LogicValue::LOGIC_1;
      gate_status.tie_value_ = TieValue::TIE_1;
      ImplyTie(gptr);
    }
  }
  // 蕴含constraint门
  for (auto gptr : pnlist_->GetTMGates()) {
    GateStatus &gate_status = pnlist_->GetGateStatus()[gptr->GetGId()];
    if (pnlist_->GetTM2Values()[gptr->GetGId()] == LogicValue::LOGIC_0) {
      gate_status.ct_value_ = ConstraintValue::CT_0;
    } else if (pnlist_->GetTM2Values()[gptr->GetGId()] == LogicValue::LOGIC_1) {
      gate_status.ct_value_ = ConstraintValue::CT_1;
    }
    ImplyTie(gptr);
  }

  // 调用Learn函数来对(gptr, logic_val)进行学习
  for (auto& level : pnlist_->GetLevelPrimNetlist()) {
    for (auto g : level) {
      // 优化，只学习位于cell border的门
      if (g == nullptr || !g->IsCellBorder()) {
        continue;
      }
      // fanin size等于1时，该门不会能学到新的规则
      if ( g->FaninSize() == 1) continue;

      switch (g->GetGType()) {
        case GType::G_AND:
        case GType::G_NOR:

          Learn(g, LogicValue::LOGIC_1);
          if (g->FanoutSize() > 1) {
            Learn(g, LogicValue::LOGIC_0);
          }
          break;
        case GType::G_OR:
        case GType::G_NAND:
          Learn(g, LogicValue::LOGIC_0);
          if (g->FanoutSize() > 1) {
            Learn(g, LogicValue::LOGIC_1);
          }
          break;

        default:
          if (g->FanoutSize() > 1) {
            Learn(g, LogicValue::LOGIC_0);
            Learn(g, LogicValue::LOGIC_1);
          }
      }
    }
  }

  // 清理Learn使用的结构
  event_list_.clear();
  while (!stack_.empty()) stack_.pop();

  FindMuxSelBlock();
  // 蕴含因tie或constraint而blocked的门
  ImplyBlocked();

  LOG_INFO("Learned node size: {}, total gate size: {}", learned_size_, pnlist_->GetPrimNetlist().size())
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::RunStaticLearning cost time: {:.5f}s", cost_time.count())
	}
}

void StaticLearning::Learn(Gate* gptr, LogicValue logic_val) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::Learn")
	}
	auto start_time = std::chrono::steady_clock::now();
  if (pnlist_->GetGateStatus()[gptr->GetGId()].tie_value_ != TieValue::TIE_FREE) {
    return ;
  }

  // 用于存储学习到的规则
  snode_ = gptr;
  sval_ = LogicV2IntV(NOT[LogicV2IntV(logic_val)]);
  pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ = logic_val;
  stack_.push(gptr);

  // 推入要学习的门的队列
  PushEvent(gptr);
  // gid2mark_id_标识了Learn的次数（也就是gptr-logic_val组成的对）
  if (gid2mark_id_.size() != pnlist_->NumGates()) {
    gid2mark_id_.resize(pnlist_->NumGates() + 1);
  }
  gid2mark_id_[gptr->GetGId()] = ++learned_id_;
  // 将gptr的扇出门也推入队列
  ScheduleOutput(gptr);


  // LearningLoop负责对单个门进行学习，并返回是否产生冲突
  // （学习的门是从event_list_中取出的）
  if (!LearningLoop()) {
    // 如果返回false，则说明产生冲突，说明该门不能为当前值，也就是说当前门为tie 1 - val
    if (logic_val == LogicValue::LOGIC_1) {
      pnlist_->GetGateStatus()[gptr->GetGId()].tie_value_ = TieValue::TIE_0;
      pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ = LogicValue::LOGIC_0;
    }
    if (logic_val == LogicValue::LOGIC_0) {
      pnlist_->GetGateStatus()[gptr->GetGId()].tie_value_ = TieValue::TIE_1;
      pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ = LogicValue::LOGIC_1;
    }
    ImplyTie(gptr);
    // 清除队列
    for (int i = 0; i <= pnlist_->MaxLevel(); i++) {
      while (!event_list_[i].empty()) {
        gptr = event_list_[i].front();
        event_list_[i].pop();
        pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = false;
      }
    }
  }

  // 清除所有赋过值的门，设置逻辑值为初始值X
  while (!stack_.empty()) {
    if (pnlist_->GetGateStatus()[stack_.top()->GetGId()].tie_value_ ==
        TieValue::TIE_FREE) {
      pnlist_->GetGateStatus()[stack_.top()->GetGId()].logic_value_ =
          LogicValue::LOGIC_X;
    }
    pnlist_->GetGateStatus()[stack_.top()->GetGId()].is_scheduled_ = false;
    stack_.pop();
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::Learn cost time: {:.5f}s", cost_time.count())
	}
}

LogicValue StaticLearning::Eval(Gate* gptr) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::Eval")
	}
	if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
		report_debug_mode_cnt_++;
		LOG_DEBUG("[DEBUG MODE] [STATIC LEARNING] Imply gate: {}, gid: {}, type: {}", gptr->GetInstName(),
							gptr->GetGId(), GType2Name[gptr->GetGType()])
	}
	auto start_time = std::chrono::steady_clock::now();
  LogicValue tmp_val;
  switch(gptr->GetGType()) {
    case GType::G_PI:
      return pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_;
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
      return BUF[LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_)];
    case GType::G_NOT:
      return NOT[LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_)];
    case GType::G_AND:
      tmp_val =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      for (int i = 1; i < gptr->FaninSize(); i++) {
        tmp_val = AND[LogicV2IntV(tmp_val)]
                     [LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
      }
      return tmp_val;
    case GType::G_NAND:
      tmp_val =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      for (int i = 1; i < gptr->FaninSize(); i++) {
        tmp_val = AND[LogicV2IntV(tmp_val)]
                     [LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
      }
      tmp_val = NOT[LogicV2IntV(tmp_val)];
      return tmp_val;
    case GType::G_OR:
      tmp_val =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      for (int i = 1; i < gptr->FaninSize(); i++) {
        tmp_val = OR[LogicV2IntV(tmp_val)]
                     [LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
      }
      return tmp_val;
    case GType::G_NOR:
      tmp_val =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      for (int i = 1; i < gptr->FaninSize(); i++) {
        tmp_val = OR[LogicV2IntV(tmp_val)]
                    [LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
      }
      tmp_val = NOT[LogicV2IntV(tmp_val)];
      return tmp_val;
    case GType::G_XOR:
      tmp_val =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      for (int i = 1; i < gptr->FaninSize(); i++) {
        tmp_val = XOR[LogicV2IntV(tmp_val)]
                    [LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
      }
      return tmp_val;
    case GType::G_XNOR:
      tmp_val =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      for (int i = 1; i < gptr->FaninSize(); i++) {
        tmp_val = XOR[LogicV2IntV(tmp_val)]
                     [LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
      }
      tmp_val = NOT[LogicV2IntV(tmp_val)];
      return tmp_val;
    case GType::G_MUX: {
      LogicValue in0 =
                     pnlist_->GetGateStatus()[gptr->FaninGates()[1]->GetGId()].logic_value_,
                 in1 =
                     pnlist_->GetGateStatus()[gptr->FaninGates()[2]->GetGId()].logic_value_,
                 se =
                     pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;

      LogicValue cv0, cv1;
      if (in0 == LogicValue::LOGIC_S0) {
        cv0 = LogicValue::LOGIC_1;
      } else if (in0 == LogicValue::LOGIC_S1) {
        cv0 = LogicValue::LOGIC_0;
      } else {
        cv0 = in0;
      }
      if (in1 == LogicValue::LOGIC_S0) {
        cv1 = LogicValue::LOGIC_1;
      } else if (in1 == LogicValue::LOGIC_S1) {
        cv1 = LogicValue::LOGIC_0;
      } else {
        cv1 = in1;
      }

      if (se == LogicValue::LOGIC_0) {
        return in0;
      } else if (se == LogicValue::LOGIC_1) {
        return in1;
      } else if (in0 == in1) {
        return in0;
      } else if (se == LogicValue::LOGIC_S1 &&
                 cv0 != LogicValue::LOGIC_X &&
                 cv1 != LogicValue::LOGIC_X) {
        return cv0 == LogicValue::LOGIC_0 ? LogicValue::LOGIC_S1 : LogicValue::LOGIC_S0;
      } else if (se == LogicValue::LOGIC_S0 &&
                 cv0 != LogicValue::LOGIC_X &&
                 cv1 != LogicValue::LOGIC_X) {
        return cv0 == LogicValue::LOGIC_0 ? LogicValue::LOGIC_S0 : LogicValue::LOGIC_S1;
      } else {
        return LogicValue::LOGIC_X;
      }
    }
    case GType::G_DLAT:
    case GType::G_DFF:{
      // just one frame
      // initial value is X
      LogicValue set, reset, clock, data_in;

      set =
          pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_;
      reset =
          pnlist_->GetGateStatus()[gptr->FaninGates()[1]->GetGId()].logic_value_;
      clock =
          pnlist_->GetGateStatus()[gptr->FaninGates()[2]->GetGId()].logic_value_;
      data_in =
          pnlist_->GetGateStatus()[gptr->FaninGates()[3]->GetGId()].logic_value_;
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

StaticLearning::ImplyFuncRet StaticLearning::Imply(Gate* gptr) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::Imply")
	}
	auto start_time = std::chrono::steady_clock::now();
  pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = false;
  if (gptr->GetInstName().substr(0, 4) != "STEM" && DEBUG) {
		if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
			report_debug_mode_cnt_++;
			LOG_DEBUG("[DEBUG MODE] [STATIC LEARNING] {}", gptr->GetInstName());
		}
  }
  for (auto fanin_gptr : gptr->FaninGates()) {
    // 该门已经在当前的Learn中被访问过了
    if (gid2mark_id_[fanin_gptr->GetGId()] == learned_id_) {
      gid2mark_id_[gptr->GetGId()] = learned_id_;
      break;
    }
  }


  // Eval函数是通过gptr所有的扇入门的值来计算gptr的值
  // 计算后会产生如下结果：
  // 两者相同，向前蕴含
  // g_logic_v == 1  gptr->val == 1
  // g_logic_v == 0  gptr->val == 0
  // g_logic_v == x  gptr->val == x

  // gptr的值为x，而g_logic_v被计算出了新的值，则向前蕴含
  // g_logic_v == 1  gptr->val == x
  // g_logic_v == 0  gptr->val == x

  // gptr存在值，但g_logic_v计算出了x，说明后向存在门的值未被确定，则向后蕴含
  // g_logic_v == x  gptr->val == 0
  // g_logic_v == x  gptr->val == 1

  // 冲突
  // g_logic_v == 1  gptr->val == 0
  // g_logic_v == 0  gptr->val == 1
  LogicValue g_logic_v = Eval(gptr);
	if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
		report_debug_mode_cnt_++;
		LOG_DEBUG("[DEBUG MODE] [STATIC LEARNING] gate val: {}", LogicValue2Str[g_logic_v])
	}

  if (g_logic_v == pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_) {
    if (g_logic_v != LogicValue::LOGIC_X) {
      pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
    }
    return FORWARD;
  }

  // gptr的值为x，而g_logic_v被计算出了新的值，则向前蕴含
  if (LogicValue::LOGIC_X ==
      pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_) {
    pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ = g_logic_v;
    stack_.push(gptr);
    pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;

    ScheduleOutput(gptr);
    StoreLearning(gptr, g_logic_v);
    return FORWARD;
  } else if (g_logic_v != LogicValue::LOGIC_X) {  // 冲突
    return CONFLICT;
  }

  // gptr存在值，但g_logic_v计算出了x，说明后向存在门的值未被确定，则向后蕴含
  LogicValue v1;
  int numX, selected;
  switch (gptr->GetGType()) {
    case GType::G_AND:
    case GType::G_NAND:
    case GType::G_OR:
    case GType::G_NOR:

      v1 = (gptr->GetGType() == GType::G_AND || gptr->GetGType() == GType::G_NOR)
               ? LogicValue::LOGIC_1 : LogicValue::LOGIC_0;
      // 如果gptr的值是非control值，则所有的扇入门都是非control值
      if (pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ == v1) {
        pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
        for (auto fanin_gptr : gptr->FaninGates()) {
          if (pnlist_->GetGateStatus()[fanin_gptr->GetGId()].logic_value_ ==
              LogicValue::LOGIC_X) {
            pnlist_->GetGateStatus()[fanin_gptr->GetGId()].logic_value_ =
                gptr->GetNonCtrInVal();
            stack_.push(fanin_gptr);
            PushEvent(fanin_gptr);
            ScheduleOutput(fanin_gptr);
          }
        }

        return BACKWARD;
      } else {
        // 如果gptr的值是control值
        // 设gptr有n个输入，如果n-1个扇入门的值都是非control值，则剩下的一个是control值
        bool have_control_input = false;
        for (int i = numX = 0; i < gptr->FaninSize(); i++) {
          if (pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_ ==
              LogicValue::LOGIC_X) {
            numX++;
            selected = i;
          } else {
            if (pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_ ==
                gptr->GetCtrInVal()) {
              have_control_input = true;
            }
          }
        }

        if (numX == 1 && !have_control_input) {
          pnlist_->GetGateStatus()[gptr->FaninGates()[selected]->GetGId()].logic_value_ = gptr->GetCtrInVal();
          pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
          stack_.push(gptr->FaninGates()[selected]);
          PushEvent(gptr->FaninGates()[selected]);
          ScheduleOutput(gptr->FaninGates()[selected]);
          return BACKWARD;
        }
      }
      break;
    case GType::G_ABUF:
    case GType::G_BUF:
    case GType::G_PO:
      // 扇入门的值等于扇出门的值
      pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_ =
          pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_;
      pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
      stack_.push(gptr->FaninGates()[0]);
      PushEvent(gptr->FaninGates()[0]);
      ScheduleOutput(gptr->FaninGates()[0]);
      return BACKWARD;
    case GType::G_NOT:
      // 扇入门的值等于！扇出门的值
      pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_ =
          NOT[LogicV2IntV(pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_)];
      pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
      stack_.push(gptr->FaninGates()[0]);
      PushEvent(gptr->FaninGates()[0]);
      ScheduleOutput(gptr->FaninGates()[0]);
      return BACKWARD;
    case GType::G_XOR: {
      // 如果xor门有n个输入， n-1个输入值不等于x，有一个输入门的值等于x
      // 则可以计算出n-1个输入值的xor结果，推断出最后一个门的值
      LogicValue xor_input_val = LogicValue::LOGIC_X;
      int xor_input_first = -1;

      for (int i = numX = 0; i < gptr->FaninSize(); i++) {
        if (pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_ ==
            LogicValue::LOGIC_X) {
          numX++;
          selected = i;
        } else {
          if (xor_input_first < 0) {
            xor_input_first = i;
            xor_input_val =
                pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_;
          } else {
            xor_input_val = int_v2logic_v[LogicV2IntV(xor_input_val) ^
                            LogicV2IntV(pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_)];
          }
        }
      }

      if (numX == 1) {

        LogicValue logic_val =
            pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ ==
                    LogicValue::LOGIC_0 ? xor_input_val : NOT[LogicV2IntV(xor_input_val)];

        pnlist_->GetGateStatus()[gptr->FaninGates()[selected]->GetGId()].logic_value_ = logic_val;
        pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
        stack_.push(gptr->FaninGates()[selected]);
        PushEvent(gptr->FaninGates()[selected]);
        ScheduleOutput(gptr->FaninGates()[selected]);
        return BACKWARD;
      }
      break;
    }
    case GType::G_XNOR: {
      // 和xor一样
      LogicValue xnor_input_val = LogicValue::LOGIC_X;
      int xnor_input_first = -1;

      for (int i = numX = 0; i < gptr->FaninSize(); i++) {
        if (pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_ ==
            LogicValue::LOGIC_X) {
          numX++;
          selected = i;
        } else {
          if (xnor_input_first < 0) {
            xnor_input_first = i;
            xnor_input_val =
                pnlist_->GetGateStatus()[gptr->FaninGates()[i]->GetGId()].logic_value_;
          } else {
            xnor_input_val = int_v2logic_v[LogicV2IntV(xnor_input_val) ^
                                          LogicV2IntV(pnlist_->GetGateStatus()
                                                           [gptr->FaninGates()[i]->GetGId()]
                                                               .logic_value_)];
          }
        }
      }

      if (numX == 1) {

        LogicValue logic_val =
            pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_ ==
                    LogicValue::LOGIC_1 ? xnor_input_val : NOT[LogicV2IntV(xnor_input_val)];

        pnlist_->GetGateStatus()[gptr->FaninGates()[selected]->GetGId()].logic_value_ = logic_val;
        pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
        stack_.push(gptr->FaninGates()[selected]);
        PushEvent(gptr->FaninGates()[selected]);
        ScheduleOutput(gptr->FaninGates()[selected]);
        return BACKWARD;
      }
      break;
    }
    case GType::G_BRH: {
      // 和buf一样
      if (pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_ ==
          LogicValue::LOGIC_X) {
        pnlist_->GetGateStatus()[gptr->FaninGates()[0]->GetGId()].logic_value_ =
            pnlist_->GetGateStatus()[gptr->GetGId()].logic_value_;
        pnlist_->GetGateStatus()[gptr->GetGId()].is_scheduled_ = true;
        stack_.push(gptr->FaninGates()[0]);
        PushEvent(gptr->FaninGates()[0]);
        ScheduleOutput(gptr->FaninGates()[0]);
        return BACKWARD;
      }
      break;
    }
    case GType::G_MUX: {
      // TODO: add suppport
      break;
    }
    case GType::G_DLAT:
    case GType::G_DFF: {
      // TODO: add suppport
      break;
    }
    case GType::G_TIEX: {
      break;
    }
    default:
      assert(false);
      LOG_ERROR("no such gate type, type: " + std::to_string(static_cast<int>(gptr->GetGType())));
      exit(10);
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::Imply cost time: {:.5f}s", cost_time.count())
	}
  return FORWARD;
}

void StaticLearning::StoreLearning(Gate* gptr, LogicValue logic_val) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::StoreLearning")
	}
	auto start_time = std::chrono::steady_clock::now();
  if (gptr->FaninGates().size() < 2) return;
  if (gid2mark_id_[gptr->GetGId()] != learned_id_) return;

  // StaticLearning Criterion (1)
  // the gate output requires all inputs to have non-controlling values.
  switch (gptr->GetGType()) {
    case GType::G_AND:
    case GType::G_NOR:
      if (logic_val == LogicValue::LOGIC_0) {
        return;
      }
      break;
    case GType::G_OR:
    case GType::G_NAND:
      if (logic_val == LogicValue::LOGIC_1) {
        return;
      }
      break;
    case GType::G_XOR:
    case GType::G_XNOR:
      break;
    default:
      return;
  }

  //cout << "store learning while performing implication of: " << snode->GetId() << endl;
  static_learned_implications_[gptr->GetGId()][LogicV2IntV(NOT[LogicV2IntV(logic_val)])].
      push_back(new imply_node(snode_, sval_));
	if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
		report_debug_mode_cnt_++;
		LOG_DEBUG("[DEBUG MODE] [STATIC LEARNING] gid: {}, gval: {} --> node_id: {}, node_val: {}",
							gptr->GetGId(), LogicValue2Str[logic_val], snode_->GetGId(), sval_)
	}
  learned_size_++;
  //_static_learned_implications[snode->_id][not_table_nine[sval]].push_back(new imply_node(decision_node, val));
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::StoreLearning cost time: {:.5f}s", cost_time.count())
	}
}

bool StaticLearning::LearningLoop() {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::LearningLoop")
	}
	auto start_time = std::chrono::steady_clock::now();
  int i, start, status;
  Gate *g;
  bool backward = false;
  start = 0;

  while (true) {

    // 向后蕴含
    if (backward) {
      for (i = start; i >= 0; i--) {
        while (!event_list_[i].empty()) {
          g = event_list_[i].front();
          event_list_[i].pop();
//          std::cout << "back " << g->GetInstName() << std::endl;

          if ((status = Imply(g)) == CONFLICT) {
            return false;
          }

        }
      }
    }

    // 向前蕴含
    backward = false;
    for (i = 0; i <= pnlist_->MaxLevel(); i++) {
      while (!event_list_[i].empty()) {
        g = event_list_[i].front();
        event_list_[i].pop();

//        std::cout << "front " << g->GetInstName() << std::endl;
        if ((status = Imply(g)) == CONFLICT) {
          return false;
        } else if (status == BACKWARD) {
          // 下一次的向后蕴含从i - 1开始
          start = i - 1;
          backward = true;
          break;
        }

      }
      if (backward) break;
    }
    // 如果既不能向后蕴含也不能先前蕴含，则返回
    if (!backward) break;
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::LearningLoop cost time: {:.5f}s", cost_time.count())
	}
  return true;
}

void StaticLearning::ImplyTie(Gate* tie_gptr) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::ImplyTie")
	}
	auto start_time = std::chrono::steady_clock::now();
  //TODO optimize this level event
  tie_event_list_[tie_gptr->GetDPI()].push(tie_gptr);

  for (int level = tie_gptr->GetDPI(); level < tie_event_list_.size(); level++) {
    while (!tie_event_list_[level].empty()) {
      auto gptr = tie_event_list_[level].front();
      tie_event_list_[level].pop();

      for (auto fanout_gptr : gptr->FanoutGates()) {
        if (pnlist_->GetGateStatus()[fanout_gptr->GetGId()].ct_value_ !=
                ConstraintValue::CT_FREE &&
            pnlist_->GetGateStatus()[fanout_gptr->GetGId()].tie_value_ !=
                TieValue::TIE_FREE) {
          continue;
        }

        // fanout tie 值
        TieValue fanout_tie_v = TieValue::TIE_FREE,
        // gptr 当前门 tie 值
            gptr_tie_v = pnlist_->GetGateStatus()[gptr->GetGId()].tie_value_;
        // fanout constraint 值
        ConstraintValue fanout_ct_v = ConstraintValue::CT_FREE,
        // gptr 当前门 constraint 值
            gptr_ct_v = pnlist_->GetGateStatus()[gptr->GetGId()].ct_value_;
        GType fanout_g_type = fanout_gptr->GetGType();
        LogicValue gptr_tie_logic_v = LogicValue::LOGIC_X,
                   gptr_ct_logic_v = LogicValue::LOGIC_X;

        if (gptr_tie_v == TieValue::TIE_0) {
          gptr_tie_logic_v = LogicValue::LOGIC_0;
        }
        if (gptr_tie_v == TieValue::TIE_1) {
          gptr_tie_logic_v = LogicValue::LOGIC_1;
        }
        if (gptr_ct_v == ConstraintValue::CT_0) {
          gptr_ct_logic_v = LogicValue::LOGIC_0;
        }
        if (gptr_ct_v == ConstraintValue::CT_1) {
          gptr_ct_logic_v = LogicValue::LOGIC_1;
        }
        // 根據fanout gate的類型，判斷fanout的tie值
        if (fanout_g_type == GType::G_BUF ||
            fanout_g_type == GType::G_ABUF ||
            fanout_g_type == GType::G_BRH ||
            fanout_g_type == GType::G_PO) {
          // buf等门的计算
          fanout_tie_v = gptr_tie_v;
          fanout_ct_v = gptr_ct_v;
        } else if (fanout_g_type == GType::G_NOT) {
          // not
          if (gptr_tie_v == TieValue::TIE_0) {
            fanout_tie_v = TieValue::TIE_1;
          }
          if (gptr_tie_v == TieValue::TIE_1) {
            fanout_tie_v = TieValue::TIE_0;
          }
          if (gptr_ct_v == ConstraintValue::CT_0) {
            fanout_ct_v = ConstraintValue::CT_1;
          }
          if (gptr_ct_v == ConstraintValue::CT_1) {
            fanout_ct_v = ConstraintValue::CT_0;
          }
        } else if (fanout_g_type == GType::G_MUX) {
          // mux的计算
          Gate *a_gptr = fanout_gptr->FaninGates()[1];
          Gate *b_gptr = fanout_gptr->FaninGates()[2];
          Gate *sel_gptr = fanout_gptr->FaninGates()[0];

          TieValue a_tie_v = pnlist_->GetGateStatus()[a_gptr->GetGId()].tie_value_;
          TieValue b_tie_v = pnlist_->GetGateStatus()[b_gptr->GetGId()].tie_value_;
          TieValue sel_tie_v = pnlist_->GetGateStatus()[sel_gptr->GetGId()].tie_value_;

          ConstraintValue a_constraint =
              pnlist_->GetGateStatus()[a_gptr->GetGId()].ct_value_;
          ConstraintValue b_constraint =
              pnlist_->GetGateStatus()[b_gptr->GetGId()].ct_value_;
          ConstraintValue sel_constraint =
              pnlist_->GetGateStatus()[sel_gptr->GetGId()].ct_value_;
          // 如果a的tie/ct值等于b，则输出值等于a的
          if (a_tie_v == b_tie_v && a_tie_v != TieValue::TIE_FREE) {
            fanout_tie_v = a_tie_v;
            if (sel_gptr->GetDPI() >= 0) {
              pnlist_->GetGateStatus()[sel_gptr->GetGId()].is_blocked_ = true;
              block_event_list_[sel_gptr->GetDPI()].insert(sel_gptr);
            }
          } else if (sel_tie_v == TieValue::TIE_0) {
            // 如果sel tie0，则输出值等于a
            fanout_tie_v = a_tie_v;
            if (b_gptr->GetDPI() >= 0) {
              pnlist_->GetGateStatus()[b_gptr->GetGId()].is_blocked_ = true;
              block_event_list_[b_gptr->GetDPI()].insert(b_gptr);
            }
          } else if (sel_tie_v == TieValue::TIE_1) {
            // 如果sel tie1，则输出值等于b
            fanout_tie_v = b_tie_v;
            if (a_gptr->GetDPI() >= 0) {
              pnlist_->GetGateStatus()[a_gptr->GetGId()].is_blocked_ = true;
              block_event_list_[a_gptr->GetDPI()].insert(a_gptr);
            }
          }

          if (sel_constraint == ConstraintValue::CT_0) {
            // constraint和tie一样处理
            fanout_ct_v = a_constraint;
            if (b_gptr->GetDPI() >= 0) {
              pnlist_->GetGateStatus()[b_gptr->GetGId()].is_blocked_by_constraint_ = true;
              block_event_list_[b_gptr->GetDPI()].insert(b_gptr);
            }
          } else if (sel_constraint == ConstraintValue::CT_1) {
            fanout_ct_v = b_constraint;
            if (a_gptr->GetDPI() >= 0) {
              pnlist_->GetGateStatus()[a_gptr->GetGId()].is_blocked_by_constraint_ = true;
              block_event_list_[a_gptr->GetDPI()].insert(a_gptr);
            }

          }
        } else if (fanout_g_type == GType::G_DFF ||
                   fanout_g_type == GType::G_DLAT) {
          // dff和dlat的计算
          TieValue set =
              pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[0]->GetGId()].tie_value_;
          TieValue reset =
              pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[1]->GetGId()].tie_value_;
          TieValue clk =
              pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[2]->GetGId()].tie_value_;
          TieValue data_in =
              pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[3]->GetGId()].tie_value_;
          //set reset clock is tie
          if (set == TieValue::TIE_1) {
            fanout_tie_v = TieValue::TIE_1;
          } else if (reset == TieValue::TIE_1) {
            fanout_tie_v = TieValue::TIE_0;
          } else if (clk == TieValue::TIE_1) {
            fanout_tie_v = data_in;
          }
        } else if (fanout_g_type == GType::G_XOR ||
                   fanout_g_type == GType::G_XNOR) {
          // xor和xnor的计算
          //                    // two input is tie
          //                    if(fanout_gptr->GetFaninsSize() != 2){
          //                        continue;
          //                    }

          // 如果输入存在tie free，则输出tie free
          // 根据xor运算计算
          auto a_tie_v =
              pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[0]->GetGId()].tie_value_;
          auto a_ct_v =
              pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[0]->GetGId()].ct_value_;
          for (int i = 1; i < fanout_gptr->FaninSize(); i++) {
            auto b_tie_v =
                pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[i]->GetGId()].tie_value_;
            if (a_tie_v == b_tie_v && a_tie_v != TieValue::TIE_FREE) {
              a_tie_v = TieValue::TIE_0;
            } else if (a_tie_v != b_tie_v && a_tie_v != TieValue::TIE_FREE &&
                       b_tie_v != TieValue::TIE_FREE) {
              a_tie_v = TieValue::TIE_1;
            } else if (a_tie_v == TieValue::TIE_FREE || b_tie_v == TieValue::TIE_FREE) {
              a_tie_v = TieValue::TIE_FREE;
              break;
            }
          }
          fanout_tie_v = a_tie_v;
          for (int i = 1; i < fanout_gptr->FaninSize(); i++) {
            auto b_ct_v =
                pnlist_->GetGateStatus()[fanout_gptr->FaninGates()[0]->GetGId()].ct_value_;
            if (a_ct_v == b_ct_v
                && a_ct_v != ConstraintValue::CT_FREE
                && b_ct_v != ConstraintValue::CT_FREE) {

              a_ct_v = ConstraintValue::CT_0;

            } else if (a_ct_v != b_ct_v
                       && a_ct_v != ConstraintValue::CT_FREE
                       && b_ct_v != ConstraintValue::CT_FREE) {

              a_ct_v = ConstraintValue::CT_1;

            } else if (a_ct_v == ConstraintValue::CT_FREE
                       || b_ct_v == ConstraintValue::CT_FREE) {
              a_ct_v = ConstraintValue::CT_FREE;
              break;
            }
          }
          fanout_ct_v = a_ct_v;
          // xnor = ~(xor)
          if (fanout_gptr->GetGType() == GType::G_XNOR) {
            if (fanout_tie_v == TieValue::TIE_0) {
              fanout_tie_v = TieValue::TIE_1;
            } else if (fanout_tie_v == TieValue::TIE_1) {
              fanout_tie_v = TieValue::TIE_0;
            }
            if (fanout_ct_v == ConstraintValue::CT_0) {
              fanout_ct_v = ConstraintValue::CT_1;
            } else if (fanout_ct_v == ConstraintValue::CT_1) {
              fanout_ct_v = ConstraintValue::CT_0;
            }
          }
        } else if (fanout_gptr->GetCtrInVal() == gptr_tie_logic_v) {
          // 如果存在control输入值，则输出值为control值
          // 同时，其他的输入门被block
          if (fanout_gptr->GetCtrOutVal() == LogicValue::LOGIC_0) {
            fanout_tie_v = TieValue::TIE_0;
          }
          if (fanout_gptr->GetCtrOutVal() == LogicValue::LOGIC_1) {
            fanout_tie_v = TieValue::TIE_1;
          }
          if (fanout_tie_v != TieValue::TIE_FREE) {
            for (auto fanout_fanin_g : fanout_gptr->FaninGates()) {
              if (fanout_fanin_g != gptr) {
                if (fanout_fanin_g->GetDPI() >= 0) {
                  pnlist_->GetGateStatus()[fanout_fanin_g->GetGId()].is_blocked_ = true;
                  block_event_list_[fanout_fanin_g->GetDPI()].insert(fanout_fanin_g);
                }
              }
            }
          }
        } else if (fanout_gptr->GetCtrInVal() == gptr_ct_logic_v) {
          // 和tie一样
          if (fanout_gptr->GetCtrOutVal() == LogicValue::LOGIC_0) {
            fanout_ct_v = ConstraintValue::CT_0;
          }
          if (fanout_gptr->GetCtrOutVal() == LogicValue::LOGIC_1) {
            fanout_ct_v = ConstraintValue::CT_1;
          }
          if (fanout_ct_v != ConstraintValue::CT_FREE) {
            for (auto fanout_fanin_g : fanout_gptr->FaninGates()) {
              if (fanout_fanin_g->GetGId() == gptr->GetGId() ||
                  fanout_fanin_g->GetDPI() < 0) {
                continue;
              }
              pnlist_->GetGateStatus()[fanout_fanin_g->GetGId()].is_blocked_by_constraint_ = true;
              block_event_list_[fanout_fanin_g->GetDPI()].insert(fanout_fanin_g);
            }
          }
        } else if (fanout_gptr->GetNonCtrInVal() != LogicValue::LOGIC_X) {
          // 如果所有的输入值都是non control值，则输出值为non control值
          int count = 0;
          int constraint_count = 0;

          TieValue tie_v = TieValue::TIE_FREE;
          ConstraintValue ct_v = ConstraintValue::CT_FREE;

          if (fanout_gptr->GetNonCtrInVal() == LogicValue::LOGIC_0) {
            tie_v = TieValue::TIE_0;
            ct_v = ConstraintValue::CT_0;
          } else {
            tie_v = TieValue::TIE_1;
            ct_v = ConstraintValue::CT_1;
          }
          for (auto fanout_fanin_gptr : fanout_gptr->FaninGates()) {
            if (pnlist_->GetGateStatus()[fanout_fanin_gptr->GetGId()].tie_value_ ==
                tie_v) {
              count++;
            }
            if (pnlist_->GetGateStatus()[fanout_fanin_gptr->GetGId()].ct_value_ ==
                ct_v) {
              constraint_count++;
            }
          }
          if (count == fanout_gptr->FaninSize()) {
            if (fanout_gptr->GetNonCtrOutVal() == LogicValue::LOGIC_0) {
              fanout_tie_v = TieValue::TIE_0;
            } else {
              fanout_tie_v = TieValue::TIE_1;
            }
          }
          if (constraint_count == fanout_gptr->FaninSize()) {
            fanout_ct_v = ct_v;
          }
        }

        // 更新扇出门的tie值和ct值，并推入tie_event_list_,供下次循环使用
        if (fanout_tie_v != TieValue::TIE_FREE) {
          pnlist_->GetGateStatus()[fanout_gptr->GetGId()].tie_value_ = fanout_tie_v;
          if (fanout_tie_v == TieValue::TIE_1) {
            pnlist_->GetGateStatus()[fanout_gptr->GetGId()].logic_value_ =
                LogicValue::LOGIC_1;
          }
          if (fanout_tie_v == TieValue::TIE_0) {
            pnlist_->GetGateStatus()[fanout_gptr->GetGId()].logic_value_ =
                LogicValue::LOGIC_0;
          }
          tie_event_list_[fanout_gptr->GetDPI()].push(fanout_gptr);
        }
        if (fanout_ct_v != ConstraintValue::CT_FREE) {
          pnlist_->GetGateStatus()[fanout_gptr->GetGId()].ct_value_ = fanout_ct_v;
          tie_event_list_[fanout_gptr->GetDPI()].push(fanout_gptr);
        }
      }
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::ImplyTie cost time: {:.5f}s", cost_time.count())
	}
}

void StaticLearning::ImplyBlocked() {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::ImplyBlocked")
	}
	auto start_time = std::chrono::steady_clock::now();
  for (int level = tie_event_list_.size() - 1; level >= 0; level--) {
    //            cout<<level<<endl;
    for (const auto &gptr : block_event_list_[level]) {
      if (gptr->GetGType() != GType::G_BRH) {
        // 如果一个门被block了，则他所有的fanin都被block
        for (auto fanin : gptr->FaninGates()) {
          if (fanin->GetDPI() >= 0) {
            if (pnlist_->GetGateStatus()[gptr->GetGId()].is_blocked_) {
              pnlist_->GetGateStatus()[fanin->GetGId()].is_blocked_ = true;
            }
            if (pnlist_->GetGateStatus()[gptr->GetGId()].is_blocked_by_constraint_) {
              pnlist_->GetGateStatus()[fanin->GetGId()].is_blocked_by_constraint_ = true;
            }
            block_event_list_[fanin->GetDPI()].insert(fanin);
          }
        }

      } else {
        // 如果是branch类型，得其他所有的branch都被block了，fanin才是被block
        auto fanin = gptr->FaninGates()[0];
        auto block = true;
        auto block_by_ct = true;
        int block_count = 0;
        int constraint_block = 0;
        for (auto other_gptr: fanin->FanoutGates()) {

          if (pnlist_->GetGateStatus()[other_gptr->GetGId()].is_blocked_) {
            block = true;
            block_count++;
            constraint_block++;
          }
          else if (pnlist_->GetGateStatus()[other_gptr->GetGId()].is_blocked_by_constraint_) {
            block_by_ct = true;
            constraint_block++;
          }

        }
        if (block_count == fanin->FanoutSize()) {
          if (fanin->GetDPI() >= 0) {
            pnlist_->GetGateStatus()[fanin->GetGId()].is_blocked_ = true;
            block_event_list_[fanin->GetDPI()].insert(fanin);
          }
        }
        if (block_by_ct
            && constraint_block == fanin->FanoutSize()) {
          if (fanin->GetDPI() >= 0) {
            pnlist_->GetGateStatus()[fanin->GetGId()].is_blocked_by_constraint_ = true;
            block_event_list_[fanin->GetDPI()].insert(fanin);
          }
        }
      }
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::ImplyBlocked cost time: {:.5f}s", cost_time.count())
	}
}

bool StaticLearning::GetSingleInput(Gate*& gptr, int& symbol) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::GetSingleInput")
	}
	auto start_time = std::chrono::steady_clock::now();
  // imply backward only with not stem buf
  switch (gptr->GetGType()) {
      //        case GType::G_NAND:
      //        case GType::G_AND:
      //        case GType::G_NOR:
      //        case GType::G_OR: {
      //            GateStatus s = GateStatus::TIE0;
      //            Gate *fanin_gate;
      //            int fanin_count = 0;
      //            if (gptr->GetNonCtrInVal() == 1) {
      //                s = GateStatus::TIE1;
      //            }
      //            for (auto fanin: gptr->GetAllFanins()) {
      //                if (fanin->GetGateStatus() == s) {
      //                    fanin_count++;
      //                } else if (fanin->GetGateStatus() == GateStatus::FREE) {
      //                    fanin_gate = fanin;
      //                }
      //            }
      //            if (fanin_count == gptr->GetFaninsSize() - 1) {
      //                gptr = fanin_gate;
      //                if (gptr->GetLogicType() == G_NOR || gptr->GetLogicType() == G_NAND) {
      //                    symbol = 1 - symbol;
      //                }
      //            } else {
      //                return false;
      //            }
      //
      //            break;
      //        }
    case GType::G_NOT: {
      gptr = gptr->FaninGates()[0];
      symbol = 1 - symbol;
      break;
    }
    case GType::G_BRH:
    case GType::G_BUF:
    case GType::G_ABUF: {
      gptr = gptr->FaninGates()[0];
      break;
    }
      //        case GType::G_MUX: {
      //            auto sel = gptr->GetFanin(0);
      //            auto a = gptr->GetFanin(1);
      //            auto b = gptr->GetFanin(2);
      //            if (sel->GetGateStatus() == GateStatus::TIE0) {
      //                gptr = a;
      //            } else if (sel->GetGateStatus() == GateStatus::TIE1) {
      //                gptr = b;
      //            } else if (a->GetGateStatus() != b->GetGateStatus() &&
      //                       (a->GetGateStatus() != GateStatus::FREE && b->GetGateStatus() != GateStatus::FREE)) {
      //                if (a->GetGateStatus() == GateStatus::TIE0) {
      //                    gptr = sel;
      //                } else if (a->GetGateStatus() == GateStatus::TIE1) {
      //                    gptr = sel;
      //                    symbol = 1 - symbol;
      //                }
      //            } else {
      //                return false;
      //            }
      //        }
      //        case GType::G_XNOR:
      //        case GType::G_XOR: {
      //            GateStatus last_status = gptr->GetFanin(0)->GetGateStatus();
      //            int fanin_count =0 ;
      //            Gate *fanin_gate = nullptr;
      //            for (auto fanin : gptr->GetAllFanins()) {
      //                if (fanin->GetGateStatus() == last_status && last_status!=GateStatus::FREE) {
      //                    fanin_count++;
      //                } else if (fanin->GetGateStatus() == GateStatus::FREE) {
      //                    fanin_gate = fanin;
      //                }
      //            }
      //            if (fanin_count == gptr->GetFaninsSize() - 1) {
      //                gptr = fanin_gate;
      //                if (gptr->GetLogicType() == GType::G_XOR) {
      //                    if (last_status == GateStatus::TIE1) {
      //                        symbol = 1 - symbol;
      //                    }
      //                } else if (gptr->GetLogicType() == GType::G_XNOR) {
      //                    if (last_status == GateStatus::TIE0) {
      //                        symbol = 1 - symbol;
      //                    }
      //                }
      //            } else {
      //                return false;
      //            }
      //        }
    default: {
      return false;
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::GetSingleInput cost time: {:.5f}s", cost_time.count())
	}
  return true;
}

void StaticLearning::FindMuxSelBlock() {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::FindMuxSelBlock")
	}
	auto start_time = std::chrono::steady_clock::now();
	for (auto &level : pnlist_->GetLevelPrimNetlist()) {
    for (auto gptr : level) {
      if (gptr->GetGType() != GType::G_MUX) {
        continue ;
      }
      auto a = gptr->FaninGates()[1];
      auto b = gptr->FaninGates()[2];
      if (pnlist_->GetGateStatus()[a->GetGId()].tie_value_ != TieValue::TIE_FREE ||
          pnlist_->GetGateStatus()[b->GetGId()].tie_value_ != TieValue::TIE_FREE) {
        continue;
      }
      int a_symbol = 1;
      int b_symbol = 1;
      bool success = true;
      while(success) {
        success = GetSingleInput(a, a_symbol);
      }
      success = true;
      while(success) {
        success = GetSingleInput(b, b_symbol);
      }
      if (a == b && a_symbol == b_symbol) {
        auto sel_gate = gptr->FaninGates()[0];
        if (sel_gate->GetDPI() >= 0) {
          pnlist_->GetGateStatus()[sel_gate->GetGId()].is_blocked_ = true;
          block_event_list_[sel_gate->GetDPI()].insert(sel_gate);
        }
      }
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [STATIC LEARNING] StaticLearning::FindMuxSelBlock cost time: {:.5f}s", cost_time.count())
	}
}

void StaticLearning::DumpGateTieCTV(const std::string filename) {
	if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] StaticLearning::DumpGateTieCTV")
	}
	auto start_time = std::chrono::steady_clock::now();
	std::ofstream ofs(filename);
  for (auto gptr : pnlist_->GetPrimNetlist()) {
    ofs << gptr->GetInstName() << std::endl;
    ofs << static_cast<int>(pnlist_->GetGateStatus()[gptr->GetGId()].tie_value_) << std::endl;
    ofs << static_cast<int>(pnlist_->GetGateStatus()[gptr->GetGId()].ct_value_) << std::endl;
  }
	auto end_time = std::chrono::steady_clock::now();
	if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] StaticLearning::DumpGateTieCTV cost time: {:.5f}s", cost_time.count())
	}
}
}


