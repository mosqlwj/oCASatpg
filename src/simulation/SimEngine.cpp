// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#include "simulation/SimEngine.h"
namespace ictest {

SimEngine::SimEngine(PrimNetlist *pnlist, ictest::Option &sim_option)
    : gsim_(pnlist), fsim_(pnlist, sim_option, gsim_),
      proofs_gsim_(pnlist), proofs_fsim_(pnlist, proofs_gsim_),
      sim_option_(&sim_option), pnlist_(pnlist) {
  BuildSimData();
  gsim_.SetSimData(simData_);
//  proofs_gsim_.SetSimData(simData_);
  fsim_.SetSimData(simData_);
  gsim_.ScanChainAnalyse();
  total_pat_num_ = 0;
}
SimEngine::~SimEngine() { delete simData_; }
/**
 * @brief 执行逻辑仿真
 * @param patterns 需要仿真的输入向量集合
 */
void SimEngine::RunGoodSimulation(std::vector<Pattern> &patterns) {
  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
	  report_func_flow_cnt_++;
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::RunGoodSimulation")
  }
  sim_record_.clear();
  sim_record_.reserve(20);
  std::ofstream ofs;
  FUNC_TIME_REPORT_WITH_FILE_ICT
  int total_pat_nums = 0;
  auto start = std::chrono::steady_clock::now();
  gsim_.ResetGoodMachine();
  for (int i = 0; i < patterns.size(); ++i) {
    gsim_.GoodSimulation(patterns[i]);
    total_pat_nums += patterns[i].GetPatternCycle(0).LastParallelBitIdx();
  }
  auto end = std::chrono::steady_clock::now();
  auto cost_time = std::chrono::duration<double>(end - start);
  sim_record_.emplace_back("TopModuleName", pnlist_->GetTopModuleName());
  sim_record_.emplace_back("Circuit Type",
                           NetlistType2Name[pnlist_->GetNetlistType()]);
  sim_record_.emplace_back("PatternNums", std::to_string(total_pat_nums));
  auto gsim_key = "GSim time";
  sim_record_.emplace_back(gsim_key, std::to_string(cost_time.count()) + "s");
  sim_record_.emplace_back("GSim report at",
                           Timer::get_current_time_and_date());
  LOG_INFO("Good Simulation cost time: {:.4f}s", cost_time.count())
}

void SimEngine::RunProofsGoodSimulation(std::vector<Pattern> &patterns) {
  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
	  report_func_flow_cnt_++;
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::RunProofsGoodSimulation")
  }
  sim_record_.clear();
  sim_record_.reserve(20);
  FUNC_TIME_REPORT_WITH_FILE_ICT
  int total_pat_nums = 0;
  auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < patterns.size(); ++i) {
    proofs_gsim_.RunGoodSimulation(patterns[i]);
    total_pat_nums += patterns[i].GetPatternCycle(0).LastParallelBitIdx();
  }
  auto end = std::chrono::steady_clock::now();
  auto cost_time = std::chrono::duration<double>(end - start);
  sim_record_.emplace_back("TopModuleName", pnlist_->GetTopModuleName());
  sim_record_.emplace_back("Circuit Type",
                           NetlistType2Name[pnlist_->GetNetlistType()]);
  sim_record_.emplace_back("PatternNums", std::to_string(total_pat_nums));
  auto gsim_key = "GSim time";
  sim_record_.emplace_back(gsim_key, std::to_string(cost_time.count()) + "s");
  sim_record_.emplace_back("GSim report at",
                           Timer::get_current_time_and_date());
}

