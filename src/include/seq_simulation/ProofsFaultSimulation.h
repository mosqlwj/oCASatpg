// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef ICTEST_PROOFSFAULTSIMULATION_H_BAK
#define ICTEST_PROOFSFAULTSIMULATION_H_BAK

#include "ProofsGoodSimulation.h"
#include "fault/SAF.h"

namespace ictest{


  template<class LogicValue_T>
  class ProofsFaultSimulator{
    /// bit长类型：一般为uint32 或 uint64
    using BitLen_Type= typename LogicValue_T::base_bit_type;

    /// 状态节点，用来保存故障在状态节点的故障效应（即故障值）
    struct StateNode {
      /// 状态节点的故障值
      LogicValue_T f_val{0, 0};
      /// 状态节点id
      uint32_t gid{0};
      /// 状态节点类型
      uint8_t type_{};
      StateNode(LogicValue_T val, int gate_id,
                uint8_t type)  // 0：dff-slave; 1:dff-master; 2:latch
          : f_val(val), gid(gate_id), type_(type){};
    };

   public:
    /**
     * 构造函数
     * @param PrimNetlist 网表指针
     * @param gsim_ good simulator
     */
    ProofsFaultSimulator(PrimNetlist* prim_netlist, ProofsGoodSimulator<LogicValue_T>& gsim_);

    /**
     * 为成员变量
     *    @ProofsFaultSimulator::fault_machine_vals_
     *    @ProofsFaultSimulator::prev_frame_good_machine_vals_
     *    @ProofsFaultSimulator::fault_group_id_
     *    @ProofsFaultSimulator::has_fault_
     *    @ProofsFaultSimulator::fault_mask_
     *    @ProofsFaultSimulator::gate_to_faults_
     *    @ProofsFaultSimulator::ctrl_signals_
     * 分配内存
     */
    void AllocMemory();

    /**
     * 对DFF, Dlatch的控制信号（set, reset, clk）预分析
     * 标识哪些信号（或net）能够影响 DFF、DLatch 的 set, reset, clk 信号
     */
    void PreAnalysis();

    /**
     * 为成员变量
     *    @ProofsFaultSimulator::fault_stateNodes_
     *    @ProofsFaultSimulator::fault_to_ffrHead_
     *    @ProofsFaultSimulator::faultId_to_gateId_
     *
     * 分配内存
     *
     *  初始化成员变量
     *     @ProofsFaultSimulator::faultId_to_gateId_
     *     @ProofsFaultSimulator::gate_to_faults_
     *     @ProofsFaultSimulator::fault_list_
     *     @ProofsFaultSimulator::ctrl_signal_fault_list_
     * @param sa_flist 故障列表
     * @attention sa_flist故障列表已排好序。 具体排序算法在 @ictest::SAFList::SortByFFR
     */
    void InitFaultList(const std::vector<SAF*>& sa_flist);

    void SelectAGroupFault(uint32_t size_per_group);

    /**
     * 验证故障是否被激活
     *      激活条件：
     *          1、在当前帧，故障点的good machine的值与故障值相反。比如good machine为1，那么SA0能够被激活，SA1不能被激活
     *          2、在上一帧，故障已被激活且故障效应传播到状态节点。
     * @param fptr 故障指针
     * @param fault_position_in_bits 故障待注入bit位
     * @return 故障是否被激活
     */
    bool ActiveFaultVerify(SAF* fptr, BitLen_Type fault_position_in_bits);

    bool ActiveFaultOnCurrentFrameVerify(SAF* fptr, BitLen_Type fault_position_in_bits);

    inline bool ActiveFaultOnPrevFrameVerify(SAF* fptr, BitLen_Type fault_position_in_bits);

    /**
     * 判断gate是否为FFR Head
     *      判断条件：
     *          1、gate为PO
     *          2、gate为PPO
     *          3、gate为Stem，即gate的fanout大于等于2
     * @param gate
     * @return gate是否为FFR Head
     */
    bool IsFFRHead(const Gate& gate) {
      if (gate.GetGType() == GType::G_DFF) {
        return true;
      }
      if (gate.GetGType() == GType::G_PO) {
        return true;
      }
      if (gate.FanoutSize() >= 2) {
        return true;
      }
      return false;
    }


    /**
     * FFR局部仿真，将FFR内部的故障映射到FFR Head上
     * @attention 该映射只支持single event fault
     * @param fptr single event fault
     * @param fault_position_in_bits 故障注入的bit位
     * @return
     *      1. first:bool, 表示故障是否能够传播到FFR Head
     *      2. second: SAF*，表示fptr映射后的故障
     *      情况分析：
     *          <false, nullptr>：表示故障效应被阻塞，故障无法传播
     *          <true, ffr_head上的故障>：表示映射成功
     *          <true, fptr>：表示映射失败
     */
    std::pair<bool, SAF*> FFRFaultSimulationToHead(SAF* fptr,
                                                          BitLen_Type fault_position_in_bits);


    /**
     * 判断FFR内部的故障fptr能否传播到FFR Head
     * @param fptr FFR内部故障
     * @param fault_position_in_bits 故在注入的bit位
     * @return fptr是否被阻塞
     */
    bool BlockingCheck(SAF* fptr, BitLen_Type fault_position_in_bits);

    /**
     * 将 @ProofsFaultSimulation::inject_faults_ 故障组中的故障注入
     * @param useful_bit 暂时没用
     */
    void InjectAGroupFault(BitLen_Type useful_bit);

    /**
     * 执行故障并行仿真
     * @param useful_bit 暂时没用
     * @param start_level 事件驱动开始的level
     *      1. 如果故障组中含有DFF、DLAT控制信号路经上的故障，那么从第1层开始
     *      2、其他情况从第0层开始
     * @return 故障被检测数量
     */
    int FaultSimulationGroup(BitLen_Type useful_bit, std::uint32_t start_level);

    /**
     * 在当前帧执行 fault simulation
     * @param useful_bit 并行故障数量
     * @return 故障被检测数量
     */
    int FaultSimulationOnCurrentFrame(BitLen_Type useful_bit);

    /**
     * 在当前帧执行 fault simulation
     * @param useful_bit 并行故障数量
     * @param fault_list_ 故障列表
     * @param start_level 事件驱动开始的level
     * @return 故障被检测数量
     * @attention fault_list_ 与 start_level 强相关。
     *      1. 如果 fault_list_ 为 @ProofsFaultSimulation::fault_list_ , 那么 start_level = 0
     *      2. 如果 fault_list_ 为 @ProofsFaultSimulation::ctrl_signal_fault_list_ , 那么 start_level = 1
     */
    int FaultSimulationOnCurrentFrame(BitLen_Type useful_bit,
                                      std::list<SAF*>& fault_list_,
                                      std::uint32_t start_level);

    void RestoreStateNode(BitLen_Type active_position_in_bits,
                          const std::vector<StateNode>& state_nodes);

    /**
     * 将gate的输入值复制到 @ProofsFaultSimulation::evaluator_
     * @param gate
     */
    void SetInputLineValue(Gate& gate);

    /**
     * 执行事件驱动算法
     */
    void EventDriven();

    /**
     * 执行事件驱动算法，如果碰到FFR Head，其fanout不会加入到事件队列
     * @return
     *      1. first:bool, 故障效应是否传播到FFR Head。如果Head为DFF或DLatch，那么总是为true。
     *      2. second:std::uint32_t, FFR Head的id。如果Head为DFF或DLatch，那么总是为-1。
     */
    std::pair<bool, std::uint32_t> EventDrivenStopAtHead();

    /**
     * 存储状态节点的故障值
     * @param gate
     * @param val
     * @deprecated 失效
     */
    void StoreStateNode(Gate& gate, const LogicValue_T& val);

    /**
     * 存储状态节点的故障值
     *  step1: 对于故障组中的每个故障fault
     *  step2: 检查故障fault的故障效应能否传播到状态节点（DFF，DLatch）
     *  step3: 如果故障fault的故障效应传播到状态节点，
     *      那么将故障fault在状态节点的故障值保存到
     *      @ProofsFaultSimulation::fault_stateNodes_[故障id][状态节点id]
     */
    void StoreStateNode();

    /**
     * 重置fault machine状态
     * 清空成员变量：
     *      @ProofsFaultSimulation::fault_po_ids_
     *      @ProofsFaultSimulation::fault_dff_ids_
     *      @ProofsFaultSimulation::fault_group_id_
     */
    void ResetFaultMachine();


