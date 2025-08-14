// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef ICTEST_PPFAULTSIMULATOR_H
#define ICTEST_PPFAULTSIMULATOR_H

#include "GoodSimulator.h"
#include "fault/SAFList.h"
namespace ictest {

class SAFSimulator {
 public:
  SAFSimulator() = delete;

  SAFSimulator(PrimNetlist* pnlist, Option& option, GoodSimulator& gsim)
      : prim_netlist_(pnlist),
        option_(&option),
        fevent_queue_(pnlist->MaxLevel() + 1, pnlist->NumGates()),
        gsim_(gsim) {
    constexpr int max_fanin_nums = 8;
    evaluate_.AllocFaninMem(max_fanin_nums);
    AllocAllMem();
  }
  /**
 * @brief 组合电路故障仿真主函数 未使用优化策略
   */
  int BasicComPPFSim(Pattern& sp, std::vector<SAF*>& sa_flist);

  /**
   * @brief 全扫描电路和单个capture部分扫描仿SA故障仿真主函数
   */
  int BasicScan( Pattern &sp,std::vector<SAF*> &sa_flist);

  int BasicScanOneFault( Pattern &sp, SAF* fptr);

    /**
   * @brief 单故障单并行向量下的故障仿真
   */

  SAFStatus PPSFDT(SAF& fptr, Pattern &sp) ;

  ///将上一个frame计算的故障值传播到下一个frame
  void UpdateMemEventsBasicScan(int frame_id);
  /**
   * @brief 向网标注入故障
   */
  bool InitFaultyEvent(Gate& gptr, const val64_t& faulty_val, int frame_id,
                       int ffr_head_id);
  /**
   * @brief 故障仿真的事件驱动主函数
   */
  void FaultEventDriveSim(int frame_id, int stop_flag);

  /**
   * @brief 故障仿真在po端口对比逻辑值 返回检测之后的故障分类状态
   */
  SAFStatus MeasurePOs(int frame_id);
  /**
   * @brief 故障仿真在ppo端口对比逻辑值 返回检测之后的故障分类状态
   */
  SAFStatus MeasureSOs(int frame_id);
  ///获取当前故障下 某个frame下逻辑门id为gid的逻辑门逻辑值 当前仅支持frame范围为0～2
  val64_t GetFaultVal(int frame_id, int gid) const;
  //获取当前故障下 某个frame下逻辑门id为dff_gid的逻辑门虚拟master 锁存器逻辑值 当前仅支持frame范围为0～2
  val64_t GetFaultMasterVal(int frame_id, int dff_gid) const;
  uint64_t GetEventsCount();

  void SetSAFList(SAFList& saf_list){   // gaojun temp be del
    saf_list_=&saf_list;
  }

  void SetSimData(SimData* simdata){
    simdata_=simdata;
  }
  void SetCnlist(CellNetlist* cnlist){
    cnlist_=cnlist;
  }

  void SetReportOption(bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_time, r_mem_usage, r_func_flow)
    debug_mode_ = debug_mode;
    report_detail_time_ = r_detail_time;
    report_mem_usage_ = r_mem_usage;
    report_func_flow_ = r_func_flow;
  }

  struct SimFFR {
  public:
      [[nodiscard]] uint32_t GetFFRHead() const { return head_gate_id_; };

      [[nodiscard]] uint32_t GetRemainFaultNums() const { return need_sim_nums_; };

      void SetRemainFaultNums(uint32_t remain_fault_nums) {
        need_sim_nums_ = remain_fault_nums;
      }

      void AddFault(SAF *fptr) { faults_in_ffr_.emplace_back(fptr); }

      explicit SimFFR(uint32_t head) : head_gate_id_(head) {};
      //////////////////////////////////////////////////
      std::vector<SAF *> faults_in_ffr_;
      uint32_t head_gate_id_{0};
      uint32_t need_sim_nums_{0};
  };