void SimEngine::ReportSAFaultStatistics(std::vector<SAF *> &saflist) {
  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
	  report_func_flow_cnt_++;
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::ReportSAFaultStatistics")
  }
  int detect = 0, ds = 0, di = 0, dt_chain_test = 0;
  int possible = 0, pt = 0, pu = 0;
  int atpg_untestable = 0, au = 0;
  int abort = 0, ab = 0, uc = 0, uo = 0;
  int untestable = 0, uu = 0, ti = 0, bl = 0, re = 0;

  for (auto fault : saflist) {
    switch (fault->GetSAFStatus()) {
      case SAFStatus::DS: {
        ds++;
        detect++;
      } break;
      case SAFStatus::DI: {
        di++;
        detect++;
      } break;
      case SAFStatus::DT_CHAIN_TEST: {
        dt_chain_test++;
        detect++;
      } break;
      case SAFStatus::PT: {
        pt++;
        possible++;
      } break;
      case SAFStatus::PU: {
        pu++;
        possible++;
      } break;
      case SAFStatus::AU: {
        au++;
        atpg_untestable++;
      } break;
      case SAFStatus::ATPG_ABORT: {
        ab++;
        abort++;
      } break;
      case SAFStatus::UC: {
        uc++;
        abort++;
      } break;
      case SAFStatus::UO: {
        uo++;
        abort++;
      } break;
      case SAFStatus::UU: {
        uu++;
        untestable++;
      } break;
      case SAFStatus::TI: {
        ti++;
        untestable++;
      } break;
      case SAFStatus::BL: {
        bl++;
        untestable++;
      } break;
      case SAFStatus::RE: {
        re++;
        untestable++;
      } break;
      default:
        LOG_INFO("unknown fault classification {}", (int)fault->GetSAFStatus())
        assert(false);
    }
  }
  LOG_INFO("")
  LOG_INFO("-----------------------------------------------")
  LOG_INFO("{:<30}{:^8}{:>8}", "fault class", "code", "#faults")
  LOG_INFO("{:<30}{:^8}{:>8}", "------------------------------", "----",
           "---------")
  LOG_INFO("{:<30}{:^8}{:>8}", "Detected", "DT", detect)
  LOG_INFO("{:<30}{:^8}{:>8}", "Possibly detected", "PT", pt)
  LOG_INFO("{:<30}{:^8}{:>8}", "Possibly undetected", "PU", pu)
  LOG_INFO("{:<30}{:^8}{:>8}", "Undetectable", "UD", untestable)
  LOG_INFO("{:<30}{:^8}{:>8}", "ATPG untestable", "AU", atpg_untestable)
  LOG_INFO("{:<30}{:^8}{:>8}", "Not detected", "AB", abort)
  LOG_INFO("-----------------------------------------------")

  int num_fault = (int)saflist.size();
  double fault_coverage = 1.0 * detect / num_fault * 100;
  double test_coverage = 1.0 * (detect + untestable) / num_fault * 100;

  LOG_INFO("{:<30}{:>16}", "total faults", num_fault)
  LOG_INFO("{:<30}{:>16}", "fault coverage",
           fmt::format("{:.3f}%", fault_coverage))
  LOG_INFO("-----------------------------------------------")
  LOG_INFO("")
}