    /**
     * 返回 gid在fault machine中对应的逻辑值
     * @param gid
     * @return gid在fault machine中对应的逻辑值
     */
    inline const LogicValue_T& GetFaultVal(uint32_t gid) const {
      if (fault_group_id_[gid] == current_fault_group_id_){
        return fault_machine_vals_[gid];
      }
      return gsim_.good_machine_vals_[gid];
    }

    /**
     *
     * @param gate
     * @param new_val 逻辑门gate新的逻辑值
     * @return gate的逻辑值是否发生变化
     */
    bool SetFaultVal(Gate& gate, const LogicValue_T& new_val);

    /**
     * 将gptr的fanout加入到事件队列
     * @param gptr
     */
    void AddActiveGateToEvents(Gate& gptr) {
      const size_t fan_out_size = gptr.FanoutSize();
	    if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
		    report_debug_mode_cnt_++;
		    LOG_DEBUG("[DEBUG MODE] [PROOFS FAULT SIM] add gid {} fanout into queue", gptr.GetGId())
	    }
	    for (size_t i = 0; i < fan_out_size; ++i) {
        fault_event_queue_.push(gptr.FanoutGates()[i]->GetGId(), gptr.FanoutGates()[i]->GetDPI());
      }
    }

    /**
     * 将fault machine中gate_id的值更新为 new_value
     * @param new_value
     * @param gate_id
     * @return gate_id的值是否更新
     */
    bool UpdateFaultVal(const LogicValue_T& new_value, uint32_t gate_id) {
      const auto old_val = GetFaultVal(gate_id);
      if (new_value != old_val) {
        fault_machine_vals_[gate_id] = new_value;
        if (fault_group_id_[gate_id] != current_fault_group_id_) {
          fault_group_id_[gate_id] = current_fault_group_id_;
        }
        return true;
      }
      return false;
    }
    
    /**
     * 拷贝状态节点的值。
     * 因为proofs先进行good simulation，然后再进行fault simulation，且只保存一帧的结果。
     * 而在fault simulation过程中，对于状态节点，它需要使用上一帧的good machine的值
     */
    void CopyGoodMem() {
      for (auto& gptr : prim_netlist_->GetDLATGates()) {
        prev_frame_good_machine_vals_[gptr->GetGId()] = gsim_.good_machine_vals_[gptr->GetGId()];
      }
      for (auto& gptr : prim_netlist_->GetDFFGates()) {
        prev_frame_good_machine_vals_[gptr->GetGId()] = gsim_.good_machine_vals_[gptr->GetGId()];
      }
      uint32_t master_begin_id = prim_netlist_->GetPrimNetlist().size();
      memcpy(&prev_frame_good_machine_vals_[master_begin_id],
             &gsim_.good_machine_vals_[master_begin_id],
             sizeof(LogicValue_T) * prim_netlist_->NumDFFs());
    }

    /**
     * 判断PO能够检测到哪些故障。
     * @return 返回PO检测到的故障标识：
     *      1、bit = 0： 表示该bit对应的故障无法被检测
     *      2、bit = 1： 表示该bit对应的故障能够被检测
     */
    LogicValue_T MeasurePOs(){
      LogicValue_T dt_status(0, ~0);
      for (auto po_id : fault_po_ids_) {
        if (fault_group_id_[po_id] != current_fault_group_id_) continue;
        auto good_val = gsim_.good_machine_vals_[po_id];
        auto faulty_val = fault_machine_vals_[po_id];
        auto res = (faulty_val ^ good_val).MaskTo0(good_val.GetBitXPos());
        dt_status = dt_status | res;
      }
      return dt_status;
    }

    /**
     * 判断SO能够检测到哪些故障。
     * @return 返回SO检测到的故障标识：
     *      1、bit = 0： 表示该bit对应的故障无法被检测
     *      2、bit = 1： 表示该bit对应的故障能够被检测
     */
    LogicValue_T MeasureSos() {
      LogicValue_T dt_status(0, ~0);
      for (auto dff_id : fault_dff_ids_) {
        auto &dff_gptr = prim_netlist_->GetPrimNetlist()[dff_id];
        // only for full scan no non scan cell
        if (fault_group_id_[dff_id] != current_fault_group_id_) continue;
        LogicValue_T faulty_val = fault_machine_vals_[dff_id];
        LogicValue_T good_val = gsim_.good_machine_vals_[dff_id];
        LogicValue_T res = (faulty_val ^ good_val).MaskTo0(good_val.GetBitXPos());
        dt_status = dt_status | res;
      }
      return dt_status;
    }

    /**
     * 将当前故障组 @ProofsFaultSimulation::inject_faults_ 的故障效用清空，
     * 为下一个故障组的 fault simulation 作准备
     */
    void ClearFaultEffectOfCurFaultGroupForNext();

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
     * 对sp执行 fault simulation
     * @attention 该函数包含了 good simulation 和 fault simulation
     * @param sp 向量
     * @return 向量sp能够检测到的故障数量
     */
    int RunFaultSimulation(Pattern& sp);

    /**
     *
     * @return 返回故障仿真过程中激活的逻辑门数量
     */
    uint64_t GetEventsCount() { return fault_event_count_; }


   private:
    /// 故障列表: 存放不能影响(set, reset, clk)信号的故障
    std::list<SAF*> fault_list_;
    /// 故障列表: 存放能影响(set, reset, clk)信号的故障
    std::list<SAF*> ctrl_signal_fault_list_;
    /// 网表指针
    PrimNetlist* prim_netlist_;
    /// 激活的逻辑门数量
    uint64_t fault_event_count_{0};

    /// 故障组： <故障，故障注入的bit位>
    std::vector<std::pair<SAF*,BitLen_Type>> inject_faults_;

    /// 状态节点： { 一维： 故障id; 二维： 状态节点}
    std::vector<std::vector<StateNode>> fault_stateNodes_;
    /// proofs good simulation
    ProofsGoodSimulator<LogicValue_T>& gsim_;
    /// good simulation前一帧的逻辑值（只有DFF和Dlatch的逻辑值有效，其它gate的逻辑值不保证是上一帧的值）
    std::vector<LogicValue_T> prev_frame_good_machine_vals_;

    /// 事件队列
    EventsQueue fault_event_queue_;
    /// 逻辑仿真器：根据gate的输入值，按照gate逻辑运算规则，计算gate输出值
    Evaluation<LogicValue_T> evaluator_;



    /// 故障组id，在执行fault simulation之前一定要更新该值。效果类似于清空fault machine状态
    /// 防止前一次 fault simulation的残留状态对当前fault simulation产生影响。
    uint64_t current_fault_group_id_{0};

    /// 标识fault machine中保留的值属于哪个故障组。一维：gate id
    /// 如果 fault_group_id_[gate_id] = current_fault_group_id_, 表示fault machine的值有效
    /// 如果 fault_group_id_[gate_id] != current_fault_group_id_, 表示fault machine的值无效，
    ///     其存储的值是前面fault simulation的残留值，这时需要从 good machine中取值
    std::vector<uint64_t> fault_group_id_;


    /// 标识gate是否为故障点。一维：gate id
    std::vector<uint32_t> has_fault_;


    /// 记录故障效应传播到po的gate id
    std::vector<uint32_t> fault_po_ids_;


    /// 记录故障效应传播到dff的id
    std::vector<uint32_t> fault_dff_ids_;

//    std::vector<std::pair<BitLen_Type,LogicValue_T>> fault_mask_;


    /// 记录每个gate注入的故障。{ 一维： gate id; 二维： <故障类型， 故障注入的bit位> }
    std::vector<std::vector<std::pair<SAFType, BitLen_Type>>> fault_mask_;

    /// 保存故障电路中每个gate的逻辑值
    std::vector<LogicValue_T> fault_machine_vals_;

    /// 当前cycle的帧数
    uint32_t max_frame_{0};

    /// 目前处于当前cycle的哪一帧
    uint32_t curr_frame_{0};

    /// 当前帧是否需要measure po
    bool measure_po_ = false;

    /// 当前帧是否需要measure ppo
    bool measure_ppo_ = false;

    /// 记录 { fault id -> ffr head id } 映射关系
    std::vector<std::uint32_t> fault_to_ffrHead_;
    /// 记录 { gate id -> gate上存在的故障(并非gate上注入的故障) } 映射关系
    std::vector<std::vector<SAF*>> gate_to_faults_;

    /// 以下用来做 single event fault 映射关系
    /// 标识当前帧注入哪些故障
    std::set<std::uint32_t> injected_fault_at_current_frame_;
    /// 标识当前帧哪些故障被检测
    std::set<std::uint32_t> detected_fault_at_current_frame_;
    /// 记录 { head id -> 映射到该head上的故障 } 映射关系
    std::map<std::uint32_t, std::vector<SAF*>> head_mapping_faults_;

