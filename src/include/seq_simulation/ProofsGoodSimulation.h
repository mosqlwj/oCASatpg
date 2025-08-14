// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_PROOFSGOODSIMULATION_H
#define ICTEST_PROOFSGOODSIMULATION_H

#include <simulation/Evaluation.h>
#include "pattern/Pattern.h"
#include "netlist/PrimNetlist.h"
#include "util/TimeUtil.h"

namespace ictest{

  template <class LogicValue_T>
  class ProofsGoodSimulator{

   public:
    /**
     * 构造函数
     * @param prim_netlist
     */
    explicit ProofsGoodSimulator(PrimNetlist* prim_netlist);

    /**
     * 为成员变量 @ProofsGoodSimulator::good_machine_vals_ 分配内存
     */
    void AllocMemory();

    /**
     * 将gate的fainin的逻辑值值加入到 @ProofsGoodSimulator::evaluator_ 中，
     * 用于计算gate的输出值
     * @param gate
     */
    void SetGateInputVal(Gate& gate);

    /**
     * 将gate_id逻辑门的输出值设置为new_val
     * @param new_val 需要更新的值
     * @param gate_id 逻辑们id
     * @return 逻辑们的值是否被更新
     */
    bool UpdateValue(const LogicValue_T& new_val, uint32_t gate_id);

    /**
     * 将gate的fanout加入到事件队列
     * @param gate 逻辑们
     */
    void AddActiveGateToEvents(Gate& gate);

    /**
     * 执行事件驱动算法
     */
    void EventDrivenSimulation();

    /**
     * 根据 pi_vals 为 PI 赋值
     * @param pi_vals
     */
    void ForcePIs(const std::vector<LogicValue_T>& pi_vals);

    /**
     * 为tie逻辑们赋值
     * @param useful_bits 并行bit数
     */
    void InitTieVal(int useful_bits);

    /**
     * 仿真Capture过程
     * @param pattern_cycle Capture cycle
     */
    void Capture(PatternCycle& pattern_cycle);

    /**
     * 仿真时钟信号的变化，主要根据 pi_vals 中的clk时钟信号来体现
     * @param pi_vals PI 的输入，包含clk信号
     */
    void PulseCaptureClock(std::vector<LogicValue_T>& pi_vals);

    /**
     * load扫描链数据
     * @param load_vals 需要加载扫扫描链的数据：
     * 第一维：扫描链id
     * 第二位：某条扫面链上的扫描单元
     */
    void LoadScanDFFs(std::vector<std::vector<LogicValue_T>>& load_vals);

    /**
     * 将扫描链中的数据与 unload_vals 中的标准数据对比
     * @param unload_vals 理论上来说，扫描链中应该保存的数据
     * @return 扫描链中的数据与理论值是否一致
     */
    bool UnloadScanDFFs(std::vector<std::vector<LogicValue_T>>& unload_vals);

    /**
     * 将PO的数据与 po_vals 中的标准数据对比
     * @param po_vals 理论上来说，PO输出端口的数据
     * @return PO上的数据与理论值是否一致
     */
    bool MeasurePOs(std::vector<LogicValue_T>& po_vals);

    /**
     * 将DLatch单元的值设置为 init_val
     * @param init_val DLatch将要设置的逻辑值，一般来说为默认值X
     */
    void ResetDLatchs(const LogicValue_T& init_val);

    /**
     * 将非扫描单元的值设置为 init_val
     * @param init_val 非扫描单元将要设置的逻辑值，一般来说为默认值X
     */
    void ResetNonScanDFFs(const LogicValue_T& init_val);

    /**
     * @note 主函数
     * 对sp执行一次good simulation
     * @param sp 一条向量
     */
    void RunGoodSimulation(Pattern& sp);



   private:
    /// 网表指针
    PrimNetlist* prim_netlist_;
    /// 事件队列
    EventsQueue event_queue_;
    /// 仿真器，根据gate的fanin输入值计算输出值
    ictest::Evaluation<LogicValue_T> evaluator_;
    uint64_t event_count_ = 0;
    /// 存储good machine仿真结果
    std::vector<LogicValue_T> good_machine_vals_;
    std::vector<int> slave2master_;

    template <typename>
    friend class ProofsFaultSimulator;

    using BitLen_Type= typename LogicValue_T::base_bit_type;
  };