void SimEngine::RunProofsSAFSimulation(std::vector<Pattern>& patterns,
                                         std::vector<SAF*>& saf_list, bool is_report) {
  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
	  report_func_flow_cnt_++;
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::RunProofsSAFSimulation")
  }
  sim_record_.clear();
  sim_record_.reserve(20);
  int dt_nums = 0;
  for (auto &fptr : saf_list) {
    if (fptr->GetSAFStatus() == SAFStatus::DI ||
        fptr->GetSAFStatus() == SAFStatus::DS) {
      dt_nums++;
    }
  }
  proofs_fsim_.InitFaultList(saf_list);

  int dt_count = 0;
  int total_pat_nums = 0;
  auto netlist_type = pnlist_->GetNetlistType();
  uint32_t epoch_flist_dt_count;

  auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < patterns.size(); ++i) {
    auto pattern_start = std::chrono::steady_clock::now();
    switch (netlist_type) {
      case NetlistType::COMB_CIRCUIT:
//        epoch_flist_dt_count = fsim_.BasicComPPFSim(patterns[i], saf_list);
        break;
      case NetlistType::PART_SCAN_CIRCUIT:
      case NetlistType::FULL_SCAN_CIRCUIT:
        epoch_flist_dt_count = proofs_fsim_.RunFaultSimulation(patterns[i]);
        break;
      case NetlistType::SEQU_CIRCUIT:
        LOG_ASSERT(false, "NOT SUPPORT SEQU_CIRCUIT")
        break;
      case NetlistType::UNKNOWN_CIRCUIT:
        epoch_flist_dt_count = proofs_fsim_.RunFaultSimulation(patterns[i]);
        break;
    }
    if (is_report) {
      auto pattern_end = std::chrono::steady_clock::now();
      auto pattern_cost =
              std::chrono::duration<double>(pattern_end - pattern_start).count();
      dt_count += epoch_flist_dt_count;
      int curr_pattern_nums =
              patterns[i].GetPatternCycle(0).LastParallelBitIdx();
      total_pat_nums += (curr_pattern_nums == 0 ? 1 : curr_pattern_nums);
      total_pat_num_ += (curr_pattern_nums == 0 ? 1 : curr_pattern_nums);
      auto coverage = (double)(dt_count + dt_nums) / saf_list.size();
      LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", total_pat_num_, epoch_flist_dt_count,
               fmt::format("{:.4f}%", coverage * 100), fmt::format("{:.4f}s", pattern_cost))
//      intermediate_fsim_record_.emplace_back("total_pat_nums", fmt::format("{}", total_pat_num_));
//      intermediate_fsim_record_.emplace_back("dt faults", fmt::format("{}", epoch_flist_dt_count));
//      intermediate_fsim_record_.emplace_back("coverage", fmt::format("{:.4f}%", coverage * 100));
//      intermediate_fsim_record_.emplace_back("cost time", fmt::format("{:.4f}s", pattern_cost));
    }
  }
  if (is_report) {
    auto end = std::chrono::steady_clock::now();
    auto cost_time = std::chrono::duration<double>(end - start);

    sim_record_.emplace_back("TopModuleName", pnlist_->GetTopModuleName());
    sim_record_.emplace_back("SimType",
                             NetlistType2Name[pnlist_->GetNetlistType()]);
    sim_record_.emplace_back("PatternNums", std::to_string(total_pat_nums));
    sim_record_.emplace_back("FSim cost time",
                             std::to_string(cost_time.count()) + "s");
    StatisticSAFList(saf_list);
    sim_record_.emplace_back("Total faults", std::to_string(saf_list.size()));
    uint64_t event_count = fsim_.GetEventsCount();
    sim_record_.emplace_back("Total events", std::to_string(event_count));
    sim_record_.emplace_back("FSim report at",
                             Timer::get_current_time_and_date());

    ReportSAFaultStatistics(saf_list);
    LOG_INFO("Proofs Fault Simulation cost time: {:.4f}s", cost_time.count())
  }
}


/**
 * @brief 故障仿真函数，支持组合电路，全扫描电路和单capture的部分扫描电路 。
 * @param patterns 需要仿真的输入向量集合
 * @param saf_list 待仿真的故障列表
 */