  struct DomProperty {
      void SetDtFlagBack(const val64_t &head_fault_dt_falg) {
        next_idom_dt_status_ = head_fault_dt_falg;
      }

      void Clear() {
        sub_fault_effect_at_dom_.clear();
        total_sub_fault_effects_ = val64_t (0, ~0);
        next_idom_dt_status_ = val64_t (0, ~0);
      }

      uint32_t SetDT() {
        if (next_idom_dt_status_ == val64_t(0, ~0)) {
          return 0;
        }
        uint32_t dt_count = 0;
        val64_t res;
        for (const auto& fptr_status_pair : sub_fault_effect_at_dom_) {
          res = next_idom_dt_status_ & fptr_status_pair.second;
          if (res.GetBit1Pos()) {
            fptr_status_pair.first.first->SetSAFStatus(SAFStatus::DS);
            dt_count++;
//            dt_count += fptr_status_pair.first.first->fault_group_size;
          } else if (res.GetBitXPos()
          && fptr_status_pair.first.first->GetSAFStatus() != SAFStatus::DT_CHAIN_TEST
          && fptr_status_pair.first.first->GetSAFStatus() != SAFStatus::DS) {
            fptr_status_pair.first.first->SetSAFStatus(SAFStatus::PT);
          }
        }
        return dt_count;
      }

      void AddSubFault(SAF* fptr, uint32_t dom_id, const val64_t &fault_effect) {
        if (~(fault_effect.GetBit0Pos()) == 0) {
          return;
        }
        total_sub_fault_effects_ = total_sub_fault_effects_ | fault_effect;
        sub_fault_effect_at_dom_.emplace_back(std::make_pair(fptr,dom_id), fault_effect);
      }

      [[nodiscard]] val64_t GenHeadFault(const val64_t &good_val) const {
        uint64_t mask = ~(total_sub_fault_effects_.GetBit0Pos());
        return good_val.MaskInv(mask);
      }

      bool NoFaultEffectOnHead() { return sub_fault_effect_at_dom_.empty(); }


  private:
      val64_t total_sub_fault_effects_;
//  ictest::small_vector<pair<SinglePointFault*, LogicValue>,2> sub_fault_effect_at_dom_;
      std::vector<std::pair<std::pair<SAF *, uint32_t>, val64_t>> sub_fault_effect_at_dom_;
      // include self
      val64_t next_idom_dt_status_;
  };

  uint32_t INVALID_IDX = std::numeric_limits<uint32_t>::max();

  val64_t eval_this_gate(const Gate& gptr, uint32_t gate_id,
                            uint32_t frame_id) {
    auto logic_type = gptr.GetGType();
    val64_t new_val;
    if (sim_fault_->GetSAFGate()->GetGId() == gate_id) {
//      if (gptr.FaninSize() == 0) {
//        new_val = GetFaultVal(frame_id, gate_id);
//      } else {
//        SetInputLineVal(*prim_netlist_->GetPrimNetlist()[gate_id], frame_id);
//        new_val = evaluate_.Evaluate(logic_type);
//      }
//      if (sim_fault_->IsAtOutPin()) {
      new_val = sim_fault_->GetSAFType() == SAFType::SA0 ? val64_t(0, ~0) : val64_t(~0, 0);
//      }
      return new_val;
    } else {
      SetInputLineVal(*prim_netlist_->GetPrimNetlist()[gate_id], frame_id);
      return evaluate_.Evaluate(logic_type);
    }
  }

  __always_inline bool EventDrivenSimToNextDom(uint32_t begin,
                                               uint32_t head_gate_id, uint32_t frame_id) {
    uint32_t curr_gate = begin;
    while (true) {
      fault_event_count_++;
      const auto& active_gptr = prim_netlist_->GetPrimNetlist()[curr_gate];
      auto new_val =
              eval_this_gate(*active_gptr, curr_gate, frame_id);
      bool is_diff = SetFaultVal(*active_gptr, new_val, frame_id);
      if (curr_gate == head_gate_id) {
        return is_diff;
      }
      if (is_diff) {
        curr_gate = active_gptr->FanoutGates()[0]->GetGId();
      } else {
        return false;
      }
    }
  }