  template<class LogicValue_T>
  ProofsGoodSimulator<LogicValue_T>::ProofsGoodSimulator(PrimNetlist* prim_netlist)
      : prim_netlist_(prim_netlist),
        event_queue_(
            prim_netlist->MaxLevel() + 1,
            prim_netlist->GetPrimNetlist().size() + prim_netlist->NumDFFs()){
    slave2master_.resize(prim_netlist_->NumGates());
    int idx = 0;
    for (auto &dff_gptr: prim_netlist_->GetDFFGates()) {
      slave2master_[dff_gptr->GetGId()] = prim_netlist_->NumGates() + idx++;
    }
    evaluator_.AllocFaninMem(8);
    AllocMemory();
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::AllocMemory() {
    good_machine_vals_.resize(prim_netlist_->GetPrimNetlist().size() + prim_netlist_->NumDFFs());
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::SetGateInputVal(Gate& gate) {
    size_t fanin_size = gate.FaninSize();

    LOG_ASSERT(fanin_size != 0, "ERROR: fanin_size == 0");

    GType logic_type = gate.GetGType();
    auto& fanins = gate.FaninGates();

    evaluator_.SetFaninSize(fanin_size);
    for(int i = 0; i < fanin_size; i++){
      evaluator_.SetPinValue(i, good_machine_vals_[fanins[i]->GetGId()]);
    }

    switch (logic_type) {
      case GType::G_DFF:
        LOG_ASSERT(fanin_size == 4, "ERROR: DFF fanin size != 4");
        evaluator_.SetDffMasterVal(
            good_machine_vals_[slave2master_[gate.GetGId()]]);
        evaluator_.SetDffSlaveVal(
            good_machine_vals_[gate.GetGId()]);
        break ;

      case GType::G_DLAT:
        LOG_ASSERT(fanin_size == 4, "ERROR: DFF fanin size != 4");
        evaluator_.SetLatchHoldVal(good_machine_vals_[gate.GetGId()]);
        break ;
      default:
        break ;
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::InitTieVal(int useful_bits) {
    BitLen_Type all_one = ~0;
    const int nouseful_bits = sizeof(BitLen_Type) * CHAR_BIT - useful_bits;
    BitLen_Type pc_all_one = all_one >> nouseful_bits;

    LogicValue_T tie_val;
    for (int i = 0; i < prim_netlist_->GetTieGates().size(); i++){
      auto& tie_gate = prim_netlist_->GetTieGates()[i];
      auto tie_id = tie_gate->GetGId();
      GType logic_type = tie_gate->GetGType();

      switch (logic_type) {
        case GType::G_TIE0:
          tie_val = tie_val.MaskTo0(pc_all_one);
          break ;
        case GType::G_TIE1:
          tie_val = tie_val.MaskTo1(pc_all_one);
          break ;
        case GType::G_TIEX:
          tie_val = tie_val.MaskToX(pc_all_one);
          break ;
        default:
          LOG_ASSERT(false, "ERROR: Not Support Tie Gate Type");
      }

      bool is_update = UpdateValue(tie_val, tie_id);
      if (is_update){
        AddActiveGateToEvents(*tie_gate);
      }
    }

  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::ForcePIs(const std::vector<LogicValue_T>& pi_vals) {
    for (int i = 0; i < prim_netlist_->GetPIGates().size(); i++){
      auto& pi_gptr = prim_netlist_->GetPIGates()[i];
      auto pi_id = pi_gptr->GetGId();
      const auto& pi_val = pi_vals[i];

      bool is_update = UpdateValue(pi_val, pi_id);
      if (is_update){
        AddActiveGateToEvents(*pi_gptr);
      }
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::LoadScanDFFs(std::vector<std::vector<LogicValue_T>>& load_vals) {
    LOG_ASSERT(load_vals.size() == prim_netlist_->ScanChains().size(), "ERROR: Scan Chain Size != SI Size");

    for (int chain_id = 0; chain_id < prim_netlist_->ScanChains().size(); chain_id++){
      auto& single_chain_dffs = prim_netlist_->ScanChains()[chain_id];
      auto& single_chain_vals = load_vals[chain_id];

      for (int idx = 0; idx < single_chain_dffs->ScanChainDFFs().size(); idx++){
        auto& slave_dff_gptr = single_chain_dffs->ScanChainDFFs()[idx];
        
        uint32_t master_dff_id = slave2master_[slave_dff_gptr->GetGId()];

        const LogicValue_T& dff_val =prim_netlist_->GetDffInvFlag()[slave_dff_gptr->GetGId()]?~ load_vals[chain_id][idx]: load_vals[chain_id][idx];

        if (good_machine_vals_[master_dff_id] != dff_val){
          good_machine_vals_[master_dff_id] = dff_val;
          event_queue_.push(slave_dff_gptr->GetGId(), slave_dff_gptr->GetDPI());
        }

        bool is_update = UpdateValue(dff_val, slave_dff_gptr->GetGId());
        if (is_update){
          AddActiveGateToEvents(*slave_dff_gptr);
          event_queue_.push(slave_dff_gptr->GetGId(), slave_dff_gptr->GetDPI());
        }

      }
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::AddActiveGateToEvents(Gate& gate) {
    const size_t fanout_size = gate.FanoutSize();
    for (int i = 0; i < fanout_size; i++){
      auto& fanout_gptr = gate.FanoutGates()[i];
      event_queue_.push(fanout_gptr->GetGId(), fanout_gptr->GetDPI());
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::EventDrivenSimulation() {
    auto& netlist = prim_netlist_->GetPrimNetlist();
    event_queue_.InitCurrLevel(1);

    while (!event_queue_.empty()){
      uint32_t gate_id = event_queue_.pop();
      event_count_++;
      auto& active_gate = netlist[gate_id];
      auto logic_type = active_gate->GetGType();
      SetGateInputVal(*active_gate);
      auto output_val = evaluator_.Evaluate(logic_type);
      if (logic_type == GType::G_DFF){
        good_machine_vals_[slave2master_[gate_id]] =
            evaluator_.GetDffMasterVal();
      }

      bool is_update = UpdateValue(output_val, gate_id);
      if (is_update){
        AddActiveGateToEvents(*active_gate);
      }

    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::Capture(PatternCycle& pattern_cycle) {
    LOG_ASSERT(pattern_cycle.GetPatternCycleType() == PatternCycleType::CAPTURE_PCT, "ERROR: patter_cycle type not CAPTURE_PCT");
      auto report_vals = [&]() -> void {
          for(int i = 0; i < good_machine_vals_.size(); i++) {
            LOG_DEBUG("[DEBUG MODE] [PROOFS FAULT SIM] id: {}, val: {}", i, good_machine_vals_[i].ToString())
          }
      };
    for (int frame_id = 0; frame_id < pattern_cycle.GetSize(); frame_id++){
      if (frame_id == FRAME_0){
        ForcePIs(pattern_cycle.GetInputVal()[frame_id]);
        EventDrivenSimulation();
      } else{
        PulseCaptureClock(pattern_cycle.GetInputVal()[frame_id]);
        EventDrivenSimulation();
      }
//      LOG_DEBUG("frame_id: {}", frame_id)
//      report_vals();

      if (frame_id == FRAME_0){
        bool is_right = MeasurePOs(pattern_cycle.GetOutputVal()[frame_id]);
        if (!is_right){
          LOG_ASSERT(true, "ERROR: PO Not Match in Good Simulation");
        }
      }
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::PulseCaptureClock(std::vector<LogicValue_T>& pi_vals) {
    static std::unordered_map<int, int> clk_id2idx;
    if (clk_id2idx.empty()) {
      for (auto& clk_gptr : prim_netlist_->GetClkGates()){
        for (int i = 0; i < prim_netlist_->GetPrimNetlist().size(); i++) {
          if (prim_netlist_->GetPrimNetlist()[i] == clk_gptr) {
            clk_id2idx[clk_gptr->GetGId()] = i;
          }
        }
      }
    }
    for (auto& clk_gptr : prim_netlist_->GetClkGates()){
      int clk_id = clk_gptr->GetGId();
      int pi_idx = clk_id2idx[clk_id];
      const LogicValue_T& clk_val = pi_vals[pi_idx];
      bool is_update = UpdateValue(clk_val, clk_id);
      if (is_update){
        AddActiveGateToEvents(*clk_gptr);
      }
    }
  }



  template<class LogicValue_T>
  bool ProofsGoodSimulator<LogicValue_T>::UnloadScanDFFs(std::vector<std::vector<LogicValue_T>>& unload_vals) {
    for (int chain_id = 0; chain_id < prim_netlist_->ScanChains().size(); chain_id++) {
      const auto& single_chain_dffs = prim_netlist_->ScanChains()[chain_id]->ScanChainDFFs();
      const auto& unload_chain_vals = unload_vals[chain_id];

      for (int i = 0; i < single_chain_dffs.size(); i++) {
        auto& dff_gptr = single_chain_dffs[i];
        auto dff_id = dff_gptr->GetGId();
        const auto& unload_gsim_val = good_machine_vals_[dff_id];
        const auto& unload_stil_val = unload_chain_vals[i];
        auto val1 = (unload_gsim_val ^ unload_stil_val).GetBit1Pos();
        auto val2 = unload_stil_val.GetBitXPos();
        if (val1 & (~val2)) {
          LOG_DEBUG("--------------------")
          LOG_DEBUG("[DEBUG MODE] _good_machine unload : " + unload_gsim_val.ToString())
          LOG_DEBUG("[DEBUG MODE]          tmax unload : " + unload_stil_val.ToString())
          return false;
        }
      }
    }
    return true;
  }

  template<class LogicValue_T>
  bool ProofsGoodSimulator<LogicValue_T>::MeasurePOs(std::vector<LogicValue_T>& po_vals) {
    for (int i = 0; i < prim_netlist_->NumPOs(); i++) {
      int po_id = prim_netlist_->GetPOGates()[i]->GetGId();
      const auto& po_gsim_val = good_machine_vals_[po_id];
      const auto& po_stil_val = po_vals[i];

      auto val1 = (po_gsim_val ^ po_stil_val).GetBit1Pos();
      auto val2 = po_stil_val.GetBitXPos();
      if (val1 & (~val2)) {
				LOG_DEBUG("--------------------")
				LOG_DEBUG("[DEBUG MODE] good_vals_ : " + po_gsim_val.ToString())
				LOG_DEBUG("[DEBUG MODE]       tool : " + po_stil_val.ToString())
        return false;
      }
    }
    return true;
  }

  template<class LogicValue_T>
  bool ProofsGoodSimulator<LogicValue_T>::UpdateValue(const LogicValue_T& new_val, uint32_t gate_id) {
    if (new_val != good_machine_vals_[gate_id]){
      good_machine_vals_[gate_id] = new_val;
      return true;
    }
    return false;
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::ResetDLatchs(const LogicValue_T& init_val) {
    for (int i = 0; i < prim_netlist_->NumDLATs(); i++){
      auto& gptr = prim_netlist_->GetDLATGates()[i];
      uint32_t latch_id = gptr->GetGId();
      bool is_update = UpdateValue(init_val, latch_id);
      if (is_update){
        AddActiveGateToEvents(*gptr);
        event_queue_.push(latch_id, gptr->GetDPI());
      }
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::ResetNonScanDFFs(const LogicValue_T& init_val) {
    for (int i = 0; i < prim_netlist_->GetNonScanDFFGates().size(); i++){
      auto& non_slave_dff_gptr = prim_netlist_->GetNonScanDFFGates()[i];
      auto non_slave_dff_id = non_slave_dff_gptr->GetGId();
      uint32_t non_master_dff_id = slave2master_[non_slave_dff_id];

      if (good_machine_vals_[non_master_dff_id] != init_val){
        good_machine_vals_[non_master_dff_id] = init_val;
        event_queue_.push(non_slave_dff_id, non_slave_dff_gptr->GetDPI());
      }

      if (good_machine_vals_[non_slave_dff_id] != init_val){
        good_machine_vals_[non_slave_dff_id] = init_val;
        AddActiveGateToEvents(*non_slave_dff_gptr);
        event_queue_.push(non_slave_dff_id, non_slave_dff_gptr->GetDPI());
      }
    }
  }

  template<class LogicValue_T>
  void ProofsGoodSimulator<LogicValue_T>::RunGoodSimulation(Pattern& sp) {
    ResetDLatchs(LogicValue_T(0,0));
    ResetNonScanDFFs(LogicValue_T(0,0));
    auto& last_pc = sp.GetPattern().back();
    InitTieVal(last_pc.LastParallelBitIdx());
    int load_pc_id = -1;

    for (int pc_id = 0; pc_id < sp.GetPattern().size(); pc_id++){
      auto& pattern_cycle = sp.GetPattern()[pc_id];
      PatternCycleType pct = sp.GetPattern()[pc_id].GetPatternCycleType();
      switch (pct) {
        case PatternCycleType::LOAD_UNLOAD_PCT:
          load_pc_id = pc_id;
          LoadScanDFFs(pattern_cycle.GetInputVal());
          break ;
        case PatternCycleType::CAPTURE_PCT:
          Capture(pattern_cycle);
          break ;
        default:
          LOG_ASSERT(false, "ERROR: Not Support Pattern Cycle Type");
      }
    }

    if (load_pc_id != -1){
      bool is_right = UnloadScanDFFs(sp.GetPattern()[load_pc_id].GetOutputVal());
      if (!is_right){
        LOG_ASSERT(false, "ERROR: SO Not Match in Good Simulation");
      }
    }
    LOG_INFO("pattern " + std::to_string(sp.GetPatternId()) + " pass")
  }

}


#endif  // ICTEST_PROOFSGOODSIMULATION_H