void SimEngine::RunSAFSimulation(std::vector<Pattern> &patterns,
                                 std::vector<SAF *> &saf_list) {
  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
	  report_func_flow_cnt_++;
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::RunSAFSimulation")
  }
  sim_record_.clear();
  sim_record_.reserve(20);
  int dt_nums = 0;

  for (auto &fptr : saf_list) {
    if (fptr->GetSAFStatus() == SAFStatus::DI ||
        fptr->GetSAFStatus() == SAFStatus::DS) {
      dt_nums++;
    }
  }
  int dt_count = 0;
  int total_pat_nums = 0;
  auto netlist_type = pnlist_->GetNetlistType();
  uint32_t epoch_flist_dt_count;
  LOG_INFO("{}...", "fault sim start")
  LOG_INFO("{:^15}{:^15}{:^15}{:^15}", "total_pat_nums", "detected", "coverage",
           "cost time")
  auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < patterns.size(); ++i) {
    auto pattern_start = std::chrono::steady_clock::now();
    switch (netlist_type) {
    case NetlistType::COMB_CIRCUIT:
      epoch_flist_dt_count = fsim_.BasicComPPFSim(patterns[i], saf_list);
      break;
    case NetlistType::PART_SCAN_CIRCUIT:
    case NetlistType::FULL_SCAN_CIRCUIT:
      epoch_flist_dt_count = fsim_.BasicScan(patterns[i], saf_list);
      break;
    case NetlistType::SEQU_CIRCUIT:
      LOG_ASSERT(false, "NOT SUPPORT SEQU_CIRCUIT")
      break;
    case NetlistType::UNKNOWN_CIRCUIT:
      LOG_ASSERT(false, "NOT SUPPORT UNKNOWN TYPE CIRCUIT")
      break;
    }
    auto pattern_end = std::chrono::steady_clock::now();
    auto pattern_cost =
        std::chrono::duration<double>(pattern_end - pattern_start).count();
    dt_count += epoch_flist_dt_count;
    int curr_pattern_nums = patterns[i].GetPatternCycle(0).LastParallelBitIdx();
    total_pat_nums += (curr_pattern_nums == 0 ? 1 : curr_pattern_nums);
    auto coverage = (double)(dt_count + dt_nums) / saf_list.size();
    LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", total_pat_nums,
             epoch_flist_dt_count, fmt::format("{:.4f}%", coverage * 100),
             fmt::format("{:.4f}s", pattern_cost))
  }

  auto end = std::chrono::steady_clock::now();
  auto cost_time = std::chrono::duration<double>(end - start);

  sim_record_.emplace_back("TopModuleName", pnlist_->GetTopModuleName());
  sim_record_.emplace_back("SimType",
                           NetlistType2Name[pnlist_->GetNetlistType()]);
  sim_record_.emplace_back("PatternNums", std::to_string(total_pat_nums));
  sim_record_.emplace_back("FSim time (new netlist)",
                           std::to_string(cost_time.count()) + "s");
  StatisticSAFList(saf_list);
  sim_record_.emplace_back("Total faults", std::to_string(saf_list.size()));
  uint64_t event_count = fsim_.GetEventsCount();
  sim_record_.emplace_back("Total events", std::to_string(event_count));
  sim_record_.emplace_back("FSim report at",
                           Timer::get_current_time_and_date());
}