  bool InjectSingleFault(SAF * fptr, uint32_t frame_id, val64_t fval = val64_t(0, 0)) {
    has_fault_[fptr->GetSAFGate()->GetGId()] = 1;
    int fgid = fptr->GetSAFGate()->GetGId();
    if (fval == val64_t(0, 0)) {
      fval = GenSAFaultValue(fptr, 64);
    }
    return UpdateFaultVal(fval, fgid, frame_id);
  }

  void ResetToGoodThisFrame(uint32_t frame_id) {
    for (int i = 0; i < fault_gids_.size(); ++i) {
      int gate_id = fault_gids_[i];
      fault_path_mark_[frame_id][gate_id] = 0;
    }
    fault_po_ids_.clear();
    fault_gids_.clear();
    fault_dff_ids_.clear();
  }

  auto MeasurePOsRetDTStatus(int frame_id) {
    val64_t dt_status(0, ~0);
    for (auto po_id : fault_po_ids_) {
      if (!fault_path_mark_[frame_id][po_id]) continue;
      auto good_val = gsim_.good_machine_vals_[frame_id][po_id];
      auto faulty_val = fault_vals_[frame_id][po_id];
      auto res = (faulty_val ^ good_val).MaskTo0(good_val.GetBitXPos());
      dt_status = dt_status | res;
    }
    return dt_status;
  }

  auto MeasurePPOsRetDTStatus(int frame_id) {
    val64_t dt_status(0, ~0);
    const auto& scan_chain_mask = simdata_->gate_classify_mark_;
    for (auto dff_id : fault_dff_ids_) {
      if (scan_chain_mask[dff_id] != GateClassify::RISING_SC_DFF &&
          scan_chain_mask[dff_id] != GateClassify::FALLING_SC_DFF) {
        continue;
      }
      const Gate& dff_gptr = *prim_netlist_->GetPrimNetlist()[dff_id];
      // only for full scan no non scan cell
      if (!fault_path_mark_[frame_id][dff_id]) continue;
      val64_t faulty_val =
              fault_vals_[frame_id][dff_id];  // GetGateValue(frame_id, slave_id);
      val64_t good_val = gsim_.good_machine_vals_[frame_id][dff_id];
      val64_t res = (faulty_val ^ good_val).MaskTo0(good_val.GetBitXPos());
      dt_status = dt_status | res;
    }
    return dt_status;
  }

  __always_inline bool InjectDomVFault(uint32_t dom_id, uint32_t frame_id) {
    val64_t fval_head = ffr_dom_.GenHeadFault(gsim_.good_machine_vals_[frame_id][dom_id]);
    vfault_ = new SAF(prim_netlist_->GetPrimNetlist()[dom_id], SAFType::SA0, "");
    vfault_->SetSAFGate(prim_netlist_->GetPrimNetlist()[dom_id]);
    bool is_diff = InjectSingleFault(vfault_, frame_id, fval_head);
    if (is_diff) {
      if (prim_netlist_->GetPrimNetlist()[dom_id]->GetGType() == GType::G_PO) {
        fault_po_ids_.emplace_back(dom_id);
      }
      AddActiveGateToEvents(*prim_netlist_->GetPrimNetlist()[dom_id]);
    }
    return is_diff;
  }