    std::set<std::uint32_t> un_mapped_;
    std::uint64_t mapped_count_ = 0;
    std::uint64_t block_count_ = 0;
    std::uint64_t effect_count_ = 0;

    /// 标识哪些gate能够影响(set, reset, clk)控制信号
    std::vector<std::uint32_t> ctrl_signals_;

    /// 记录 { fault id -> gate id } 映射关系
    std::vector<std::uint32_t> faultId_to_gateId_;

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



  /// 构造函数
  template<class LogicValue_T>
  ProofsFaultSimulator<LogicValue_T>::ProofsFaultSimulator(PrimNetlist* prim_netlist,
                                                           ProofsGoodSimulator<LogicValue_T>& gsim_)
  : prim_netlist_(prim_netlist),
        gsim_(gsim_),
        fault_event_queue_(prim_netlist_->MaxLevel() + 1,
                           prim_netlist_->GetPrimNetlist().size() + prim_netlist_->NumDFFs()){
    evaluator_.AllocFaninMem(8);
    AllocMemory();
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::AllocMemory() {
	  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		  report_func_flow_cnt_++;
		  LOG_INFO("[REPORT FUNCTION FLOW] ProofsFaultSimulator::AllocMemory")
	  }
	  auto start_time = std::chrono::steady_clock::now();
	  uint32_t size = prim_netlist_->GetPrimNetlist().size() + prim_netlist_->NumDFFs();
    fault_machine_vals_.resize(size);
    prev_frame_good_machine_vals_.resize(size);
    fault_group_id_.resize(size);
    has_fault_.resize(size);
    fault_mask_.resize(size);
    gate_to_faults_.resize(size, std::vector<SAF*>(2));
    ctrl_signals_.resize(size,0);
	  auto end_time = std::chrono::steady_clock::now();
		if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
			report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [PROOFS SIM] AllocMemory cost time: {:.5f}s", cost_time.count())
	  }
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::PreAnalysis() {
    std::queue<std::uint32_t > queue;
	  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		  report_func_flow_cnt_++;
		  LOG_INFO("[REPORT FUNCTION FLOW] ProofsFaultSimulator::PreAnalysis")
	  }
	  auto start_time = std::chrono::steady_clock::now();

//    for (auto gate_id : prim_netlist_->dff_ids_){
//      const auto& gate = prim_netlist_->GetPrimNetlist()[gate_id];
//      LOG_ASSERT(gate->FaninSize() == 4, "ERROR: dff fanin size error");
//      for (int idx = 0; idx < gate->FaninSize() - 1; ++idx){
//        std::uint32_t fanin_id = gate.GetAllFaninIds()[idx];
//        queue.push(fanin_id);
//        ctrl_signals_[fanin_id] = 1;
//      }
//    }
//
//    for (auto gate_id : prim_netlist_->dlat_ids_){
//      const auto& gate = prim_netlist_->GetPrimNetlist()[gate_id];
//      LOG_ASSERT(gate->FaninSize() == 4, "ERROR: dff fanin size error");
//      for (int idx = 0; idx < gate->FaninSize() - 1; ++idx){
//        std::uint32_t fanin_id = gate.GetAllFaninIds()[idx];
//        queue.push(fanin_id);
//        ctrl_signals_[fanin_id] = 1;
//      }
//    }

    std::uint32_t ctrl_sinal_count = 0;
    std::uint32_t ctrl_sinal_from_dff_or_dlat_count = 0;
    for (auto& gate : prim_netlist_->GetPrimNetlist()){
      if (gate->GetGType() != GType::G_DFF && gate->GetGType() != GType::G_DLAT){
        continue ;
      }
      LOG_ASSERT(gate->FaninSize() == 4, "ERROR: dff fanin size error");
      for (int idx = 0; idx < gate->FaninSize() - 1; ++idx){
        auto& fanin_gptr = gate->FaninGates()[idx];
        auto fanin_id = fanin_gptr->GetGId();
        auto& fanin_gate = prim_netlist_->GetPrimNetlist()[fanin_id];
        queue.push(fanin_id);
        ctrl_signals_[fanin_id] = 1;
        ctrl_sinal_count++;
      }
    }

    while (!queue.empty()){
      std::uint32_t gate_id = queue.front();
      queue.pop();

      const auto& gate = prim_netlist_->GetPrimNetlist()[gate_id];
      if (gate->GetGType() == GType::G_DFF || gate->GetGType() == GType::G_DLAT) {
        ctrl_sinal_from_dff_or_dlat_count++;
      }
      for (int idx = 0; idx < gate->FaninSize(); ++idx) {
        auto& fanin_gptr = gate->FaninGates()[idx];
        auto fanin_id = fanin_gptr->GetGId();
        if (ctrl_signals_[fanin_id] == 0){
          queue.push(fanin_id);
          ctrl_signals_[fanin_id] = 1;
          ctrl_sinal_count++;
        }
      }
    }

//    LOG_INFO("Control Signal size = {}",ctrl_sinal_count );
//    LOG_INFO("Non-Control Signal size = {}",prim_netlist_->GetPrimNetlist().size() - ctrl_sinal_count );
//    LOG_WARN("Control Signal come from dff or dlat size = {}", ctrl_sinal_from_dff_or_dlat_count);
	  auto end_time = std::chrono::steady_clock::now();
		if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
			report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [PROOFS SIM] PreAnalysis cost time: {:.5f}s", cost_time.count())
	  }
  }



  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::InitFaultList(const std::vector<SAF*>& sa_flist) {
	  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		  report_func_flow_cnt_++;
		  LOG_INFO("[REPORT FUNCTION FLOW] ProofsFaultSimulator::InitFaultList")
	  }
	  auto start_time = std::chrono::steady_clock::now();
	  PreAnalysis();
    fault_list_.clear();

//    fault_list_.assign(sa_flist.begin(), sa_flist.end());
    fault_stateNodes_.clear();
    fault_stateNodes_.resize(sa_flist.size());
    fault_to_ffrHead_.resize(sa_flist.size());
    faultId_to_gateId_.resize(sa_flist.size(),-1);

    for(int i = 0; i < sa_flist.size(); ++i){
      sa_flist[i]->SetSAFId(i);

      std::uint32_t gate_id = sa_flist[i]->GetSAFGate()->GetGId();

      // 建立 { fault id -> gate id } 映射关系
      faultId_to_gateId_[i] = gate_id;

      // 根据gate预分析结果，将故障分为两组： ctrl_signal_fault_list_ 和 fault_list_
      if (ctrl_signals_[gate_id] == 1){
        ctrl_signal_fault_list_.push_back(sa_flist[i]);
      } else {
        fault_list_.push_back(sa_flist[i]);
      }
//      ctrl_signal_fault_list_.push_back(sa_flist[i]);

      // 建立 { gate id -> gate上存在的故障 } 映射关系
      auto gType = sa_flist[i]->GetSAFType();
      if (gType == SAFType::SA0){
        gate_to_faults_[gate_id][0] = sa_flist[i];
      } else if (gType == SAFType::SA1){
        gate_to_faults_[gate_id][1] = sa_flist[i];
      } else {
        LOG_ASSERT(false, "ERROR")
      }
    }