double SimEngine::RunSAFSimulation(std::vector<Pattern> &patterns,
                                 std::vector<SAF *> &saf_list, bool is_report,
                                 std::vector<SAF *> *total_saf_list, bool run_ffr_sim) {
  if (report_func_flow_ && report_func_flow_cnt_ < report_func_flow_max_cnt_) {
	  report_func_flow_cnt_++;
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::RunSAFSimulation")
  }
  sim_record_.clear();
  sim_record_.reserve(20);
  int dt_nums = 0;

  if (!total_saf_list) {
    for (auto &fptr : saf_list) {
      if (fptr->GetSAFStatus() == SAFStatus::DI ||
          fptr->GetSAFStatus() == SAFStatus::DS) {
        dt_nums++;
      }
    }
  } else {
    for (auto &fptr : *total_saf_list) {
      if (fptr->GetSAFStatus() == SAFStatus::DI ||
          fptr->GetSAFStatus() == SAFStatus::DS) {
        dt_nums++;
      }
    }
  }

  std::atomic<int> dt_count = 0;
  int total_pat_nums = 0;
  auto netlist_type = pnlist_->GetNetlistType();
  std::atomic<uint32_t> epoch_flist_dt_count;
  double coverage=0;
  auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < patterns.size(); ++i) {
//    for (int i = patterns.size() - 1; i >= 0; --i) {

    epoch_flist_dt_count = 0;
    auto pattern_start = std::chrono::steady_clock::now();
    switch (netlist_type) {
    case NetlistType::COMB_CIRCUIT:
      epoch_flist_dt_count = fsim_.BasicComPPFSim(patterns[i], saf_list);
      break;
    case NetlistType::PART_SCAN_CIRCUIT:
    case NetlistType::FULL_SCAN_CIRCUIT:
      if (run_ffr_sim) {
        epoch_flist_dt_count = fsim_.SimFaultFFR(patterns[i], saf_list);
      } else {
        gsim_.GoodSimulation(patterns[i]);
        if (m_sim_threads_ == 1) {
          epoch_flist_dt_count = fsim_.BasicScan(patterns[i], saf_list);
        } else {
#pragma omp parallel for default(none) shared(dt_count, epoch_flist_dt_count, saf_list, patterns, i) schedule(dynamic, 10)
        for (int j = 0; j < saf_list.size(); j++) {
#ifdef OPEN_MP_SIM
          auto t_id = omp_get_thread_num();
#else
          auto t_id=0;
#endif
          epoch_flist_dt_count += single_point_sim_pools_[t_id].get()->BasicScanOneFault(patterns[i], saf_list[j]);
          }
        }
      }
      break;
    case NetlistType::SEQU_CIRCUIT:
      LOG_ASSERT(false, "NOT SUPPORT SEQU_CIRCUIT")
      break;
    case NetlistType::UNKNOWN_CIRCUIT:
      LOG_ASSERT(false, "NOT SUPPORT UNKNOWN TYPE CIRCUIT")
      break;
    }
    if (is_report) {
      auto pattern_end = std::chrono::steady_clock::now();
      auto pattern_cost =
          std::chrono::duration<double>(pattern_end - pattern_start).count();
      dt_count += epoch_flist_dt_count;
      int curr_pattern_nums =
          patterns[i].GetPatternCycle(0).LastParallelBitIdx();
      total_pat_nums += (curr_pattern_nums == 0 ? 1 : curr_pattern_nums);
      total_pat_num_ += (curr_pattern_nums == 0 ? 1 : curr_pattern_nums);
      coverage = (double)(dt_count + dt_nums) / (total_saf_list ? (*total_saf_list).size() : saf_list.size());
      LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", total_pat_num_, epoch_flist_dt_count,
               fmt::format("{:.4f}%", coverage * 100), fmt::format("{:.4f}s", pattern_cost))
    }
  }
  if (is_report && !total_saf_list) {
    auto end = std::chrono::steady_clock::now();
    auto cost_time = std::chrono::duration<double>(end - start);

    sim_record_.emplace_back("TopModuleName", pnlist_->GetTopModuleName());
    sim_record_.emplace_back("SimType",
                             NetlistType2Name[pnlist_->GetNetlistType()]);
    sim_record_.emplace_back("PatternNums", std::to_string(total_pat_nums));
    sim_record_.emplace_back("FSim cost time",
                             std::to_string(cost_time.count()) + "s");
    StatisticSAFList(saf_list);
    sim_record_.emplace_back("Total faults", std::to_string(saf_list.size()));
    uint64_t event_count = fsim_.GetEventsCount();
    sim_record_.emplace_back("Total events", std::to_string(event_count));
    sim_record_.emplace_back("FSim report at",
                             Timer::get_current_time_and_date());

    ReportSAFaultStatistics(saf_list);
    LOG_INFO("Fault Simulation cost time: {:.4f}s", cost_time.count())
  }
  return coverage;
}