  __always_inline void DrivenFaultsToDominator(SimFFR& curr_ffrs, uint32_t frame_id) {
    //////////add effect to ffr dom//////////////////
    uint32_t ffr_head_id = curr_ffrs.head_gate_id_;
    auto* fptr_data = curr_ffrs.faults_in_ffr_.data();
    uint32_t fsize = curr_ffrs.faults_in_ffr_.size();
    for (uint32_t i = 0; i < fsize; ++i) {
      auto& fptr = fptr_data[i];
      if (fptr->GetSAFStatus() == SAFStatus::DS
      || fptr->GetSAFStatus() == SAFStatus::DI || fptr->GetSAFStatus() == SAFStatus::DT_CHAIN_TEST) {
        continue;
      }
      uint32_t begin_id = fptr->GetSAFGate()->GetGId();
      sim_fault_ = fptr;
//      InjectSingleFault(fptr, frame_id);
      /// sim and keep fault value
      bool reach_head = EventDrivenSimToNextDom(begin_id, ffr_head_id, frame_id);
      if (reach_head) {
        auto good_val = gsim_.good_machine_vals_[frame_id][ffr_head_id];
        auto faulty_val = fault_vals_[frame_id][ffr_head_id];
        auto is_dt_head =
                (good_val ^ faulty_val).MaskTo0(good_val.GetBitXPos());
        ffr_dom_.AddSubFault(fptr,ffr_head_id, is_dt_head);
      }
      ResetToGoodThisFrame(frame_id);
      //      ResetFaultEffect();
    }
  }

  void BuildFFRFaults(std::vector<SAF*>& sa_flist);

  uint32_t SimFaultFFR(Pattern& sp, std::vector<SAF*>& sa_flist);
  uint32_t SimOneFFR(SimFFR& cur_ffr, Pattern& sp);
  uint32_t SimTwoFrame(SimFFR& cur_ffr, Pattern& sp, uint32_t frame_id);

 private:
  void AllocAllMem();
  void ResetFaultMachineToGood();
  /**
   * @brief 计算之前向evaluate类赋值
   */
  void SetInputLineVal(Gate& gptr, int frame_id);
  /**
   * @brief 计算之后更新fault machine 的逻辑值
   */
  bool SetFaultVal(Gate& gptr, const val64_t& new_val, int frame_id);
  // update  by assign val
  bool UpdateFaultVal(const val64_t& new_value, int gate_id, int frame_id);
  /// 将当前逻辑门的扇出加入fault事件对列
  void AddActiveGateToEvents(Gate& gptr);
  ///根据故障时生成一个64位故障值，useful_bits表示从最低位开始填充了多少位，未填充故障值的位用X填充
  val64_t GenSAFaultValue(SAF* fptr, int useful_bits) const;

 private:
  SAFList* saf_list_{nullptr};
  //for edt compact record whitch dff has X value
  ictest::GoodSimulator& gsim_;
  PrimNetlist* prim_netlist_{nullptr};
  CellNetlist*cnlist_{nullptr};
  EventsQueue fevent_queue_;
  Evaluation<val64_t> evaluate_;

  const Option* option_{nullptr};
  const SimData *simdata_{nullptr};
  std::vector<std::vector<val64_t>> fault_vals_;
  std::vector<std::vector<val64_t>> fault_master_vals_;
  std::vector<std::vector<uint8_t>> fault_path_mark_;
  ///标记某个逻辑门是否有故障，有故障的情况下不计算，避免覆盖掉故障值。
  std::vector<uint8_t> has_fault_;
  std::vector<int> fault_po_ids_;
  std::vector<int> fault_gids_;
  std::vector<int> fault_dff_ids_;
  uint64_t fault_event_count_{0};
  bool fault_to_clk{false};
  bool sim_falling_edge{true};
  bool sim_rising_edge{true};
  ///目前暂时用于debug
  std::vector<std::pair<SAF*,uint64_t>> _inject_faults;
  std::vector<std::vector<std::pair<SAF*,uint64_t>>> _mask;
  std::vector<std::string> debug_pins_;
  std::vector<uint32_t> debug_gate_ids_;
  bool measure_ppo_=false;
  bool measure_po_=false;

  DomProperty ffr_dom_;
  EventsQueue m_fevent_queue_;
  SAF *sim_fault_{nullptr};
  SAF *vfault_{nullptr};
  std::vector<SimFFR> ffr_list_;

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

#endif  // ICTEST_PPFAULTSIMULATOR_H