//    LOG_INFO("ctrl signal fault list size = {}", ctrl_signal_fault_list_.size());
//    LOG_INFO("non ctrl signal fault list size = {}", fault_list_.size());
	  auto end_time = std::chrono::steady_clock::now();
		if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
			report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [PROOFS SIM] Init fault list cost time: {:.5f}s", cost_time.count())
	  }
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::ClearFaultEffectOfCurFaultGroupForNext() {
    auto& netlist = prim_netlist_->GetPrimNetlist();
    for (auto& fptr_pair : inject_faults_) {
      SAF* fptr = fptr_pair.first;
      auto gate_id = faultId_to_gateId_[fptr->GetSAFId()];
      has_fault_[gate_id] = 0;
      fault_mask_[gate_id].clear();
    }
    inject_faults_.clear();
    ResetFaultMachine();
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::ResetFaultMachine() {
    fault_po_ids_.clear();
    fault_dff_ids_.clear();

    if (current_fault_group_id_ == UINT32_MAX){
//      std::fill(fault_group_id_.begin(), fault_group_id_.end(),0);
      std::memset(&fault_group_id_[0], 0, fault_group_id_.size() * sizeof(std::uint64_t));
    }
  }

  template<class LogicValue_T>
  bool ProofsFaultSimulator<LogicValue_T>::ActiveFaultVerify(SAF* fptr, BitLen_Type fault_position_in_bits) {
    // 1, 在当前帧，故障是否激活
    // 2，在上一帧，故障效应是否传播到状态节点
    return ActiveFaultOnCurrentFrameVerify(fptr, fault_position_in_bits) || ActiveFaultOnPrevFrameVerify(fptr, fault_position_in_bits);
  }

  template<class LogicValue_T>
  bool ProofsFaultSimulator<LogicValue_T>::ActiveFaultOnCurrentFrameVerify(SAF* fptr, BitLen_Type fault_position_in_bits) {
    uint32_t new_id = faultId_to_gateId_[fptr->GetSAFId()];
    LogicValue_T good_val = gsim_.good_machine_vals_[new_id];
    LogicValue_T fault_val = good_val;
    auto fault_type = fptr->GetSAFType();
    if (fault_type == SAFType::SA0){
      fault_val = fault_val.MaskTo0(fault_position_in_bits);
    } else if (fault_type == SAFType::SA1){
      fault_val = fault_val.MaskTo1(fault_position_in_bits);
    } else {
      LOG_ASSERT(false, "ERROR: Not Support SAF Type");
    }
    if (fault_val != good_val){
      return true;
    }

    return false;
  }

  template<class LogicValue_T>
  bool ProofsFaultSimulator<LogicValue_T>::ActiveFaultOnPrevFrameVerify(SAF* fptr, BitLen_Type fault_position_in_bits) {
    return !fault_stateNodes_[fptr->GetSAFId()].empty();
  }


  template<class LogicValue_T>
  bool ProofsFaultSimulator<LogicValue_T>::BlockingCheck(SAF* fptr, BitLen_Type fault_position_in_bits) {
    std::uint32_t gate_id = fptr->GetSAFGate()->GetGId();

    auto& fgate = prim_netlist_->GetPrimNetlist()[gate_id];
    LogicValue_T good_val = gsim_.good_machine_vals_[gate_id];
    LogicValue_T fault_val  = good_val;
    auto fault_type = fptr->GetSAFType();
    if (fault_type == SAFType::SA0) {
      fault_val = fault_val.MaskTo0(fault_position_in_bits);
    } else if (fault_type == SAFType::SA1) {
      fault_val = fault_val.MaskTo1(fault_position_in_bits);
    } else {
      LOG_ASSERT(false, "ERROR: Not Support SAF Type");
    }

    LOG_ASSERT(fault_val != good_val, "ERROR:");

    if (fgate->GetGType() == GType::G_DFF || fgate->GetGType() == GType::G_DLAT) {
      return false;
    }
    if (fgate->GetGType() == GType::G_PO || fgate->FanoutSize() >= 2) {
      return false;
    }

    fault_machine_vals_[gate_id] = fault_val;
    fault_group_id_[gate_id] = current_fault_group_id_;
    AddActiveGateToEvents(*fgate);

    bool is_blocking = false;
    while (!fault_event_queue_.empty()) {
      uint32_t gate_id = fault_event_queue_.pop();
      //      fault_event_count_++;

      auto& active_gate = prim_netlist_->GetPrimNetlist()[gate_id];
      auto logic_type = active_gate->GetGType();


      switch (logic_type) {
        case GType::G_DFF:{
          fault_event_queue_.ClearEvents();
          return false;
        }
        case GType::G_DLAT:{
          fault_event_queue_.ClearEvents();
          return false;
        }
        default:{
          SetInputLineValue(*active_gate);
          auto new_val = evaluator_.Evaluate(logic_type);

          bool is_diff = SetFaultVal(*active_gate, new_val);

          if (active_gate->FanoutSize() >= 2 || logic_type == GType::G_PO) {
            LOG_ASSERT(fault_event_queue_.empty(), "ERROR: ffr event queue not empty");
            return !is_diff;
          }
          if (is_diff) {
            AddActiveGateToEvents(*active_gate);
          }
        }
      }

    }

    return false;
  }

  template<class LogicValue_T>
  std::pair<bool, SAF*> ProofsFaultSimulator<LogicValue_T>::FFRFaultSimulationToHead(SAF* fptr,
                                                                                            BitLen_Type fault_position_in_bits) {
	  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		  report_func_flow_cnt_++;
		  LOG_INFO("[REPORT FUNCTION FLOW] ProofsFaultSimulator::FFRFaultSimulationToHead")
	  }
	  auto start_time = std::chrono::steady_clock::now();
	  std::uint32_t gate_id = fptr->GetSAFGate()->GetGId();

    auto& fgate = prim_netlist_->GetPrimNetlist()[gate_id];
    LogicValue_T good_val = gsim_.good_machine_vals_[gate_id];
    LogicValue_T fault_val  = good_val;
    auto fault_type = fptr->GetSAFType();
    if (fault_type == SAFType::SA0) {
      fault_val = fault_val.MaskTo0(fault_position_in_bits);
    } else if (fault_type == SAFType::SA1) {
      fault_val = fault_val.MaskTo1(fault_position_in_bits);
    } else {
      LOG_ASSERT(false, "ERROR: Not Support SAF Type");
    }

    LOG_ASSERT(fault_val != good_val, "ERROR:");

    if (fgate->GetGType() == GType::G_DFF || fgate->GetGType() == GType::G_DLAT) {
      return {true, fptr};
    }
    if (fgate->GetGType() == GType::G_PO || fgate->FanoutSize() >= 2) {
      return {true, fptr};
    }



    fault_machine_vals_[gate_id] = fault_val;
    fault_group_id_[gate_id] = current_fault_group_id_;
    AddActiveGateToEvents(*fgate);

    auto [is_detected_at_head, ffr_head] = EventDrivenStopAtHead();
	  auto end_time = std::chrono::steady_clock::now();
		if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
			report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [PROOFS SIM] FFRFaultSimulationToHead cost time: {:.5f}s", cost_time.count())
	  }
    if (is_detected_at_head) {
      if (ffr_head == -1) {
        return {true, fptr};
      }
      auto fval_at_head = GetFaultVal(ffr_head);
      fval_at_head = fval_at_head.ExpandByBitMask(fault_position_in_bits);
      LOG_ASSERT(fval_at_head != gsim_.good_machine_vals_[ffr_head], "ERROR: ")
      if (fval_at_head == LogicValue_T(0, V64_ONE)){
        return {true, gate_to_faults_[ffr_head][0]};
      } else if (fval_at_head == LogicValue_T(V64_ONE, 0)){
        return {true, gate_to_faults_[ffr_head][1]};
      } else {
        return {true, fptr};
//        LOG_ASSERT(false, "ERROR: Only Support fault val 0 and 1 at head");
      }
    } else if (ffr_head != -1) {
      return {false, nullptr};
    }

    return {true, fptr};
  }


  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::RestoreStateNode(BitLen_Type active_position_in_bits,
                                                            const std::vector<StateNode>& state_nodes) {
    for (int i = 0; i < state_nodes.size(); ++i){
      auto& state_info = state_nodes[i];
      LogicValue_T sel = LogicValue_T(active_position_in_bits,~active_position_in_bits);

      if (state_info.type_ == 0){
        uint32_t slave_dff_id = state_info.gid;
        uint32_t master_dff_id = gsim_.slave2master_[slave_dff_id];
        auto& master_state = state_nodes[i+1];
        assert(master_state.type_ == 1);

        if (state_info.f_val != gsim_.good_machine_vals_[slave_dff_id] ||
            master_state.f_val != gsim_.good_machine_vals_[master_dff_id]){

          if (state_info.f_val != gsim_.good_machine_vals_[slave_dff_id]) {
            AddActiveGateToEvents(*prim_netlist_->GetPrimNetlist()[slave_dff_id]);
          }

          if (fault_group_id_[slave_dff_id] != current_fault_group_id_){
            fault_dff_ids_.emplace_back(slave_dff_id);
            fault_group_id_[slave_dff_id] = current_fault_group_id_;
            fault_group_id_[master_dff_id] = current_fault_group_id_;
            fault_machine_vals_[slave_dff_id] = prev_frame_good_machine_vals_[slave_dff_id];
            fault_machine_vals_[master_dff_id] = prev_frame_good_machine_vals_[master_dff_id];
          }

          LogicValue_T new_slave_val = ((sel & state_info.f_val)
                                        | (~sel & fault_machine_vals_[slave_dff_id]));
          LogicValue_T new_master_val = ((sel & master_state.f_val)
                                         | (~sel & fault_machine_vals_[master_dff_id]));
          fault_machine_vals_[slave_dff_id] = new_slave_val;
          fault_machine_vals_[master_dff_id] = new_master_val;
          fault_group_id_[master_dff_id] = current_fault_group_id_;
          fault_group_id_[slave_dff_id] = current_fault_group_id_;
          fault_event_queue_.push(slave_dff_id, prim_netlist_->GetPrimNetlist()[slave_dff_id]->GetDPI());
        }
        ++i;
      } else if (state_info.type_ == 2){
        uint32_t dlatch_id = state_info.gid;
        if (state_info.f_val != gsim_.good_machine_vals_[dlatch_id]){
          if (fault_group_id_[dlatch_id] != current_fault_group_id_){
            fault_group_id_[dlatch_id] = current_fault_group_id_;
            fault_machine_vals_[dlatch_id] = prev_frame_good_machine_vals_[dlatch_id];
          }
          fault_machine_vals_[dlatch_id] = ((sel & state_info.f_val)
                                           | (~sel & fault_machine_vals_[dlatch_id]));
          fault_event_queue_.push(dlatch_id, prim_netlist_->GetPrimNetlist()[dlatch_id]->GetDPI());
          AddActiveGateToEvents(*prim_netlist_->GetPrimNetlist()[dlatch_id]);
        }
      } else {
        assert(false);
      }
    }
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::InjectAGroupFault(BitLen_Type useful_bit) {
    fault_mask_.reserve(inject_faults_.size());
    // 遍历故障组中的每个故障
    for(auto& pair : inject_faults_){
      // 故障
      SAF* fptr = pair.first;
      // 故障注入的bit位
      BitLen_Type active_position_in_bits = pair.second;
      uint32_t gate_id = faultId_to_gateId_[fptr->GetSAFId()];
      auto& fgate = prim_netlist_->GetPrimNetlist()[gate_id];

      LogicValue_T gval = gsim_.good_machine_vals_[gate_id];
      LogicValue_T fval = gval;
      if (fptr->GetSAFType() == SAFType::SA0){
        fval = gval.MaskTo0(active_position_in_bits);
      } else {
        fval = gval.MaskTo1(active_position_in_bits);
      }

      // 在当前帧注入故障
      if (gval != fval){
        // 已有其他故障注入，那么故障效应需要累加。
        // 对于一个故障门，一个故障组内可能同时含有故障门的SA0和SA1故障
        if (fault_group_id_[gate_id] == current_fault_group_id_){
          LogicValue_T current_fval = fault_machine_vals_[gate_id];
          if (fptr->GetSAFType() == SAFType::SA0) {
            current_fval = current_fval.MaskTo0(active_position_in_bits);
          } else {
            current_fval = current_fval.MaskTo1(active_position_in_bits);
          }
          fault_machine_vals_[gate_id] = current_fval;
        } else {
          fault_machine_vals_[gate_id] = fval;
          fault_group_id_[gate_id] = current_fault_group_id_;
        }

//        LogicValue_T current_fval = GetFaultVal(gate_id);
//        if (fptr->GetSAFType() == SAFType::SA0){
//          current_fval = current_fval.MaskTo0(active_position_in_bits);
//        } else {
//          current_fval = current_fval.MaskTo1(active_position_in_bits);
//        }
//        fault_machine_vals_[gate_id] = current_fval;
//        fault_group_id_[gate_id] = current_fault_group_id_;


        AddActiveGateToEvents(*fgate);

        if (fgate->GetGType() == GType::G_PO){
          fault_po_ids_.push_back(gate_id);
        }
        if (fgate->GetGType() == GType::G_DFF){
          fault_dff_ids_.push_back(gate_id);
        }

      }

      // 检测该故障在上帧的故障效应是否传播到当前帧,
      // 如果传播到的话，需要将故障效应在当前帧恢复
      auto& state_nodes = fault_stateNodes_[fptr->GetSAFId()];
      if (!state_nodes.empty()) {
        RestoreStateNode(active_position_in_bits, state_nodes);
        state_nodes.clear();
      }

      // 标记故障门，表示这是一个故障点
      has_fault_[gate_id] = 1;
      fault_mask_[gate_id].emplace_back(fptr->GetSAFType(), active_position_in_bits);
    }
  }


  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::SetInputLineValue(Gate& gate) {
    size_t fanin_size = gate.FaninSize();
    auto logic_type = gate.GetGType();
    evaluator_.SetFaninSize(fanin_size);
    for(int i = 0; i < fanin_size; ++i){
      auto fanin_id = gate.FaninGates()[i]->GetGId();
      evaluator_.SetPinValue(i, GetFaultVal(fanin_id));
    }

    uint32_t gate_id = gate.GetGId();
    switch (logic_type) {
      case GType::G_DFF:{
        uint32_t master_dff_id = gsim_.slave2master_[gate_id];
        if (fault_group_id_[gate_id] == current_fault_group_id_){
          evaluator_.SetDffMasterVal(fault_machine_vals_[master_dff_id]);
          evaluator_.SetDffSlaveVal(fault_machine_vals_[gate_id]);
        } else {
          evaluator_.SetDffMasterVal(prev_frame_good_machine_vals_[master_dff_id]);
          evaluator_.SetDffSlaveVal(prev_frame_good_machine_vals_[gate_id]);
        }
        break ;
      }
      case GType::G_DLAT:{
        if (fault_group_id_[gate_id] == current_fault_group_id_){
          evaluator_.SetLatchHoldVal(fault_machine_vals_[gate_id]);
        } else {
          evaluator_.SetLatchHoldVal(prev_frame_good_machine_vals_[gate_id]);
        }
        break ;
      }
      default:
        break ;
    }
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::EventDriven() {
    while (!fault_event_queue_.empty()){
      uint32_t gate_id = fault_event_queue_.pop();
      if (debug_mode_ && report_debug_mode_cnt_ < report_debug_mode_max_cnt_) {
	      report_debug_mode_cnt_++;
	      LOG_DEBUG("[DEBUG MODE] [PROOFS FAULT SIM] fevent_queue_ front gid: {}, has fault: {}", gate_id, has_fault_[gate_id])
	      fault_event_count_++;
      }

      auto& active_gate = prim_netlist_->GetPrimNetlist()[gate_id];
      auto logic_type = active_gate->GetGType();

      SetInputLineValue(*active_gate);
      auto new_val = evaluator_.Evaluate(logic_type);

      // 如果active_gate为故障门，
      // 那么遍历故障门处注入的故障，然后根据注入的故障修改输出值
      if (__builtin_expect(((has_fault_[gate_id])), 0)) {
        const auto& faults_at_gate = fault_mask_[gate_id];
        for (auto& fault_pos : faults_at_gate){
          BitLen_Type mask = fault_pos.second;
          if (fault_pos.first == SAFType::SA0){
            new_val = new_val.MaskTo0(mask);
          } else {
            new_val = new_val.MaskTo1(mask);
          }
        }
      }

      bool is_diff = SetFaultVal(*active_gate, new_val);
      if (is_diff && curr_frame_ != 2){
        AddActiveGateToEvents(*active_gate);
      }
    }
  }

  template<class LogicValue_T>
  std::pair<bool, std::uint32_t> ProofsFaultSimulator<LogicValue_T>::EventDrivenStopAtHead() {
    bool contain_dff = false;
    while (!fault_event_queue_.empty()){
      uint32_t gate_id = fault_event_queue_.pop();
//      fault_event_count_++;

      auto& active_gate = prim_netlist_->GetPrimNetlist()[gate_id];
      auto logic_type = active_gate->GetGType();

      SetInputLineValue(*active_gate);
      auto new_val = evaluator_.Evaluate(logic_type);

      bool is_diff = SetFaultVal(*active_gate, new_val);
      if (logic_type == GType::G_DFF || logic_type == GType::G_DLAT) {
        contain_dff = true;
        fault_event_queue_.ClearEvents();
        return {true, -1};
      }
      if (active_gate->FanoutSize() >= 2 || active_gate->GetGType() == GType::G_PO) {
        LOG_ASSERT(fault_event_queue_.empty(), "ERROR: ffr event queue not empty");
        return {is_diff, gate_id};
      }
      if (is_diff){
        AddActiveGateToEvents(*active_gate);
      }
    }
//    LOG_ASSERT(false, "ERROR: ");
    return {contain_dff, -1};
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::StoreStateNode(Gate& gate, const LogicValue_T& new_val) {
    uint32_t gate_id = gate.GetGId();
    if (gate.GetGType() == GType::G_DFF){
      if (gsim_.good_machine_vals_[gate_id] == new_val &&
          gsim_.good_machine_vals_[gsim_.slave2master_[gate_id]] ==
              evaluator_.GetDffMasterVal()) {
        return;
      }
      for (int j = 0; j < inject_faults_.size(); ++j) {
        int fid = inject_faults_[j].first->GetSAFId();
        BitLen_Type curr_fault_mask = inject_faults_[j].second;
        auto& state_of_fault = fault_stateNodes_[fid];

        LogicValue_T curr_fault_slave_val =
            new_val.ExpandByBitMask(curr_fault_mask);
        LogicValue_T curr_fault_master_val =
            evaluator_.GetDffMasterVal().ExpandByBitMask(curr_fault_mask);
        if (gsim_.good_machine_vals_[gate_id] != curr_fault_slave_val ||
            gsim_.good_machine_vals_[gsim_.slave2master_[gate_id]] !=
                curr_fault_master_val) {
          state_of_fault.emplace_back(curr_fault_slave_val, gate_id, 0);
          state_of_fault.emplace_back(curr_fault_master_val, gate_id, 1);
        }
      }
    } else if (gate.GetGType() == GType::G_DLAT){
      if (gsim_.good_machine_vals_[gate_id] != new_val){
        for (int j = 0; j < inject_faults_.size(); j++){
          int fault_id = inject_faults_[j].first->GetSAFId();
          BitLen_Type active_position_in_bits = inject_faults_[j].second;
          auto& state_of_fault = fault_stateNodes_[fault_id];
          LogicValue_T fault_effect_of_fault = new_val.ExpandByBitMask(active_position_in_bits);
          if (gsim_.good_machine_vals_[gate_id] != fault_effect_of_fault){
            state_of_fault.emplace_back(fault_effect_of_fault, gate_id, 2);
          }
        }
      }
    }
  }

  template<class LogicValue_T>
  void ProofsFaultSimulator<LogicValue_T>::StoreStateNode() {

    // 遍历故障效应传播到的DFF
    for (auto slave_dff_id : fault_dff_ids_){
      uint32_t master_dff_id = gsim_.slave2master_[slave_dff_id];
      const auto& slave_val = GetFaultVal(slave_dff_id);
      const auto& master_val = GetFaultVal(master_dff_id);
//      const auto& master_val = (fault_group_id_[slave_dff_id] == current_fault_group_id_)
//          ? fault_machine_vals_[master_dff_id] : gsim_.good_machine_vals_[master_dff_id];

      // 只要故障效应传播到 Master 或 Slave 端，那么两者都的状态都保存
      if (gsim_.good_machine_vals_[slave_dff_id] != slave_val ||
          gsim_.good_machine_vals_[master_dff_id] != master_val) {
        // 遍历故障组，确定哪些故障的故障效应传播到 slave_dff_id 或 master_dff_id
        for (auto& inject_fault : inject_faults_) {
          int fid = inject_fault.first->GetSAFId();
          BitLen_Type curr_fault_mask = inject_fault.second;

//          auto iter =
//              head_mapping_faults_.find(fid);
//          if (iter != head_mapping_faults_.end()){
//            for (SAF* fptr : iter->second){
//              auto& state_of_fault = fault_stateNodes_[fptr->GetSAFId()];
//
//              LogicValue_T curr_fault_slave_val =
//                  slave_val.ExpandByBitMask(curr_fault_mask);
//              LogicValue_T curr_fault_master_val =
//                  master_val.ExpandByBitMask(curr_fault_mask);
//
//              if (gsim_.good_machine_vals_[slave_dff_id] != curr_fault_slave_val ||
//                  gsim_.good_machine_vals_[master_dff_id] !=
//                      curr_fault_master_val) {
//                state_of_fault.emplace_back(curr_fault_slave_val, slave_dff_id, 0);
//                state_of_fault.emplace_back(curr_fault_master_val, slave_dff_id, 1);
//              }
//            }
//          }
//          if (un_mapped_.find(fid) != un_mapped_.end()) {
//            auto& state_of_fault = fault_stateNodes_[fid];
//
//            LogicValue_T curr_fault_slave_val =
//                slave_val.ExpandByBitMask(curr_fault_mask);
//            LogicValue_T curr_fault_master_val =
//                master_val.ExpandByBitMask(curr_fault_mask);
//
//            if (gsim_.good_machine_vals_[slave_dff_id] != curr_fault_slave_val ||
//                gsim_.good_machine_vals_[master_dff_id] !=
//                    curr_fault_master_val) {
//              state_of_fault.emplace_back(curr_fault_slave_val, slave_dff_id, 0);
//              state_of_fault.emplace_back(curr_fault_master_val, slave_dff_id, 1);
//            }
//          }

          auto& state_of_fault = fault_stateNodes_[fid];
//          LOG_ASSERT(state_of_fault.empty(), "ERROR: State Nodes of fault not empty");
          LogicValue_T curr_fault_slave_val =
              slave_val.ExpandByBitMask(curr_fault_mask);
          LogicValue_T curr_fault_master_val =
              master_val.ExpandByBitMask(curr_fault_mask);

          // 如果inject_fault的故障效应传播到 master_dff_id 或 slave_dff_id
          // 那么需要将inject_fault的故障效应记录
          if (gsim_.good_machine_vals_[slave_dff_id] != curr_fault_slave_val ||
              gsim_.good_machine_vals_[master_dff_id] !=
                  curr_fault_master_val) {
            state_of_fault.emplace_back(curr_fault_slave_val, slave_dff_id, 0);
            state_of_fault.emplace_back(curr_fault_master_val, slave_dff_id, 1);
          }

        }
      }
    }

    // 处理DLatch
    for (auto& dlat_gptr : prim_netlist_->GetDLATGates()){
      auto dlat_id = dlat_gptr->GetGId();
      const auto& fault_val = GetFaultVal(dlat_id);
      if (gsim_.good_machine_vals_[dlat_id] != fault_val){
        for (auto& inject_fault : inject_faults_){
          int fault_id = inject_fault.first->GetSAFId();
          BitLen_Type active_position_in_bits = inject_fault.second;

//          auto iter =
//              head_mapping_faults_.find(fault_id);
//          if (iter != head_mapping_faults_.end()){
//            for (SAF* fptr : iter->second){
//              auto& state_of_fault = fault_stateNodes_[fptr->GetSAFId()];
//
//              LogicValue_T fault_effect_of_fault = fault_val.ExpandByBitMask(active_position_in_bits);
//              if (gsim_.good_machine_vals_[dlat_id] != fault_effect_of_fault){
//                state_of_fault.emplace_back(fault_effect_of_fault, dlat_id, 2);
//              }
//            }
//          }
//          if (un_mapped_.find(fault_id) != un_mapped_.end()){
//            auto& state_of_fault = fault_stateNodes_[fault_id];
//            LogicValue_T fault_effect_of_fault = fault_val.ExpandByBitMask(active_position_in_bits);
//            if (gsim_.good_machine_vals_[dlat_id] != fault_effect_of_fault){
//              state_of_fault.emplace_back(fault_effect_of_fault, dlat_id, 2);
//            }
//          }

          auto& state_of_fault = fault_stateNodes_[fault_id];
          LogicValue_T fault_effect_of_fault = fault_val.ExpandByBitMask(active_position_in_bits);
          if (gsim_.good_machine_vals_[dlat_id] != fault_effect_of_fault){
            state_of_fault.emplace_back(fault_effect_of_fault, dlat_id, 2);
          }
        }
      }
    }

  }

  template<class LogicValue_T>
  int ProofsFaultSimulator<LogicValue_T>::FaultSimulationGroup(BitLen_Type useful_bit, std::uint32_t start_level) {
	  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		  report_func_flow_cnt_++;
		  LOG_INFO("[REPORT FUNCTION FLOW] ProofsFaultSimulator::FaultSimulationGroup")
	  }
	  auto start_time = std::chrono::steady_clock::now();

	  // 注入故障
    InjectAGroupFault(useful_bit);
    // 设置事件驱动开始的level
    fault_event_queue_.InitCurrLevel((int)start_level);
    // 执行事件驱动算法
    EventDriven();


    if (!measure_ppo_){
      // 状态节点保存
      StoreStateNode();
    }

    // 检测
    int dt_count = 0;
    LogicValue_T all_dt_res(0, ~0);
    if (measure_po_){
      all_dt_res = all_dt_res | MeasurePOs();
    }

    if (measure_ppo_){
      all_dt_res = all_dt_res | MeasureSos();
      for (auto& [fptr, mask] : inject_faults_) {
        fault_stateNodes_[fptr->GetSAFId()].clear();
      }
    }

    if (all_dt_res != LogicValue_T(0, ~0)) {
      for (auto& sel_fptr : inject_faults_) {
        BitLen_Type a = sel_fptr.second;
        LogicValue_T res =
            all_dt_res & LogicValue_T(sel_fptr.second, ~sel_fptr.second);
        // 如果故障被激活，那么故障的状态节点需要清空，防止已被检测到的故障被重复注入
        if (res.GetBit1Pos()) {
          fault_stateNodes_[sel_fptr.first->GetSAFId()].clear();

//          auto iter =
//              head_mapping_faults_.find(sel_fptr.first->GetSAFId());
//          if (iter != head_mapping_faults_.end() && measure_po_){
//            for (SAF* fptr : iter->second){
//              if (fptr->GetSAFStatus() != SAFStatus::DS){
//                ++dt_count;
//                fptr->SetSAFStatus(SAFStatus::DS);
//                fault_stateNodes_[fptr->GetSAFId()].clear();
////                LOG_INFO("Detected: " + fptr->GetFaultName() + " " + SAFType2Name[fptr->GetSAFType()]);
//              }
//            }
//            detected_fault_at_current_frame_.insert(sel_fptr.first->GetSAFId());
//
//          }
//          if (un_mapped_.find(sel_fptr.first->GetSAFId()) != un_mapped_.end()){
//            if (sel_fptr.first->GetSAFStatus() != SAFStatus::DS){
//              ++dt_count;
//              sel_fptr.first->SetSAFStatus(SAFStatus::DS);
//              //            LOG_INFO("Detected: " + sel_fptr.first->GetSAFName() + " " + SAFType2Name[sel_fptr.first->GetSAFType()]);
//            }
//          }

          if (sel_fptr.first->GetSAFStatus() != SAFStatus::DS){
            ++dt_count;
              sel_fptr.first->SetSAFStatus(SAFStatus::DS);
            // LOG_INFO("Detected: " + sel_fptr.first->GetSAFName() + " " + SAFType2Name[sel_fptr.first->GetSAFType()]);
          }

        } else if (res.GetBitXPos()) {
            sel_fptr.first->SetSAFStatus(SAFStatus::PT);
        }
      }
    }
	  auto end_time = std::chrono::steady_clock::now();
		if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
			report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [PROOFS SIM] FaultSimulationGroup cost time: {:.5f}s", cost_time.count())
	  }
    ++current_fault_group_id_;
    return dt_count;

  }

#define SINGLE_MULTI_SEPARATE

  template<class LogicValue_T>
  int ProofsFaultSimulator<LogicValue_T>::FaultSimulationOnCurrentFrame(
      BitLen_Type useful_bit,
      std::list<SAF*>& flist,
      std::uint32_t start_level) {

    int dt_count = 0;
    // 存储 single event fault
    std::vector<std::pair<SAF*,BitLen_Type>> single_events;
    // 存储 multiply event fault
    std::vector<std::pair<SAF*,BitLen_Type>> multi_events;
    single_events.reserve(useful_bit);
    multi_events.reserve(useful_bit);

    for (auto iter = flist.begin(); iter != flist.end(); ){
      auto& fault_status = (*iter)->GetSAFStatus();
      if (fault_status == SAFStatus::DS || fault_status == SAFStatus::UU ||
          fault_status == SAFStatus::TI || fault_status == SAFStatus::BL ||
          fault_status == SAFStatus::DI) {
        iter = flist.erase(iter);
        continue ;
      }

      SAF* fptr = *iter;

#ifdef SINGLE_MULTI_SEPARATE
      {
        // 如果上一帧的故障效应传播到状态节点，那么表示故障能够被激活
        if (!fault_stateNodes_[fptr->GetSAFId()].empty()){
          BitLen_Type fault_position_in_bits = static_cast<BitLen_Type>(1) << (multi_events.size());
          multi_events.emplace_back(fptr,fault_position_in_bits);
          // 如果multi events fault故障组已满，那么将其加入到inject_faults
          if (multi_events.size() == useful_bit){
            inject_faults_ = std::move(multi_events);
            multi_events.clear();
            multi_events.reserve(useful_bit);
          }
        } else {
          BitLen_Type fault_position_in_bits = static_cast<BitLen_Type>(1) << (single_events.size());
//          BitLen_Type fault_position_in_bits = ~(uint64_t(0));

          if (curr_frame_ != 2){
            // 如果故障能够在当前帧被激活
            bool is_active = ActiveFaultOnCurrentFrameVerify(fptr, fault_position_in_bits);

            if (is_active){
              //              current_fault_group_id_++;
              //              bool is_blocking = BlockingCheck(fptr, fault_position_in_bits);
              //              ResetFaultMachine();
              //              block_count_++;
              //              if (!is_blocking) {
              //                effect_count_++;
              //                single_events.emplace_back(fptr, fault_position_in_bits);
              //              }

              single_events.emplace_back(fptr, fault_position_in_bits);
            }
            // 如果single event fault故障组已满，那么将其加入到inject_faults
            if (single_events.size() == useful_bit){
              inject_faults_ = std::move(single_events);
              single_events.clear();
              single_events.reserve(useful_bit);
            }
          }

        }
      }
#else
      {
        BitLen_Type fault_position_in_bits = static_cast<BitLen_Type>(1)
                                             << (inject_faults_.size());
        if (!fault_stateNodes_[fptr->GetSAFId()].empty()) {
          un_mapped_.insert(fptr->GetSAFId());
          inject_faults_.emplace_back(fptr, fault_position_in_bits);
        } else if (ActiveFaultVerify---(fptr, fault_position_in_bits)) {
          //          if (fptr->GetSAFName().find("U14") != std::string::npos){
          //            LOG_INFO("find....")
          //          }
          //          current_fault_group_id_++;
          //          auto is_dected_at_head_and_mapping_fptr = FFRFaultSimulationToHead(fptr, fault_position_in_bits);
          //          ResetFaultMachine();
          //          mapped_count_++;
          //
          //          if (is_dected_at_head_and_mapping_fptr.first) {
          //
          //            auto mapped_fault = is_dected_at_head_and_mapping_fptr.second;
          //            if (mapped_fault && mapped_fault != fptr && fault_stateNodes_[mapped_fault->GetSAFId()].empty()){
          //              auto mapped_fault_id = mapped_fault->GetSAFId();
          //              effect_count_++;
          //              if (detected_fault_at_current_frame_.find(mapped_fault_id)
          //                  != detected_fault_at_current_frame_.end()){
          //                LOG_INFO("find....")
          //                fptr->SetSAFStatus(SAFStatus::DS);
          //                dt_count++;
          //              } else if (injected_fault_at_current_frame_.find(mapped_fault_id)
          //                         != injected_fault_at_current_frame_.end()){
          //                head_mapping_faults_[mapped_fault_id].emplace_back(fptr);
          //              } else {
          //                inject_faults_.emplace_back(mapped_fault, fault_position_in_bits);
          //                injected_fault_at_current_frame_.insert(mapped_fault->GetSAFId());
          //                head_mapping_faults_.insert({mapped_fault_id,{}});
          //                head_mapping_faults_[mapped_fault_id].emplace_back(fptr);
          //              }
          //            } else {
          ////              injected_fault_at_current_frame_.insert(fptr->GetSAFId());
          ////              head_mapping_faults_.insert({fptr->GetSAFId(), {}});
          ////              head_mapping_faults_[fptr->GetSAFId()].emplace_back(fptr);
          //              inject_faults_.emplace_back(fptr, fault_position_in_bits);
          //              un_mapped_.insert(fptr->GetSAFId());
          //            }
          //
          ////            inject_faults_.emplace_back(fptr, fault_position_in_bits);
          //          } else {
          //            block_count_++;
          ////            inject_faults_.emplace_back(fptr, fault_position_in_bits);
          ////            injected_fault_at_current_frame_.insert(fptr->GetSAFId());
          ////            head_mapping_faults_.insert({fptr->GetSAFId(), {}});
          ////            head_mapping_faults_[fptr->GetSAFId()].emplace_back(fptr);
          ////            inject_faults_.emplace_back(fptr, fault_position_in_bits);
          //          }

          un_mapped_.insert(fptr->GetSAFId());
          inject_faults_.emplace_back(fptr, fault_position_in_bits);
        }

      }
#endif

      // 如果inject_faults已满，那么执行一个故障仿真
      if (inject_faults_.size() == useful_bit){
        current_fault_group_id_++;
        dt_count += FaultSimulationGroup(useful_bit, start_level);
        ClearFaultEffectOfCurFaultGroupForNext();
        injected_fault_at_current_frame_.clear();
        head_mapping_faults_.clear();
        un_mapped_.clear();
      }
      iter++;
    }

#ifdef SINGLE_MULTI_SEPARATE
    // 处理尾部一些残余的故障
    if (!single_events.empty()){
      inject_faults_ = std::move(single_events);
      dt_count += FaultSimulationGroup(useful_bit, start_level);
      ClearFaultEffectOfCurFaultGroupForNext();
      single_events.clear();
      single_events.reserve(useful_bit);
    }
    if (!multi_events.empty()){
      inject_faults_ = std::move(multi_events);
      dt_count += FaultSimulationGroup(useful_bit, start_level);
      ClearFaultEffectOfCurFaultGroupForNext();
      multi_events.clear();
      multi_events.reserve(useful_bit);
    }
#else
    if (!inject_faults_.empty()){
      current_fault_group_id_++;
      dt_count += FaultSimulationGroup(useful_bit, start_level);
      ClearFaultEffectOfCurFaultGroupForNext();
      injected_fault_at_current_frame_.clear();
      head_mapping_faults_.clear();
      un_mapped_.clear();
    }
#endif
    return dt_count;
  }



  template<class LogicValue_T>
  int ProofsFaultSimulator<LogicValue_T>::FaultSimulationOnCurrentFrame(BitLen_Type useful_bit) {
    int dt_count = 0;
    current_fault_group_id_++;
    detected_fault_at_current_frame_.clear();
    injected_fault_at_current_frame_.clear();
    head_mapping_faults_.clear();

    // 对ctrl_signal_fault_list故障列表执行故障仿真
    dt_count += FaultSimulationOnCurrentFrame(useful_bit, ctrl_signal_fault_list_, 1);
//    LOG_INFO("ctrl signal fault list size = {}", ctrl_signal_fault_list_.size());
    /////////////////////////////////////////////

    // 对fault_list故障列表执行故障仿真
    dt_count += FaultSimulationOnCurrentFrame(useful_bit, fault_list_, 0);
//    LOG_INFO("not ctrl signal fault list size = {}", fault_list_.size());

//    LOG_INFO("all: " + std::to_string(mapped_count_))

//    LOG_INFO("effect/all = {}/{} = {} ",
//             std::to_string(effect_count_),
//             std::to_string(block_count_),
//             std::to_string(effect_count_*1.0 / block_count_));
//    mapped_count_ = 0;
//    block_count_ = 0;
//    effect_count_ = 0;

    return dt_count;
  }



  template<class LogicValue_T>
  bool ProofsFaultSimulator<LogicValue_T>::SetFaultVal(
      Gate& gate, const LogicValue_T& new_val) {
    auto logic_type = gate.GetGType();
    uint32_t gate_id = gate.GetGId();
    bool is_diff = false;

    switch (logic_type) {
      case GType::G_PO:{
        if (new_val != GetFaultVal(gate_id)){
          fault_machine_vals_[gate_id] = new_val;
          is_diff = true;
          if (fault_group_id_[gate_id] != current_fault_group_id_){
            fault_group_id_[gate_id] = current_fault_group_id_;
            if (measure_po_) {
              fault_po_ids_.emplace_back(gate_id);
            }
          }
        }
        break ;
      }
      case GType::G_DFF:{
        uint32_t master_dff_id = gsim_.slave2master_[gate_id];

//        const auto& old_slave_dff_val = GetFaultVal(gate_id);
//        const auto& old_master_dff_val = GetFaultVal(master_dff_id);
//        const auto& new_master_dff_val = evaluator_.GetDffMasterVal();
//
//        is_diff = (old_slave_dff_val != new_val);
//        bool master_is_diff = (old_master_dff_val != new_master_dff_val);
//        if (is_diff || master_is_diff){
//          fault_dff_ids_.emplace_back(gate_id);
//        }
//
//        if (is_diff){
//          fault_machine_vals_[gate_id] = new_val;
//          fault_group_id_[gate_id] = current_fault_group_id_;
//        }
//        if (master_is_diff){
//          fault_machine_vals_[master_dff_id] = new_master_dff_val;
//          fault_group_id_[master_dff_id] = current_fault_group_id_;
//        }



        if (fault_group_id_[gate_id] != current_fault_group_id_) {
          is_diff = (new_val != gsim_.good_machine_vals_[gate_id]);
          fault_machine_vals_[master_dff_id] = evaluator_.GetDffMasterVal();
          fault_machine_vals_[gate_id] = new_val;
          fault_group_id_[gate_id] = current_fault_group_id_;
          fault_group_id_[master_dff_id] = current_fault_group_id_;
          fault_dff_ids_.emplace_back(gate_id);
        } else {
          is_diff = (new_val != fault_machine_vals_[gate_id]);

          if (is_diff){
              fault_machine_vals_[gate_id] = new_val;
              fault_group_id_[gate_id] = current_fault_group_id_;
          }
          if (fault_machine_vals_[master_dff_id] != evaluator_.GetDffMasterVal()){
                  fault_machine_vals_[master_dff_id] = evaluator_.GetDffMasterVal();
                  fault_group_id_[master_dff_id] = current_fault_group_id_;
          }
        }

        break ;
      }

      default:
        is_diff = UpdateFaultVal(new_val, gate_id);
    }
    return is_diff;
  }


  template<class LogicValue_T>
  int ProofsFaultSimulator<LogicValue_T>::RunFaultSimulation(Pattern& sp) {
	  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
		  report_func_flow_cnt_++;
		  LOG_INFO("[REPORT FUNCTION FLOW] ProofsFaultSimulator::RunFaultSimulation")
	  }
	  auto start_time = std::chrono::steady_clock::now();
	  int useful_bit = sp.GetPatternCycle(0).LastParallelBitIdx() == 0
        ? sizeof(BitLen_Type) * CHAR_BIT : sp.GetPatternCycle(0).LastParallelBitIdx();

//    int useful_bit = 1;
    gsim_.ResetDLatchs(LogicValue_T(0,0));
    gsim_.ResetNonScanDFFs(LogicValue_T(0,0));
    gsim_.InitTieVal(useful_bit);
//    gsim_.InitBefRun(useful_bit);

    int dt_count = 0;

    auto start = std::chrono::steady_clock::now();
    auto end = std::chrono::steady_clock::now();
    double good_time = 0;
    double fault_time = 0;

    for (int pc_id = 0; pc_id < sp.GetPattern().size(); pc_id++){
      auto& pattern_cycle = sp.GetPatternCycle(pc_id);

      if (pattern_cycle.GetPatternCycleType() == PatternCycleType::LOAD_UNLOAD_PCT){
        gsim_.LoadScanDFFs(pattern_cycle.GetInputVal());
      } else if (pattern_cycle.GetPatternCycleType() == PatternCycleType::CAPTURE_PCT){
        max_frame_ = pattern_cycle.GetSize();
        for (uint32_t frame_id = 0; frame_id < max_frame_; frame_id++){
          curr_frame_ = frame_id;
          measure_po_ =
              (pc_id == sp.GetPattern().size() - 1 && frame_id == 0);
          measure_ppo_ = (pc_id == sp.GetPattern().size() - 1 &&
                          frame_id == (max_frame_ - 1));

//          start = std::chrono::steady_clock::now();
          /// 备份状态节点的good machine, 防止当前帧的good machine将其覆盖
          CopyGoodMem();

          if (frame_id == 0){
            gsim_.ForcePIs(pattern_cycle.GetInputVal()[0]);
          } else {
            gsim_.PulseCaptureClock(pattern_cycle.GetInputVal()[frame_id]);
          }
          gsim_.EventDrivenSimulation();
          // run fault simulation
					dt_count += FaultSimulationOnCurrentFrame(useful_bit);
        }
      } else{
        LOG_ASSERT(false, "ERROR: Not Support Pattern Cycle Type");
      }
		}
//    LOG_INFO("pattern{} good time: {}; fault time: {}",
//             sp.GetPatternId() + 1,
//             fmt::format("{:.4f}s", good_time),
//             fmt::format("{:.4f}s", fault_time));
	  auto end_time = std::chrono::steady_clock::now();
		if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
			report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [PROOFS SIM] RunFaultSimulation cost time: {:.5f}s", cost_time.count())
	  }
    return dt_count;
  }

}


#endif  // ICTEST_PROOFSFAULTSIMULATION_H_BAK