std::vector<int> SimEngine::RunPatternCompaction(std::vector<Pattern> &patterns,
                                 std::vector<SAF *> &saf_list) {
  if (report_func_flow_) {
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::RunPatternCompaction")
  }
  int dt_nums = 0;
  for (auto &fptr : saf_list) {
    if (fptr->GetSAFStatus() == SAFStatus::DI ||
        fptr->GetSAFStatus() == SAFStatus::DS) {
      dt_nums++;
    }
  }

  auto start = std::chrono::steady_clock::now();
  auto netlist_type = pnlist_->GetNetlistType();
  std::atomic<uint32_t> epoch_flist_dt_count;

  std::vector<int> pattern2del;
  for (int i = patterns.size() - 1; i >= 0; --i) {
	  auto start_time = std::chrono::steady_clock::now();
    epoch_flist_dt_count = 0;
    auto pattern_start = std::chrono::steady_clock::now();
    switch (netlist_type) {
      case NetlistType::COMB_CIRCUIT:
        epoch_flist_dt_count = fsim_.BasicComPPFSim(patterns[i], saf_list);
        break;
      case NetlistType::PART_SCAN_CIRCUIT:
      case NetlistType::FULL_SCAN_CIRCUIT:
        gsim_.GoodSimulation(patterns[i]);
        fsim_.SetReportOption(debug_mode_, report_detail_time_, report_mem_usage_, report_func_flow_);
        epoch_flist_dt_count = fsim_.BasicScan(patterns[i], saf_list);
        if (epoch_flist_dt_count == 0) {
          pattern2del.emplace_back(i);
        }
        break;
      case NetlistType::SEQU_CIRCUIT:
        LOG_ASSERT(false, "NOT SUPPORT SEQU_CIRCUIT")
        break;
      case NetlistType::UNKNOWN_CIRCUIT:
        LOG_ASSERT(false, "NOT SUPPORT UNKNOWN TYPE CIRCUIT")
        break;
    }
	  auto end_time = std::chrono::steady_clock::now();
	  if (report_detail_time_ && report_detail_time_cnt_ < report_detail_time_max_cnt_) {
		  report_detail_time_cnt_++;
		  auto cost_time = std::chrono::duration<double>(end_time - start_time);
		  LOG_INFO("[REPORT DETAIL RUNTIME] [FAULT SIM] Basic Sim pattern {}, cost time: {:.5f}s", i, cost_time.count())
	  }
  }
  auto end = std::chrono::steady_clock::now();
  auto cost_time = std::chrono::duration<double>(end - start);
  LOG_INFO("compacted pattern cnt: {},"
           " total pattern cnt: {}, rate: {:.4f}%, cost_time: {:.4f}s",
           pattern2del.size(), patterns.size(), (double )pattern2del.size()/patterns.size() * 100, cost_time.count())
  return pattern2del;
}

/**
 * @brief 初始化仿真所需要的数据
 */
void SimEngine::BuildSimData() {
  if (report_func_flow_) {
    LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::BuildSimData")
  }
  simData_ = new SimData;
  SimData &simdata = *simData_;
  val64_t logic_0 = val64_t(0, ~0);
  //  print(logic_0)
  auto &scan_chains = pnlist_->ScanChains();
  auto &netlist = pnlist_->GetPrimNetlist();
  simdata.chain_nums_ = pnlist_->ScanChains().size();
  simdata.si_so_port_.resize(simdata.chain_nums_);
  // init clk 2 pi idx
  for (int i = 0; i < pnlist_->GetPIGates().size(); ++i) {
    for (auto &clk : pnlist_->GetClkGates()) {
      if (clk->GetGId() == pnlist_->GetPIGates()[i]->GetGId()) {
        simdata.clk_to_pi_id_.emplace_back(clk->GetGId(), i);
      }
    }
  }
  for (int sc_id = 0; sc_id < pnlist_->ScanChains().size(); ++sc_id) {
    int lenth = scan_chains[sc_id]->ScanChainDFFs().size();
    simdata.max_chain_lenth_ = std::max(lenth, simdata.max_chain_lenth_);
  }

  for (int sc_id = 0; sc_id < pnlist_->ScanChains().size(); ++sc_id) {
    int si_id = scan_chains[sc_id]->GetScanInGate()->GetGId();
    int so_id = scan_chains[sc_id]->GetScanOutGate()->GetGId();
    simdata.SetChainSi(sc_id, si_id);
    simdata.SetChainSo(sc_id, so_id);
  }
  val64_t init_val;
  for (auto &tm_pair : pnlist_->GetTM2Values()) {
    Gate &gptr = *netlist[tm_pair.first];
    if (tm_pair.second == LogicValue::LOGIC_0) {
      init_val = logic_0;
    } else if (tm_pair.second == LogicValue::LOGIC_1) {
      init_val = ~logic_0;
    }
    simdata.AddTmSigs(tm_pair.first, init_val);
  }
  for (auto &se_pair : pnlist_->GetSE2Values()) {
    Gate &gptr = *netlist[se_pair.first];
    if (se_pair.second == LogicValue::LOGIC_0) {
      init_val = logic_0;
    } else if (se_pair.second == LogicValue::LOGIC_1) {
      init_val = ~logic_0;
    }
    simdata.AddSESigs(se_pair.first, init_val);
  }
  for (auto &clk_pair : pnlist_->GetClkOffState()) {
    Gate &gptr = *netlist[clk_pair.first];
    if (clk_pair.second == LogicValue::LOGIC_0) {
      init_val = logic_0;
    } else if (clk_pair.second == LogicValue::LOGIC_1) {
      init_val = ~logic_0;
    } else {
      LOG_ASSERT(false, "clk has X off state")
    }
    // todo specify master clock in drc
    // temp for find master clk
    if(pnlist_->GetMasterClkGates().count(&gptr)){
      simdata.AddShiftPulseClks(clk_pair.first, init_val);
    }else{
      simdata.set_reset_sigs_.emplace_back(clk_pair.first, init_val);
    }
  }

  for (auto &tie : pnlist_->GetTieGates()) {
    Gate &gptr = *tie;
    if (gptr.GetGType() == GType::G_TIE0) {
      init_val = logic_0;
    } else if (gptr.GetGType() == GType::G_TIE1) {
      init_val = ~logic_0;
    } else if (gptr.GetGType() == GType::G_TIEX) {
      init_val = val64_t(0, 0);
    } else {
      LOG_ASSERT(false, "Not support Tie Gate Type")
    }
    simdata.tie_sigs_.emplace_back(gptr.GetGId(), init_val);
  }
}

//void SimEngine::BuildFastSimulation() {
////        delete sim_netlist_;
////        delete fast_gsim_;
////        delete fast_fsim_;
////        delete_branch_=false;
//  sim_netlist_ = new ictest::SimNetlist(pnlist_);
//  fast_gsim_proofs_ = new ictest::ProofGoodSimulator<ictest::val64_t>(sim_netlist_);
//  fast_fsim_proofs_ = new ictest::ProofsFaultSimulaotr<ictest::val64_t>(sim_netlist_, *fast_gsim_proofs);
//
//  GetPropertyFromOldNetlist();
//}
//
//void SimEngine::RunSAFSimulationForProofs(std::vector<Pattern> &patterns,
//                                          std::vector<SAF *> &saf_list) {
//  sim_record_.clear();
//  sim_record_.reserve(20);
//  int dt_nums = 0;
//
//  for (auto &fptr : saf_list) {
//    if (fptr->GetSAFStatus() == FMStatus::DI ||
//        fptr->GetSAFStatus() == FMStatus::DD) {
//      dt_nums++;
//    }
//  }
//  if (fast_fsim_proofs_ != nullptr) {
//    fast_fsim_proofs_->InitFaultList(saf_list);
//  }
//  int dt_count = 0;
//  int total_pat_nums = 0;
//  auto netlist_type = pnlist_->GetNetlistType();
//  int epoch_flist_dt_count;
//  LOG_INFO("{}...", "fault sim start")
//  LOG_INFO("{:^15}{:^15}{:^15}{:^15}", "total_pat_nums", "detected", "coverage",
//           "cost time")
//  auto start = std::chrono::steady_clock::now();
//  for (int i = 0; i < patterns.size(); ++i) {
//    auto pattern_start = std::chrono::steady_clock::now();
//    switch (netlist_type) {
//      case NetlistType::COMB_CIRCUIT:
////                    epoch_flist_dt_count = fsim_.BasicComPPFSim(patterns[i], saf_list);
//        break;
//      case NetlistType::PART_SCAN_CIRCUIT:
//      case NetlistType::FULL_SCAN_CIRCUIT:
//
//                    if (fast_fsim_proofs != nullptr) {
//                        epoch_flist_dt_count = fast_fsim_proofs_->RunFaultSimulation(patterns[i]);
//                    } else {
//                        epoch_flist_dt_count = fsim_.BasicScan(patterns[i], saf_list);
//                    }
//        break;
//      case NetlistType::SEQU_CIRCUIT:
//        LOG_ASSERT(false, "NOT SUPPORT SEQU_CIRCUIT")
//        break;
//      case NetlistType::UNKNOWN_CIRCUIT:
//        epoch_flist_dt_count = fast_fsim_proofs_l->RunFaultSimulation(patterns[i]);
//
////                    LOG_ASSERT(false, "NOT SUPPORT UNKNOWN TYPE CIRCUIT")
//        break;
//    }
//    auto pattern_end = std::chrono::steady_clock::now();
//    auto pattern_cost =
//            std::chrono::duration<double>(pattern_end - pattern_start).count();
//    dt_count += epoch_flist_dt_count;
////            int curr_pattern_nums = patterns[i].cycles[0].();
////            total_pat_nums += (curr_pattern_nums == 0 ? 1 : curr_pattern_nums);
////            auto coverage = (double) (dt_count + dt_nums) / saf_list.size();
////
////            LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", total_pat_nums,
////                     epoch_flist_dt_count, fmt::format("{:.4f}%", coverage * 100),
////                     fmt::format("{:.4f}s", pattern_cost))
//  }
//
//  auto end = std::chrono::steady_clock::now();
//  auto cost_time = std::chrono::duration<double>(end - start);
//
//  sim_record_.emplace_back("TopModuleName", pnlist_->GetTopModuleName());
//  sim_record_.emplace_back("SimType",
//                           NetlistType2Name[pnlist_->GetNetlistType()]);
//  sim_record_.emplace_back("PatternNums", std::to_string(total_pat_nums));
//  sim_record_.emplace_back("FSim cost time",
//                           std::to_string(cost_time.count()) + "s");
//  StatisticSAFList(saf_list);
//  sim_record_.emplace_back("Total faults", std::to_string(saf_list.size()));
//  //  uint64_t event_count = fast_fsim_ == nullptr ? fsim_.GetEventsCount()
//  //                                               : fast_fsim_->GetEventsCount();
//  uint64_t event_count = fast_fsim_proofs->GetEventsCount();
//  sim_record_.emplace_back("Total events", std::to_string(event_count));
//  sim_record_.emplace_back("FSim report at",
//                           Timer::get_current_time_and_date());
//}

  void SimEngine::SetSimThread(int thread_nums) {
    if (report_func_flow_) {
      LOG_INFO("[REPORT FUNCTION FLOW] SimEngine::SetSimThread")
    }
    if (thread_nums <= 0) {
      LOG_ERROR("thread nums must greater than 0")
      return;
    } else {
#ifdef OPEN_MP_SIM
      try {
        omp_set_num_threads(thread_nums);
      } catch (...) {
        LOG_ERROR("Not support {} thread fault simulation", thread_nums)
        return;
      }
      m_sim_threads_ = thread_nums;
#else
      m_sim_threads_=1;
#endif
      for (uint32_t curr_size = single_point_sim_pools_.size(); curr_size < thread_nums; ++curr_size) {
        single_point_sim_pools_.emplace_back(std::make_unique<SAFSimulator>(pnlist_, *sim_option_, gsim_));
        single_point_sim_pools_.back()->SetSimData(simData_);
      }
    }
  }

} // namespace ictest