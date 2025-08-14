// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "netlist/PrimNetlist.h"
#include <fstream>
#include <map>
#include <queue>
#include <sstream>
#include <string>
#include "common/Define.h"
#include "util/Log.h"
#include "netlist/CycleAnalysis.h"
#include "common/Option.h"

namespace ictest {

void PrimNetlist::ClearPrimNetlist() {
  for (auto& gate : prim_netlist_) {
    if (gate != nullptr) {
      delete gate;
      gate = nullptr;
    }
  }
  prim_netlist_.clear();
  gate_status_.clear();
  pi_gates_.clear();
  po_gates_.clear();
  ppi_gates_.clear();
  ppo_gates_.clear();
  tie_gates_.clear();
  stem_gates_.clear();
  dlat_gates_.clear();
  dff_gates_.clear();
  non_scan_dffs_.clear();
  clk_gates_.clear();
  scan_enable_gates_.clear();
  test_mode_gates_.clear();
  constraint_gates_.clear();
  level_prim_netlist_.clear();
  scan_chains_.clear();

  net2names_.clear();
  pin2names_.clear();
  pin2branch_.clear();
  netname2pipogptr_.clear();
  clk_off_state_.clear();
  se2values_.clear();
  tm2values_.clear();
  ct2values_.clear();
}

void PrimNetlist::InitPrimNetlist() {
  top_module_name_ = "";
  num_gates_ = 0;
  num_pis_ = 0;
  num_pos_ = 0;
  max_level_ = 0;
}

void PrimNetlist::ResizePrimNetlist() {
  prim_netlist_.resize(--num_gates_);
  prim_netlist_.shrink_to_fit();
}

bool PrimNetlist::ReadPrimVY(const std::string& vy_file) {
  std::ifstream fin(vy_file);
  if (!fin.is_open()) {
    LOG_ERROR("ERROR:cannot open primitive vy file:" + vy_file);
    return false;
  }
  std::stringstream is(vy_file);
  std::string tmp;
  std::vector<std::string> tmp_vec;
  while (getline(is, tmp, '/'))
    ;
  //  int pos_ = tmp.find('_');
  // todo write topmodule name in vy
  size_t pos_ = tmp.find_last_of('_');
  LOG_ASSERT(pos_ < tmp.size(), "find top module name err ")
  top_module_name_ = tmp.substr(0, pos_);
  //  LOG_INFO("gaojun top_module_name_ : " + top_module_name_);

  std::vector<std::string> vstr;
  std::string line;
  while (fin.good()) {
    getline(fin, line);
    vstr.push_back(line);
  }
  // current gate's output net id
  int gate_idx = 0;
  Gate* gate = nullptr;

  // initial pi, inout, po
  num_gates_ = stoi(vstr[0]);
  prim_netlist_.resize(3 * num_gates_);
  num_pis_ = stoi(vstr[1]);
  num_pos_ = stoi(vstr[5]);
  std::istringstream pi_str(vstr[2]), po_str(vstr[6]);
  while (pi_str >> gate_idx) {
    //    gate = new Gate(gate_idx, GType::G_PI, "");
    gate = new Gate(GType::G_PI, "");
    gate->SetGId(gate_idx);
    prim_netlist_[gate_idx] = gate;
    pi_gates_.push_back(gate);
  }
  while (po_str >> gate_idx) {
    // po gate's logic id and name is defined in the following code
    if (prim_netlist_[gate_idx] != nullptr) {
      po_gates_.push_back(prim_netlist_[gate_idx]);
    } else {
      gate = new Gate(GType::G_UNKNOWN, "");
      gate->SetGId(gate_idx);
      prim_netlist_[gate_idx] = gate;
      po_gates_.push_back(gate);
    }
  }

  std::string str;
  int count_flag = 0;
  // initial other logic gates
  for (int i = 7; i < vstr.size(); i++) {
    std::vector<std::string> vtmp;
    std::istringstream ifline(vstr[i]);
    while (ifline >> str) {
      vtmp.push_back(str);
    }
//    std::cout<<vtmp[0]<<std::endl;
    if (vtmp.size() > 0 && vtmp.size() == 2) {
      int id = stoi(vtmp[0]);
      if (-1 == id) {
//        return false;
        count_flag++;
      }
      if (1 == count_flag) {
        int net_id = id;
        net2names_[net_id] = vtmp[1];
      } else if (2 == count_flag) {
        int pin_id = id;
        pin2names_[pin_id] = vtmp[1];
      }
//      std::cout<<name<<std::endl;
    }
    else if (vtmp.size() > 2) {

      int logic_id = stoi(vtmp[0]);
      std::string name = vtmp[1];

      gate_idx = stoi(vtmp[3]);
      int succ_pin_id = stoi(vtmp[4]);
      int num_inout = stoi(vtmp[5]);
      int num_in = stoi(vtmp[6]);
//      std::cout<<name<< 122 <<std::endl;
      int index = 6;
      // po gate
      if (prim_netlist_[gate_idx] != nullptr) {
        Gate* po = prim_netlist_[gate_idx];
        po->SetGType(static_cast<GType>(logic_id));
        if (po->GetGType() == GType::G_DFF) {
          dff_gates_.push_back(po);
        } else if (po->GetGType() == GType::G_DLAT) {
          dlat_gates_.emplace_back(po);
        }
        po->SetInstName(name);
        po->SuccPinId().push_back(succ_pin_id);

        for (size_t j = 0; j < num_in; j++) {
          int pred_net_id = stoi(vtmp[++index]);
          int pred_pin_id = stoi(vtmp[++index]);
          po->AddToPredNetId(pred_net_id);
          po->PredPinId().push_back(pred_pin_id);
        }

      } else {
        // other gate
        // gate = new Gate(logic_id, name);
        gate = new Gate(static_cast<GType>(logic_id), name);
        gate->SetGId(gate_idx);
        gate->SuccPinId().push_back(succ_pin_id);

        for (size_t j = 0; j < num_in; j++) {
          int pred_net_id = stoi(vtmp[++index]);
          int pred_pin_id = stoi(vtmp[++index]);
          gate->AddToPredNetId(pred_net_id);
          gate->PredPinId().push_back(pred_pin_id);
        }

        if (gate->GetGType() == GType::G_DFF) {
          dff_gates_.push_back(gate);
        }
        if (gate->GetGType() == GType::G_DLAT) {
          dlat_gates_.push_back(gate);
        }
        prim_netlist_[gate_idx] = gate;
      }
    }

  }
  // set pi name
  for (int i = 0; i < pi_gates_.size(); i++) {
    Gate* gptr = pi_gates_[i];
    LOG_ASSERT(gptr, "gate is nullptr");
    int pi_idx = gptr->GetGId();
    gptr->SetInstName(net2names_[pi_idx]);
    netname2pipogptr_[gptr->GetInstName()] = gptr;
  }
  fin.close();
  return true;
}

void PrimNetlist::ConnectPrimNetlist() {
  std::vector<bool> visited(num_gates_, false);
  std::map<int, bool> ste_in;
  bool supply0_flag = false, supply1_flag = false, supplyX_flag = false;

  for (int i = 0; i < num_pos_; i++) {
    Gate* gate = po_gates_[i];
    LOG_ASSERT(gate, "gate is nullptr");
    std::queue<Gate*> gate_que;
    if (!visited[gate->GetGId()]) {
      gate_que.push(gate);
      visited[gate->GetGId()] = true;
    }

    while (!gate_que.empty()) {
      Gate* tmp = gate_que.front();
      gate_que.pop();
      std::vector<int>& pred = tmp->PredNetId();
      if (tmp->GetGType() == GType::G_DLAT) {
        //        LOG_INFO(tmp->GetInstName());
        //        LOG_INFO(pred.size());
      }
      for (int j = 0; j < pred.size(); j++) {
        // processing supply0 & supply1
        if (net2names_[pred[j]] == "supply0" && !supply0_flag) {
          Gate* supply0_gate = new Gate(GType::G_TIE0, "supply0");
          supply0_gate->SetGId(pred[j]);
          //          supply0_gate->SetValue(LOGIC_0);  // atpg value
          prim_netlist_[pred[j]] = supply0_gate;
          tie_gates_.push_back(supply0_gate);
          // SetGlobalGate(supply0_gate->GetId());
          // SetSpecialGate(supply0_gate->GetGId(), SUPPLY_GATE);  // no use
          supply0_flag = true;
        }
        if (net2names_[pred[j]] == "supply1" && !supply1_flag) {
          Gate* supply1_gate = new Gate(GType::G_TIE1, "supply1");
          supply1_gate->SetGId(pred[j]);
          // supply1_gate->SetValue(LOGIC_1);  // atpg value
          prim_netlist_[pred[j]] = supply1_gate;
          tie_gates_.push_back(supply1_gate);
          // SetGlobalGate(supply1_gate->GetId());
          // SetSpecialGate(supply1_gate->GetGId(), SUPPLY_GATE);  // no use
          supply1_flag = true;
        }
        if (net2names_[pred[j]] == "supplyX" && !supplyX_flag) {
          Gate* supplyX_gate = new Gate(GType::G_TIEX, "supplyX");
          supplyX_gate->SetGId(pred[j]);
          //          supplyX_gate->SetValue(LOGIC_x);  // atpg value
          prim_netlist_[pred[j]] = supplyX_gate;
          tie_gates_.push_back(supplyX_gate);
          // SetGlobalGate(supply1_gate->GetId());
          // SetSpecialGate(supplyX_gate->GetGId(), SUPPLY_GATE);  // no use
          supplyX_flag = true;
        }
        // connection fanin & fanouts
        Gate* fanin = prim_netlist_[pred[j]];
        tmp->AddToFaninGates(fanin);
        fanin->AddToFanoutGates(tmp);
        if (!visited[fanin->GetGId()]) {
          gate_que.push(fanin);
          visited[fanin->GetGId()] = true;
        }
      }
    }
  }
  tie_gates_.clear();
  for (auto &gptr: prim_netlist_) {
    if (gptr) {
      auto logic_type=gptr->GetGType();
      if(logic_type==GType::G_TIE0 || logic_type==GType::G_TIE1 || logic_type==GType::G_TIEX || logic_type==GType::G_TIEZ){
        tie_gates_.emplace_back(gptr);
      }
    }
  }
}

void PrimNetlist::AddPOGates() {
  Gate* gptr = nullptr;
  for (int i = 0; i < po_gates_.size(); i++) {
    gptr = po_gates_[i];
    LOG_ASSERT(gptr, "gate is nullptr");
    num_gates_ += 1;
    int id = num_gates_ - 2;
    int po_idx = gptr->GetGId();
    Gate* po = new Gate(GType::G_PO, net2names_[po_idx]);
    po->SetGId(id);
    prim_netlist_[id] = po;
    gptr->AddToFanoutGates(po);
    po->AddToFaninGates(gptr);
    po->AddToPredNetId(gptr->GetGId());
    //    po->AddToPredNetId().push_back(gptr->GetGId());
    po_gates_[i] = po;
    netname2pipogptr_[po->GetInstName()] = po->FaninGates()[0];
  }
}

void PrimNetlist::AddBranchGates() {
  Gate* stem = nullptr;
  Gate* branch = nullptr;
  Gate* new_gate = nullptr;
  stem_gates_.clear();
  for (int i = 0; i < num_gates_; i++) {
    Gate* stem = prim_netlist_[i];
    if (stem != nullptr) {
      if (stem->FanoutSize() > 1) {
        stem_gates_.push_back(stem);
      }
    }
  }
  for (int m = 0; m < stem_gates_.size(); m++) {
    stem = stem_gates_[m];
    LOG_ASSERT(stem, "gate is nullptr");
    for (int i = 0; i < stem->FanoutSize(); i++) {
      branch = stem->FanoutGates()[i];
      num_gates_ += 1;
      int id = num_gates_ - 2;
      new_gate = new Gate(GType::G_BRH, "STEM_" + std::to_string(id));
      new_gate->SetGId(id);
      prim_netlist_[id] = new_gate;
      new_gate->AddToFaninGates(stem);
      new_gate->AddToFanoutGates(branch);
      new_gate->AddToPredNetId(stem->GetGId());
      stem->FanoutGates()[i] = new_gate;

      for (int j = 0; j < branch->FaninSize(); j++) {
        Gate* cur_fanin = branch->FaninGates()[j];
        if (cur_fanin->GetGId() == stem->GetGId()) {
          branch->PredNetId()[j] = new_gate->GetGId();
          branch->FaninGates()[j] = new_gate;
          branch->PredNetId()[j] = new_gate->GetGId();

          if (branch->PredPinId().size() > 0)
            //            new_gate->AddSuccPin(branch->g_pred_pin_id_[j]);
            new_gate->SuccPinId().push_back(branch->PredPinId()[j]);
          break;
        }
      }
    }
  }
}

void PrimNetlist::Levelize() {
  if (report_levelize_) {
    LOG_INFO("{:-^55}", "Start netlist levelize")
  }
  auto start = std::chrono::steady_clock::now();
  SetDPI();
  SetLevelPrimNetlist();
  SetDPO();
  if (report_levelize_)
  {
    int max_width = 0;
    for (int i = 0; i <= max_level_; i++) {
      if (level_prim_netlist_[i].size() > max_width) {
        max_width = level_prim_netlist_[i].size();
      }
    }
    LOG_INFO("Max DPI Level: {}, Max DPI Width: {}", max_level_, max_width)
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<double>(end - start);
    LOG_INFO("RunTime  : {}", fmt::format("{:.5f} s", duration.count()))
    LOG_INFO("[REPORT MEM USAGE] [NETLIST LEVELIZE] mem usage {}", MemUtil::GetMemUsage())
    LOG_INFO("{:-^55}", "Levelize end")
  }
}
///@todo need detected feed back combine loop
void PrimNetlist::SetDPI() {
	if (levelize_r_opt.report_func_flow_ && report_levelize_ &&
		levelize_r_opt.report_func_flow_cnt_ < levelize_r_opt.report_func_flow_max_cnt_) {
		levelize_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::SetDPI")
	}
	auto start_time = std::chrono::steady_clock::now();

	// topo sort
  std::queue<Gate*> gq;
  std::vector<int> fanin_count(num_gates_, 0);
  std::vector<uint8_t> visited(num_gates_, 0);

  for (auto& pi_gate : pi_gates_) {
    gq.push(pi_gate);
    visited[pi_gate->GetGId()] = 1;
  }
  for (auto& tie_gate : tie_gates_) {
    gq.push(tie_gate);
    visited[tie_gate->GetGId()] = 1;
  }
  for (auto& dff_gate : dff_gates_) {
    gq.push(dff_gate);
    visited[dff_gate->GetGId()] = 1;
  }
  gq.push(nullptr);  // next level sign
  int curr_level = 0;
  while (!gq.empty()) {
    Gate* gptr = gq.front();
    gq.pop();
		if (levelize_r_opt.debug_mode_ && report_levelize_ &&
		levelize_r_opt.report_debug_mode_cnt_ < levelize_r_opt.report_debug_mode_max_cnt_) {
			levelize_r_opt.report_debug_mode_cnt_++;
			LOG_DEBUG("[DEBUG MODE] [NETLIST LEVELIZE] gptr is null(means next level): {}", gptr == nullptr)
		}
    if (gptr == nullptr) {
      if (!gq.empty()) {
        curr_level++;
        gq.push(nullptr);
      }
      continue;
    }
		if (levelize_r_opt.debug_mode_ && report_levelize_ &&
		levelize_r_opt.report_debug_mode_cnt_ < levelize_r_opt.report_debug_mode_max_cnt_) {
			levelize_r_opt.report_debug_mode_cnt_++;
			LOG_DEBUG("[DEBUG MODE] [NETLIST LEVELIZE] gid: {}, gtype: {}, curr_level: {}", gptr->GetGId(),
								GType2Name[gptr->GetGType()], curr_level)
		}
    gptr->SetDPI(curr_level);
    for (auto out : gptr->FanoutGates()) {
      if (visited[out->GetGId()]) {
        continue;
      }
      fanin_count[out->GetGId()]++;
      if (fanin_count[out->GetGId()] == out->FaninSize()) {
        gq.push(out);
        visited[out->GetGId()] = 1;
      }
    }
  }
  max_level_ = curr_level + 1;
  for(auto dff:dff_gates_){
    assert(dff->GetDPI()==0);
  }
  for(auto gptr:prim_netlist_){
    if(gptr){
      if(gptr->GetGType()==GType::G_DFF){
        assert(gptr->GetDPI()==0);
      }
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (levelize_r_opt.report_detail_time_ && report_levelize_ &&
		levelize_r_opt.report_detail_time_cnt_ < levelize_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [NETLIST LEVELIZE] PrimNetlist::SetDPI cost time: {:.5f}s", cost_time.count())
	}
}

void PrimNetlist::SetDPO() {
	if (levelize_r_opt.report_func_flow_ && report_levelize_ &&
		levelize_r_opt.report_func_flow_cnt_ < levelize_r_opt.report_func_flow_max_cnt_) {
		levelize_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::SetDPO")
	}
	auto start_time = std::chrono::steady_clock::now();
	// from po to pi
  Gate* gptr = nullptr;
  int depth = 0;

  for (int i = 0; i < po_gates_.size(); i++) {
    gptr = po_gates_[i];
    LOG_ASSERT(gptr, "gptr is nullptr");
    gptr->SetDPO(0);
  }
  // TODO: support non-scan-cell dff
  // if dff is non scan cell, maybe the dff pin Q can not propagate to po
  // the DFF is unused the dff's input gate also unused
  for (auto dff : dff_gates_) {
    for (auto fanin : dff->FaninGates()) {
      fanin->SetDPO(0);
    }
  }

  for (int i = max_level_; i >= 0; i--) {
    for (int j = 0; j < level_prim_netlist_[i].size(); j++) {
      gptr = level_prim_netlist_[i][j];
      LOG_ASSERT(gptr, "gptr is nullptr");
      if (gptr->FanoutSize() == 0) {
        continue;
      }
      int count = 0;
      int fanout_count = 0;
      depth = INT_MAX;
      for (auto fanout : gptr->FanoutGates()) {
        if (fanout->GetGType() != GType::G_DFF) {
          fanout_count++;
          if (fanout->GetDPI() >= 0) {
            count++;
            depth = std::min(depth, fanout->GetDPO());
          }
        }
      }
      if (fanout_count == 0) {
        depth = 0;
      } else {
        if (count > 0) {
          depth += 1;
        } else {
          depth = -1;
        }
      }
      gptr->SetDPO(depth);
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (levelize_r_opt.report_detail_time_ && report_levelize_ &&
		levelize_r_opt.report_detail_time_cnt_ < levelize_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [NETLIST LEVELIZE] PrimNetlist::SetDPO cost time: {:.5f}s", cost_time.count())
	}
}

void PrimNetlist::SetLevelPrimNetlist() {
	if (levelize_r_opt.report_func_flow_ && report_levelize_ &&
		levelize_r_opt.report_func_flow_cnt_ < levelize_r_opt.report_func_flow_max_cnt_) {
		levelize_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::SetLevelPrimNetlist")
	}
	auto start_time = std::chrono::steady_clock::now();

	// initialize _levels
  level_prim_netlist_.resize(max_level_ + 1);
  for (int i = 0; i < num_gates_; i++) {
    Gate* gptr = prim_netlist_[i];
    if (gptr != nullptr && gptr->GetDPI() >= 0) {
      level_prim_netlist_[gptr->GetDPI()].push_back(gptr);
    }
  }
	auto end_time = std::chrono::steady_clock::now();
	if (levelize_r_opt.report_detail_time_ && report_levelize_ &&
					levelize_r_opt.report_detail_time_cnt_ < levelize_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [NETLIST LEVELIZE] PrimNetlist::SetLevelPrimNetlist cost time: {:.5f}s", cost_time.count())
	}
}

void PrimNetlist::AddPin2BranchGates() {
  pin2branch_.resize(pin2names_.size());
  for (int i = 0; i < stem_gates_.size(); ++i) {
    Gate* tmp_gate = stem_gates_[i];
    for (int j = 0; j < tmp_gate->FanoutSize(); ++j) {
      Gate* branch_gate = tmp_gate->FanoutGates()[j];
      if (branch_gate->SuccPinId().size() == 1) {
        int pin_id=branch_gate->SuccPinId()[0];
        pin2branch_[pin_id] = branch_gate;
      }
    }
  }
}

// todo
bool PrimNetlist::CheckPrimNetlistValidation() {
  bool exist_warning = false;

  for (auto& gate : pi_gates_) {
    if (gate == nullptr) {
      LOG_ASSERT(gate, "ERROR: exist nullptr in pi gate");
    }
  }
  for (auto& gate : po_gates_) {
    if (gate == nullptr) {
      LOG_ASSERT(gate, "ERROR: exist nullptr in po gate");
    }
  }
  for(int gate_id=0;gate_id<prim_netlist_.size();++gate_id){
    auto& gate=prim_netlist_[gate_id];
        if (gate == nullptr) {
          auto new_gate = new Gate(GType::G_TIEX, "virtual_tiex_" + std::to_string(gate_id));
          new_gate->SetGId(gate_id);
          prim_netlist_[gate_id] = new_gate;
          LOG_DEBUG("[DEBUG MODE] [BUILD NETLIST] debug: exist non instance node in primitive netlist,set it to tiex")
    }
  }

  return exist_warning;
}

void PrimNetlist::ReportPI() {
  // 输入pi数量
  LOG_INFO("{:^55}", "## Report PI ##")
  LOG_INFO("{:^20}:     {:<}", "PI Nums", pi_gates_.size());
}

void PrimNetlist::ReportPO() {
  // 输出po数量
  LOG_INFO("{:^55}", "## Report PO ##")
  LOG_INFO("{:^20}:     {:<}", "PO Nums", po_gates_.size());
}

void PrimNetlist::ReportCLK() {
  LOG_INFO("{:^55}", "## Report CLK ##")
  // 打印时钟信号的id，名称和offstate值
  for (auto clk : clk_gates_) {
    auto clk_id = clk->GetGId();
    auto clk_name = clk->GetInstName();
    auto clk_offstate = clk_off_state_[clk_id];
    // 将offstate值从枚举类转换为数值
    int offstate = 0;
    if (clk_offstate == LogicValue::LOGIC_0) {
      offstate = 0;
    } else if (clk_offstate == LogicValue::LOGIC_1) {
      offstate = 1;
    }
    LOG_INFO("{:^20}:     {:<}", "CLK ID", clk_id);
    LOG_INFO("{:^20}:     {:<}", "CLK Name", clk_name);
    LOG_INFO("{:^20}:     {:<}", "CLK Offstate", offstate);
  }
}

void PrimNetlist::ReportScanChain() {
  LOG_INFO("{:^55}", "## Report ScanChain ##");
  LOG_INFO("{:^20}:     {:<}", "Netlist Type", NetlistType2Str());
  LOG_INFO("{:^20}:     {:<}", "Chain Nums", scan_chains_.size());
  for (auto sc : scan_chains_) {
    auto chain_name = sc->GetChainName();
    auto chain_len = sc->GetChainLength();
    auto si_name = sc->GetScanInGate()->GetInstName();
    auto so_name = sc->GetScanOutGate()->GetInstName();
    LOG_INFO("{:^20}:     {:<}", "Chain Name", chain_name);
    LOG_INFO("{:^20}:     {:<}", "Chain Length", chain_len);
    LOG_INFO("{:^20}:     {:<}", "SI Name", si_name);
    LOG_INFO("{:^20}:     {:<}", "SO Name", so_name);
  }
}

void PrimNetlist::ReportNetlist() {
  LOG_INFO("{:^55}", "## Report Netlist ##");
  LOG_INFO("{:^20}:     {:<}", "Top Module", top_module_name_);
  //  LOG_INFO("{:^20}:     {:<}", "Netlist Type", NetlistType2Str());
  LOG_INFO("{:^20}:     {:<}", "Gate Nums", num_gates_);
  LOG_INFO("{:^20}:     {:<}", "PI Nums", num_pis_);
  LOG_INFO("{:^20}:     {:<}", "PO Nums", num_pos_);
  LOG_INFO("{:^20}:     {:<}", "Tie Nums", tie_gates_.size());
  LOG_INFO("{:^20}:     {:<.3f}%", "Tie Percent", (double)tie_gates_.size()/num_gates_*100);
  LOG_INFO("{:^20}:     {:<}", "Latch Nums", dlat_gates_.size());
  LOG_INFO("{:^20}:     {:<.3f}%", "Latch Percent", (double)dlat_gates_.size()/num_gates_*100);
  LOG_INFO("{:^20}:     {:<}", "All DFF Nums", dff_gates_.size());
  LOG_INFO("{:^20}:     {:<.3f}%", "All DFF Percent", (double)dff_gates_.size()/num_gates_*100);
  std::unordered_map<std::string, int> gate_type_nums;
  for (auto &gptr: GetPrimNetlist()) {
		gate_type_nums[GType2Name[gptr->GetGType()]]++;
  }
  for (const auto& iter: gate_type_nums) {
  	if (iter.second <= 0) {
  		continue;
  	}
		LOG_INFO("{:^20}:     {:<}", fmt::format("{} Nums", iter.first), iter.second);
		LOG_INFO("{:^20}:     {:<.3f}%", fmt::format("{} Percent", iter.first), (double)iter.second/num_gates_*100);
  }
  //  LOG_INFO("{:^20}:     {:<}", "Scan Chain nums", scan_chains_.size());
  //  LOG_INFO("{:^20}:     {:<}", "Non-Scan DFF nums", non_scan_dffs_.size());
  LOG_INFO("{:^20}:     {:<}", "Max DPI Level", max_level_);
}

// output Gate status to file_path for comparison
void PrimNetlist::DumpPrimNetlist(const std::string& file_path) {
  std::ofstream ofs(file_path, std::ios::out);
  ofs << "Netlist "
         "Data============================================================"
      << std::endl;
  ofs << "\tTop module:   " << top_module_name_ << std::endl;
  ofs << "\tNetlist type: " << NetlistType2Str() << std::endl;
  ofs << "\tGate nums:    " << num_gates_ << std::endl;
  ofs << "\tMax level:    " << max_level_ << std::endl;
  int max_width = 0;
  GetMaxWidthNums(max_width);
  ofs << "\tMax width:    " << max_width << std::endl;
  ofs << "\tPI nums:      " << num_pis_ << std::endl;
  ofs << "\tPO nums:      " << num_pos_ << std::endl;
  ofs << "\tPPI nums:     " << ppi_gates_.size() << std::endl;
  ofs << "\tPPO nums:     " << ppo_gates_.size() << std::endl;
  ofs << "\tTie nums:     " << tie_gates_.size() << std::endl;
  ofs << "\tLatch nums:   " << dlat_gates_.size() << std::endl;
  ofs << "\tDFF nums:     " << dff_gates_.size() << std::endl;
  ofs << "\tNon Scan DFF nums:" << non_scan_dffs_.size() << std::endl;
  ofs << "\tScan Chain nums:  " << scan_chains_.size() << std::endl;

  ofs << "\tRising edge DFF:  " << has_rising_edge_dffs_ << std::endl;
  ofs << "\tFalling edge DFF: " << has_falling_edge_dffs_ << std::endl;
  ofs << "====================================================================="
         "==="
      << std::endl;

  ofs << "" << std::endl;
  ofs << "Detailed "
         "Data==========================================================="
      << std::endl;

  for (int i = 0; i < GetPrimNetlist().size() && GetPrimNetlist()[i] != nullptr;
       ++i) {
    Gate* gate = GetPrimNetlist()[i];
    LOG_ASSERT(gate, "gate is nullptr");
    ofs << "GateId:\t" << gate->GetGId() << " " << std::endl;
    ofs << "\tLogicType:\t" << (int)gate->GetGType() << " " << std::endl;
    ofs << "\tName:\t" << gate->GetInstName() << " " << std::endl;
    ofs << "\tDpi:\t" << gate->GetDPI() << " " << std::endl;
    ofs << "\tDpo:\t" << gate->GetDPO() << " " << std::endl;
    ofs << "\tis cell border\t" << gate->IsCellBorder() << " " << std::endl;
    ofs << "\tis fb loop\t" << gate->IsFBLoop() << " " << std::endl;
    ofs << "\tdff master id\t" << gate->GetDffMasterId() << " " << std::endl;

    int output_size = gate->FanoutSize();
    ofs << "\toutput_size:\t" << output_size << " " << std::endl;
    ofs << "\t\toutput:\t\t";
    for (int i = 0; i < output_size; i++) {
      ofs << gate->FanoutGates()[i]->GetGId() << " ";
    }
    ofs << std::endl;
    int input_size = gate->FaninSize();
    ofs << "\tinput_size:\t" << input_size << " " << std::endl;
    ofs << "\t\tinput:\t\t";
    for (int i = 0; i < input_size; i++) {
      ofs << gate->FaninGates()[i]->GetGId() << " ";
    }
    ofs << std::endl;
    ofs << "-------------------------------------------------------------------"
           "-----"
        << std::endl;
  }

  ofs << std::endl;

  ofs.close();
}

std::string PrimNetlist::NetlistType2Str() {
  switch (netlist_type_) {
    case NetlistType::COMB_CIRCUIT:
      return "Comb Circuit";
    case NetlistType::FULL_SCAN_CIRCUIT:
      return "Full Scan Circuit";
    case NetlistType::PART_SCAN_CIRCUIT:
      return "Partial Scan Circuit";
    case NetlistType::SEQU_CIRCUIT:
      return "Seq Circuit";
    default:
      return "Unknown Circuit";
  }
}

void PrimNetlist::GetMaxWidthNums(int& max_width) {
  max_width = 0;
  for (int i = 0; i <= max_level_; i++) {
    int width_num = level_prim_netlist_[i].size();
    if (width_num > max_width) {
      max_width = width_num;
    }
  }
}

void PrimNetlist::GetMaxFaninNums(int& max_fanin_nums) {
  num_gates_--;

  max_fanin_nums = 0;
  for (int i = 0; i < num_gates_; i++) {
    Gate& gptr = *prim_netlist_[i];
    int fanin_nums = gptr.FaninSize();
    if (fanin_nums > max_fanin_nums) {
      max_fanin_nums = fanin_nums;
    }
  }
}

void PrimNetlist::GetBufferNums(int& total_buffer, int& buffer_cas) {
  total_buffer = 0;
  buffer_cas = 0;
  for (int i = 0; i < num_gates_; i++) {
    Gate& gptr = *prim_netlist_[i];
    if (gptr.GetGType() == GType::G_BUF) {
      total_buffer++;
      if (gptr.FaninSize() > 0 && gptr.FanoutSize() > 0) {
        //        int fanin_id = gptr.GetFaninId(0);
        int fanin_id = gptr.FaninGates()[0]->GetGId();
        //        int fanout_id = gptr.GetFanoutId(0);
        int fanout_id = gptr.FanoutGates()[0]->GetGId();

        Gate& fanin = *prim_netlist_[fanin_id];
        Gate& fanout = *prim_netlist_[fanout_id];
        if (fanin.GetGType() != GType::G_BUF &&
            fanout.GetGType() == GType::G_BUF) {
          buffer_cas++;
        }
      }
    }
  }
}

void PrimNetlist::GetInverterNums(int& total_inv, int& inv_cas) {
  total_inv = 0;
  inv_cas = 0;
  for (int i = 0; i < num_gates_; i++) {
    Gate& gptr = *prim_netlist_[i];
    if (gptr.GetGType() == GType::G_NOT) {
      total_inv++;
      if (gptr.FanoutSize() > 0) {
        int fanout_id = gptr.FanoutGates()[0]->GetGId();
        Gate& fanout = *prim_netlist_[fanout_id];
        if (fanout.GetGType() != GType::G_NOT) {
          inv_cas++;
        }
      }
    }
  }
}

void PrimNetlist::GetStemNums(int& stem_nums) {
  stem_nums = 0;
  for (int i = 0; i < num_gates_; i++) {
    Gate& gptr = *prim_netlist_[i];
    if (gptr.GetGType() == GType::G_BRH) {
      stem_nums++;
    }
  }
}


void PrimNetlist::AnalyseNetlistType() {
  if (GetDFFGates().size() == 0) {
    SetNetlistType(NetlistType::COMB_CIRCUIT);
  } else if (GetNonScanDFFGates().size() == 0 && ScanChains().size() > 0) {
    SetNetlistType(NetlistType::FULL_SCAN_CIRCUIT);
  } else if (GetNonScanDFFGates().size() > 0 && ScanChains().size() > 0) {
    SetNetlistType(NetlistType::PART_SCAN_CIRCUIT);
  } else if (GetNonScanDFFGates().size() > 0 && ScanChains().size() == 0) {
    SetNetlistType(NetlistType::SEQU_CIRCUIT);
  } else {
    SetNetlistType(NetlistType::UNKNOWN_CIRCUIT);
  }
}

std::vector<std::vector<int32_t>> PrimNetlist::AnalyseCombFeedbackLoop() {
	if (clc_r_opt.report_func_flow_ && clc_r_opt.report_func_flow_cnt_ < clc_r_opt.report_func_flow_max_cnt_) {
		clc_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::AnalyseCombFeedbackLoop")
	}
	auto start_time = std::chrono::steady_clock::now();

	// todo rewrite this func with out rebuild netlist
  int32_t super_source = num_gates_ + 1;
  int32_t scc_node_nums = num_gates_ + 2;
	if (clc_r_opt.report_func_flow_ && clc_r_opt.report_func_flow_cnt_ < clc_r_opt.report_func_flow_max_cnt_) {
		clc_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] CycleAnalysis")
	}
  CycleAnalysis scc = CycleAnalysis(scc_node_nums);
	auto end_time = std::chrono::steady_clock::now();
	if (clc_r_opt.report_detail_time_ && clc_r_opt.report_detail_time_cnt_ < clc_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [COMB LOOP CHECK] CycleAnalysis cost time: {:.5f}s", cost_time.count())
	}

	start_time = std::chrono::steady_clock::now();
  // bulid node
  for (const auto &gptr: GetPrimNetlist()) {
    if (gptr == nullptr) {
      continue;
    }
		if (clc_r_opt.debug_mode_ && clc_r_opt.report_debug_mode_cnt_ < clc_r_opt.report_debug_mode_max_cnt_) {
			clc_r_opt.report_debug_mode_cnt_++;
			LOG_DEBUG("[DEBUG MODE] [COMB LOOP CHECK] PrimNetlist::AnalyseCombFeedbackLoop build node gate: {}, gid: {}, type: {}", gptr->GetInstName(),
								gptr->GetGId(), GType2Name[gptr->GetGType()])
		}
    for (const auto &out: gptr->FanoutGates()) {
      if (out->GetGType() == GType::G_DFF) {
        //        if (out->FaninGates()[3] != gptr) {
        //          scc.Connect(gptr->GetGId(), out->GetGId());
        //        }
        continue;
      } else {
        scc.Connect(gptr->GetGId(), out->GetGId());
				if (clc_r_opt.debug_mode_ && clc_r_opt.report_debug_mode_cnt_ < clc_r_opt.report_debug_mode_max_cnt_) {
					clc_r_opt.report_debug_mode_cnt_++;
					LOG_DEBUG("[DEBUG MODE] [COMB LOOP CHECK] connect gate: {}, out: {}", gptr->GetInstName(), out->GetInstName())
				}
      }
    }
  }
	end_time = std::chrono::steady_clock::now();
	if (clc_r_opt.report_detail_time_ && clc_r_opt.report_detail_time_cnt_ < clc_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [COMB LOOP CHECK] Build node cost time: {:.5f}s", cost_time.count())
	}

  for (const auto &pi: GetPIGates()) {
    scc.Connect(super_source, pi->GetGId());
		if (clc_r_opt.debug_mode_ && clc_r_opt.report_debug_mode_cnt_ < clc_r_opt.report_debug_mode_max_cnt_) {
			clc_r_opt.report_debug_mode_cnt_++;
			LOG_DEBUG("[DEBUG MODE] [COMB LOOP CHECK] connect super_source: num_gates_ + 1, out: {}", pi->GetInstName())
		}
  }
  for (const auto &tie: GetTieGates()) {
    scc.Connect(super_source, tie->GetGId());
		if (clc_r_opt.debug_mode_ && clc_r_opt.report_debug_mode_cnt_ < clc_r_opt.report_debug_mode_max_cnt_) {
			clc_r_opt.report_debug_mode_cnt_++;
			LOG_DEBUG("[DEBUG MODE] [COMB LOOP CHECK] connect super_source: num_gates_ + 1, out: {}", tie->GetInstName())
		}
  }

	if (clc_r_opt.report_func_flow_ && clc_r_opt.report_func_flow_cnt_ < clc_r_opt.report_func_flow_max_cnt_) {
		clc_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] TarjanNRE")
	}
	start_time = std::chrono::steady_clock::now();
  scc.TarjanNRE(super_source);
	end_time = std::chrono::steady_clock::now();
	if (clc_r_opt.report_detail_time_ && clc_r_opt.report_detail_time_cnt_ < clc_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [COMB LOOP CHECK] TarjanNRE cost time: {:.5f}s", cost_time.count())
	}
  if (!scc.scc_ids_.empty()) {
    LOG_ERROR("Find scc nums : {}", scc.scc_ids_.size())
    for (auto &s: scc.scc_ids_) {
      LOG_ERROR("New scc : ")
      for (auto &gate: s) {
        if (GetPrimNetlist()[gate]->GetGType() == GType::G_BRH) {
          continue;
        }
        LOG_ERROR(GetPrimNetlist()[gate]->GetInstName())
      }
    }
  }
//      scc.FindAllSimpleCycle(this);
//      auto cycles=scc.GetAllSimpleCycles();
//        if (!cycles.empty()) {
//            LOG_ERROR("Find comb feed back loop nums : {}", cycles.size())
//            for (auto &cycle: cycles) {
//                LOG_ERROR("New feed back loop : {}",cycle.size())
//                for (auto &gate: cycle) {
////                    if (GetPrimNetlist()[gate]->GetGType() == GType::G_BRH) {
////                        continue;
////                    }
//                    LOG_ERROR("{} {}",GetPrimNetlist()[gate]->GetInstName(),gate)
//                }
//            }
//        }

  return std::move(scc.scc_ids_);
}

void PrimNetlist::MarkClkCone() {
  in_clk_cone_.assign(num_gates_, false);
  std::stack<Gate*> stk;
  for (const auto &clk : clk_off_state_) {
    stk.emplace(GetPrimNetlist()[clk.first]);
    in_clk_cone_[clk.first] = true;
  }
  while (!stk.empty()) {
    Gate* gate = stk.top();
    stk.pop();
    for (const auto &fanout_gptr : gate->FanoutGates()) {
      auto &fanout = GetPrimNetlist()[fanout_gptr->GetGId()];
      if (fanout->GetGType() == GType::G_DFF ||
          fanout->GetGType() == GType::G_DLAT) {
        continue;
      }
      if (!in_clk_cone_[fanout_gptr->GetGId()]) {
        in_clk_cone_[fanout_gptr->GetGId()] = true;
        stk.push(fanout_gptr);
      }
    }
  }
}

void PrimNetlist::SetSeqElement() {
  if (in_clk_cone_.empty()) {
    MarkClkCone();
  }
  is_seq_element_.assign(num_gates_, false);
  for (const auto &dlatch : GetDLATGates()) {
    if (dlatch->FaninSize() != 4) {
      continue;
    }
    if (in_clk_cone_[dlatch->FaninGates()[0]->GetGId()] ||
        in_clk_cone_[dlatch->FaninGates()[1]->GetGId()] ||
        in_clk_cone_[dlatch->FaninGates()[2]->GetGId()]) {
      is_seq_element_[dlatch->GetGId()] = true;
    }
  }
}

void PrimNetlist::SimulateSCOAP() {
	if (scoap_r_opt.report_func_flow_ && scoap_r_opt.report_func_flow_cnt_ < scoap_r_opt.report_func_flow_max_cnt_) {
		scoap_r_opt.report_func_flow_cnt_++;
		LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::SimulateSCOAP")
	}
	auto start_time = std::chrono::steady_clock::now();
	if (is_seq_element_.empty()) {
    SetSeqElement();
  }
  scoap_.assign(GetPrimNetlist().size(),
                std::vector<int>(3, INT_MAX));

  for (auto pi_gptr : GetPIGates()) {
    scoap_[pi_gptr->GetGId()][0] = 1;
    scoap_[pi_gptr->GetGId()][1] = 1;
  }
  for (const auto& chain : scan_chains_) {
    for (auto sc_gptr : chain->ScanChainDFFs()) {
      scoap_[sc_gptr->GetGId()][0] = 1;
      scoap_[sc_gptr->GetGId()][1] = 1;
    }
  }
  // ATPG Constraint
  for (auto tm_iter : tm2values_) {
    assert(GetPrimNetlist()[tm_iter.first]->GetGType() == GType::G_PI);
    auto tm_value = tm_iter.second;
    if (tm_value == LogicValue::LOGIC_0) {
      scoap_[tm_iter.first][0] = 0;
      scoap_[tm_iter.first][1] = 100000;
    } else if (tm_value == LogicValue::LOGIC_1) {
      scoap_[tm_iter.first][0] = 100000;
      scoap_[tm_iter.first][1] = 0;
    }
  }
  /// @note donot need consider constraint value in circuit. scoap imply
  for (auto ct_tier : ct2values_) {
    assert(GetPrimNetlist()[ct_tier.first]->GetGType() == GType::G_PI);
    auto ct_value = ct_tier.second;
    if (ct_value == ConstraintValue::CT_0) {
      scoap_[ct_tier.first][0] = 0;
      scoap_[ct_tier.first][1] = 100000;
    } else if (ct_value == ConstraintValue::CT_1) {
      scoap_[ct_tier.first][0] = 100000;
      scoap_[ct_tier.first][1] = 0;
    } else if (ct_value == ConstraintValue::CT_X) {
      scoap_[ct_tier.first][0] = 100000;
      scoap_[ct_tier.first][1] = 100000;
    }
  }

  auto get_next_scoap = [](int num) -> int {
    if (num != INT_MAX) {
      return num + 1;
    }
    return INT_MAX;
  };

  for (const auto &level: level_prim_netlist_) {
    for (const auto &gate: level) {
			if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
				scoap_r_opt.report_debug_mode_cnt_++;
				for (int fanin_idx = 0; fanin_idx < gate->FaninSize(); fanin_idx++) {
					LOG_DEBUG("[DEBUG MODE] [SCOAP] fanin idx: {}, gid: {}, gtype: {}, scoap[0]: {}, scoap[1]: {}",
										gate->FaninGates()[fanin_idx]->GetInstName(), gate->FaninGates()[fanin_idx]->GetGId(),
										GType2Name[gate->FaninGates()[fanin_idx]->GetGType()],
										scoap_[gate->FaninGates()[fanin_idx]->GetGId()][0],
										scoap_[gate->FaninGates()[fanin_idx]->GetGId()][1])
				}
			}
      switch (gate->GetGType()) {
        case GType::G_PI:
          break;
        case GType::G_PO:
        case GType::G_BUF:
        case GType::G_NOT:
        case GType::G_BRH:
        case GType::G_ABUF: {
          auto fanin_c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
          auto fanin_c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];

          if (gate->GetGType() == GType::G_NOT) {
            std::swap(fanin_c0, fanin_c1);
          }
          scoap_[gate->GetGId()][0] = get_next_scoap(fanin_c0);
          scoap_[gate->GetGId()][1] = get_next_scoap(fanin_c1);
        } break;
        case GType::G_AND:
        case GType::G_NAND: {
          auto c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
          auto c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];

          for (int i = 1; i < gate->FaninSize(); i++) {
            auto fanin_c0 = scoap_[gate->FaninGates()[i]->GetGId()][0];
            auto fanin_c1 = scoap_[gate->FaninGates()[i]->GetGId()][1];

            if (fanin_c0 < c0) {
              c0 = fanin_c0;
            }
            c1 += fanin_c1;
          }

          if (gate->GetGType() == GType::G_NAND) {
            std::swap(c0, c1);
          }
          scoap_[gate->GetGId()][0] = get_next_scoap(c0);
          scoap_[gate->GetGId()][1] = get_next_scoap(c1);
        } break;
        case GType::G_OR:
        case GType::G_NOR: {
          auto c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
          auto c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];

          for (int i = 1; i < gate->FaninSize(); i++) {
            auto fanin_c0 = scoap_[gate->FaninGates()[i]->GetGId()][0];
            auto fanin_c1 = scoap_[gate->FaninGates()[i]->GetGId()][1];

            c0 += fanin_c0;
            if (fanin_c1 < c1) {
              c1 = fanin_c1;
            }
          }

          if (gate->GetGType() == GType::G_NOR) {
            std::swap(c0, c1);
          }
          scoap_[gate->GetGId()][0] = get_next_scoap(c0);
          scoap_[gate->GetGId()][1] = get_next_scoap(c1);
        } break;
        case GType::G_XOR:
        case GType::G_XNOR: {
          int c0 = INT_MAX;
          int c1 = INT_MAX;

          for (int comb = 0; comb < std::pow(2, gate->FaninSize()); comb++) {
            int mark = 1, c = 0;
            bool parity = false;
            for (int i = 0; i < gate->FaninSize(); i++) {
              auto fanin_c0 = scoap_[gate->FaninGates()[i]->GetGId()][0];
              auto fanin_c1 = scoap_[gate->FaninGates()[i]->GetGId()][1];

              if (comb & mark) {
                c += fanin_c1;
                parity = !parity;
              } else {
                c += fanin_c0;
              }
              mark <<= 1;
            }

            if (parity) {
              c1 = std::min(c1, c);
            } else {
              c0 = std::min(c0, c);
            }
          }

          if (gate->GetGType() == GType::G_XNOR) {
            std::swap(c0, c1);
          }
          scoap_[gate->GetGId()][0] = get_next_scoap(c0);
          scoap_[gate->GetGId()][1] = get_next_scoap(c1);
        } break;
        case GType::G_MUX: {
          int se_c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
          int se_c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];
          int in0_c0 = scoap_[gate->FaninGates()[1]->GetGId()][0];
          int in0_c1 = scoap_[gate->FaninGates()[1]->GetGId()][1];
          int in1_c0 = scoap_[gate->FaninGates()[2]->GetGId()][0];
          int in1_c1 = scoap_[gate->FaninGates()[2]->GetGId()][1];
          auto c0 = std::min(in1_c0, se_c0) + std::min(in0_c0, se_c1);
          auto c1 = std::min(in0_c1 + se_c0, in1_c1 + se_c1);
          scoap_[gate->GetGId()][0] = get_next_scoap(c0);
          scoap_[gate->GetGId()][1] = get_next_scoap(c1);
        }
        case GType::G_DFF: {
          if (std::find(non_scan_dffs_.begin(), non_scan_dffs_.end(), gate) != non_scan_dffs_.end()) {
            scoap_[gate->GetGId()][0] = 100000;
            scoap_[gate->GetGId()][1] = 100000;
          }
        } break;
        case GType::G_DLAT: {
          if (!is_seq_element_[gate->GetGId()]) {
            int set_c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
            int set_c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];
            int rst_c0 = scoap_[gate->FaninGates()[1]->GetGId()][0];
            int rst_c1 = scoap_[gate->FaninGates()[1]->GetGId()][1];
            int en_c0 = scoap_[gate->FaninGates()[2]->GetGId()][0];
            int en_c1 = scoap_[gate->FaninGates()[2]->GetGId()][1];
            int data_c0 = scoap_[gate->FaninGates()[3]->GetGId()][0];
            int data_c1 = scoap_[gate->FaninGates()[3]->GetGId()][1];

            auto c0 = std::min(en_c1 + data_c0 + rst_c0 + set_c0,
                               rst_c1 + set_c0 + en_c0);
            auto c1 = std::min(en_c1 + data_c1 + rst_c0 + set_c0,
                               rst_c0 + set_c1 + en_c0);
            scoap_[gate->GetGId()][0] = get_next_scoap(c0);
            scoap_[gate->GetGId()][1] = get_next_scoap(c1);
          } else {
            scoap_[gate->GetGId()][0] = 100000;
            scoap_[gate->GetGId()][1] = 100000;
          }
        } break;
        case GType::G_TIEX: {
          scoap_[gate->GetGId()][0] = 100000;
          scoap_[gate->GetGId()][1] = 100000;
        } break;
        case GType::G_TIE0: {
          scoap_[gate->GetGId()][0] = 0;
          scoap_[gate->GetGId()][1] = 100000;
        } break;
        case GType::G_TIE1: {
          scoap_[gate->GetGId()][0] = 100000;
          scoap_[gate->GetGId()][1] = 0;
        } break;
        default:
          LOG_ASSERT(false, "Unidentified primitive.")
      }
			if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
				scoap_r_opt.report_debug_mode_cnt_++;
				LOG_DEBUG("[DEBUG MODE] [SCOAP] SimulateSCOAP gate: {}, gid: {}, type: {}, scoap[0]: {}, scoap[1]: {}",
									gate->GetInstName(), gate->GetGId(), GType2Name[gate->GetGType()],
									scoap_[gate->GetGId()][0], scoap_[gate->GetGId()][1])
			}
    }
  }

	auto end_time = std::chrono::steady_clock::now();
	if (scoap_r_opt.report_detail_time_ && scoap_r_opt.report_detail_time_cnt_ < scoap_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [SCOAP] Finish calculating PrimNetlist::SimulateSCOAP control point cost time: {:.5f}s", cost_time.count())
	}
	start_time = std::chrono::steady_clock::now();

  for (auto po_gptr : GetPOGates()) {
    scoap_[po_gptr->GetGId()][2] = 1;
  }
  for (const auto& chain : scan_chains_) {
    for (auto dff_gptr : chain->ScanChainDFFs()) {
      for (auto fanin_gptr : GetPrimNetlist()[dff_gptr->GetGId()]->FaninGates()) {
        scoap_[fanin_gptr->GetGId()][2] = 1;
      }
    }
  }

  for (int level = level_prim_netlist_.size() - 1; level >= 0;
       level--) {
    for (const auto& gate : level_prim_netlist_[level]) {
			if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
				scoap_r_opt.report_debug_mode_cnt_++;
				LOG_DEBUG("[DEBUG MODE] [SCOAP] SimulateSCOAP gate: {}, gid: {}, type: {}, scoap[2]: {}",
									gate->GetInstName(), gate->GetGId(), GType2Name[gate->GetGType()],
									scoap_[gate->GetGId()][2])
			}
      switch (gate->GetGType()) {
        case GType::G_PI:
        case GType::G_TIEX:
        case GType::G_TIE0:
        case GType::G_TIE1:
          break;
        case GType::G_PO:
        case GType::G_BUF:
        case GType::G_NOT:
        case GType::G_BRH:
        case GType::G_ABUF: {
          scoap_[gate->FaninGates()[0]->GetGId()][2] = std::min(
                  get_next_scoap(scoap_[gate->GetGId()][2]), scoap_[gate->FaninGates()[0]->GetGId()][2]);
        } break;
        case GType::G_AND:
        case GType::G_NAND: {
          int sum_ctrl = 0;
          for (int i = 0; i < gate->FaninSize(); i++) {
            auto fanin_id = gate->FaninGates()[i]->GetGId();
            sum_ctrl += scoap_[fanin_id][1];
          }

          for (int i = 0; i < gate->FaninSize(); i++) {
            auto fanin_id = gate->FaninGates()[i]->GetGId();
            auto fanin_c1 = scoap_[fanin_id][1];
            scoap_[fanin_id][2] =
                    std::min(get_next_scoap(scoap_[gate->GetGId()][2] + sum_ctrl - fanin_c1),
                             scoap_[fanin_id][2]);
          }
        } break;
        case GType::G_OR:
        case GType::G_NOR: {
          int sum_ctrl = 0;
          for (int i = 0; i < gate->FaninSize(); i++) {
            auto fanin_id = gate->FaninGates()[i]->GetGId();
            auto fanin_c0 = scoap_[fanin_id][0];
            sum_ctrl += fanin_c0;
          }

          for (int i = 0; i < gate->FaninSize(); i++) {
            auto fanin_id = gate->FaninGates()[i]->GetGId();
            auto fanin_c0 = scoap_[fanin_id][0];
            scoap_[fanin_id][2] =
                    std::min(get_next_scoap(scoap_[gate->GetGId()][2] + sum_ctrl - fanin_c0),
                             scoap_[fanin_id][2]);
          }
        } break;
        case GType::G_XOR:
        case GType::G_XNOR: {
          std::vector<int> min_ctrl(gate->FaninSize(), INT_MAX);
          int sum_ctrl = 0;
          for (int i = 0; i < gate->FaninSize(); i++) {
            auto fanin_id = gate->FaninGates()[i]->GetGId();
            auto fanin_c0 = scoap_[fanin_id][0];
            auto fanin_c1 = scoap_[fanin_id][1];
            min_ctrl[i] = std::min(fanin_c0, fanin_c1);
            sum_ctrl += min_ctrl[i];
          }

          for (int i = 0; i < gate->FaninSize(); i++) {
            auto fanin_id = gate->FaninGates()[i]->GetGId();
            auto fanin_c0 = scoap_[fanin_id][0];
            auto fanin_c1 = scoap_[fanin_id][1];
            scoap_[fanin_id][2] =
                    std::min(get_next_scoap(scoap_[gate->GetGId()][2] + sum_ctrl - min_ctrl[i]),
                             scoap_[fanin_id][2]);
          }
        } break;
        case GType::G_MUX: {
          int se_c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
          int se_c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];
          int in0_c0 = scoap_[gate->FaninGates()[1]->GetGId()][0];
          int in0_c1 = scoap_[gate->FaninGates()[1]->GetGId()][1];
          int in1_c0 = scoap_[gate->FaninGates()[2]->GetGId()][0];
          int in1_c1 = scoap_[gate->FaninGates()[2]->GetGId()][1];

          int ob = scoap_[gate->GetGId()][2];
          int se_ob = std::min(ob + std::min(in1_c0, se_c0) + in0_c1,
                               ob + std::min(in0_c0, se_c1) + in1_c1);
          int in0_ob = ob + std::min(in1_c0, se_c0) + se_c0;
          int in1_ob = ob + std::min(in0_c0, se_c1) + se_c1;
          scoap_[gate->FaninGates()[0]->GetGId()][2] =
                  std::min(get_next_scoap(se_ob), scoap_[gate->FaninGates()[0]->GetGId()][2]);
          scoap_[gate->FaninGates()[1]->GetGId()][2] =
                  std::min(get_next_scoap(in0_ob), scoap_[gate->FaninGates()[1]->GetGId()][2]);
          scoap_[gate->FaninGates()[2]->GetGId()][2] =
                  std::min(get_next_scoap(in1_ob), scoap_[gate->FaninGates()[2]->GetGId()][2]);
        } break;
        case GType::G_DFF:
          if (std::find(non_scan_dffs_.begin(), non_scan_dffs_.end(), gate) != non_scan_dffs_.end()) {
            int en_c0 = scoap_[gate->FaninGates()[2]->GetGId()][0];
            int en_c1 = scoap_[gate->FaninGates()[2]->GetGId()][1];

            int ob = scoap_[gate->GetGId()][2];
            int data_ob = ob + en_c1 + en_c0;
            scoap_[gate->FaninGates()[3]->GetGId()][2] =
                    std::min(get_next_scoap(data_ob), scoap_[gate->FaninGates()[3]->GetGId()][2]);
          }
          break;
        case GType::G_DLAT: {
          if (!is_seq_element_[gate->GetGId()]) {
            int set_c0 = scoap_[gate->FaninGates()[0]->GetGId()][0];
            int set_c1 = scoap_[gate->FaninGates()[0]->GetGId()][1];
            int rst_c0 = scoap_[gate->FaninGates()[1]->GetGId()][0];
            int rst_c1 = scoap_[gate->FaninGates()[1]->GetGId()][1];
            int en_c0 = scoap_[gate->FaninGates()[2]->GetGId()][0];
            int en_c1 = scoap_[gate->FaninGates()[2]->GetGId()][1];
            int data_c0 = scoap_[gate->FaninGates()[3]->GetGId()][0];
            int data_c1 = scoap_[gate->FaninGates()[3]->GetGId()][1];

            int ob = scoap_[gate->GetGId()][2];
            int set_ob = ob + en_c0 + rst_c0;
            int rst_ob = ob + en_c0 + set_c0;
            int en_ob = 100000;
            int data_ob = ob + en_c1;
            scoap_[gate->FaninGates()[0]->GetGId()][2] =
                    std::min(get_next_scoap(set_ob), scoap_[gate->FaninGates()[0]->GetGId()][2]);
            scoap_[gate->FaninGates()[1]->GetGId()][2] =
                    std::min(get_next_scoap(rst_ob), scoap_[gate->FaninGates()[1]->GetGId()][2]);
            scoap_[gate->FaninGates()[2]->GetGId()][2] =
                    std::min(get_next_scoap(en_ob), scoap_[gate->FaninGates()[2]->GetGId()][2]);
            scoap_[gate->FaninGates()[3]->GetGId()][2] =
                    std::min(get_next_scoap(data_ob), scoap_[gate->FaninGates()[3]->GetGId()][2]);
          }
        } break;
        default:
          LOG_ASSERT(false, "Unidentified primitive.")
      }
			if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
				scoap_r_opt.report_debug_mode_cnt_++;
				for (int fanin_idx = 0; fanin_idx < gate->FaninSize(); fanin_idx++) {
					LOG_DEBUG("[DEBUG MODE] [SCOAP] fanin idx: {}, gid: {}, gtype: {}, scoap[2]: {}",
										gate->FaninGates()[fanin_idx]->GetInstName(), gate->FaninGates()[fanin_idx]->GetGId(),
										GType2Name[gate->FaninGates()[fanin_idx]->GetGType()],
										scoap_[gate->FaninGates()[fanin_idx]->GetGId()][2])
				}
			}
    }
  }
	end_time = std::chrono::steady_clock::now();
	if (scoap_r_opt.report_detail_time_ && scoap_r_opt.report_detail_time_cnt_ < scoap_r_opt.report_detail_time_max_cnt_) {
		auto cost_time = std::chrono::duration<double>(end_time - start_time);
		LOG_INFO("[REPORT DETAIL RUNTIME] [SCOAP] Finish calculating PrimNetlist::SimulateSCOAP observe point cost time: {:.5f}s", cost_time.count())
	}
}

void PrimNetlist::SimulateCOP() {
		if (scoap_r_opt.report_func_flow_ && scoap_r_opt.report_func_flow_cnt_ < scoap_r_opt.report_func_flow_max_cnt_) {
			scoap_r_opt.report_func_flow_cnt_++;
			LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::SimulateCOP")
		}
		auto start_time = std::chrono::steady_clock::now();

		if (is_seq_element_.empty()) {
        SetSeqElement();
      }
      cop_.assign(GetPrimNetlist().size(),
                    std::vector<double>(2, 0.5));

      for (auto pi_gptr : GetPIGates()) {
        cop_[pi_gptr->GetGId()][0] = 0.5;
      }
      for (const auto& chain : scan_chains_) {
        for (auto sc_gptr : chain->ScanChainDFFs()) {
          cop_[sc_gptr->GetGId()][0] = 0.5;
        }
      }
      for (auto dff_gptr: dff_gates_) {
        cop_[dff_gptr->GetGId()][0] = 0.5;
      }
      // ATPG Constraint
      for (auto tm_iter : tm2values_) {
        assert(GetPrimNetlist()[tm_iter.first]->GetGType() == GType::G_PI);
        auto tm_value = tm_iter.second;
        if (tm_value == LogicValue::LOGIC_0) {
          cop_[tm_iter.first][0] = 0;
        } else if (tm_value == LogicValue::LOGIC_1) {
          cop_[tm_iter.first][0] = 1;
        }
      }
      /// @note donot need consider constraint value in circuit. scoap imply
      for (auto ct_tier : ct2values_) {
        assert(GetPrimNetlist()[ct_tier.first]->GetGType() == GType::G_PI);
        auto ct_value = ct_tier.second;
        if (ct_value == ConstraintValue::CT_0) {
          cop_[ct_tier.first][0] = 0;
        } else if (ct_value == ConstraintValue::CT_1) {
          cop_[ct_tier.first][0] = 1;
        } else if (ct_value == ConstraintValue::CT_X) {
          cop_[ct_tier.first][0] = 0;
        }
      }

      for (const auto &level: level_prim_netlist_) {
        for (const auto &gate: level) {
					if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
						scoap_r_opt.report_debug_mode_cnt_++;
						for (int fanin_idx = 0; fanin_idx < gate->FaninSize(); fanin_idx++) {
							LOG_DEBUG("[DEBUG MODE] [COP] fanin idx: {}, gid: {}, gtype: {}, cop[0]: {}",
												gate->FaninGates()[fanin_idx]->GetInstName(), gate->FaninGates()[fanin_idx]->GetGId(),
												GType2Name[gate->FaninGates()[fanin_idx]->GetGType()],
												cop_[gate->FaninGates()[fanin_idx]->GetGId()][0])
						}
					}
          switch (gate->GetGType()) {
            case GType::G_PI:
              break;
            case GType::G_PO:
            case GType::G_BUF:
            case GType::G_NOT:
            case GType::G_BRH:
            case GType::G_ABUF: {
              if (gate->GetGType() == GType::G_NOT) {
                cop_[gate->GetGId()][0] = 1 - cop_[gate->FaninGates()[0]->GetGId()][0];
              } else {
                cop_[gate->GetGId()][0] = cop_[gate->FaninGates()[0]->GetGId()][0];
              }
            } break;
            case GType::G_AND:
            case GType::G_NAND: {
              cop_[gate->GetGId()][0] = 1;
              for (int i = 0; i < gate->FaninSize(); i++) {
                cop_[gate->GetGId()][0] = cop_[gate->GetGId()][0] * cop_[gate->FaninGates()[i]->GetGId()][0];
              }

              if (gate->GetGType() == GType::G_NAND) {
                cop_[gate->GetGId()][0] = 1 - cop_[gate->GetGId()][0];
              }
            } break;
            case GType::G_OR:
            case GType::G_NOR: {
              cop_[gate->GetGId()][0] = 1;
              for (int i = 0; i < gate->FaninSize(); i++) {
                cop_[gate->GetGId()][0] = cop_[gate->GetGId()][0] * (1 - cop_[gate->FaninGates()[i]->GetGId()][0]);
              }
              cop_[gate->GetGId()][0] = 1 - cop_[gate->GetGId()][0];
              if (gate->GetGType() == GType::G_NOR) {
                cop_[gate->GetGId()][0] = 1 - cop_[gate->GetGId()][0];
              }
            } break;
            case GType::G_XOR:
            case GType::G_XNOR: {
              cop_[gate->GetGId()][0] = 0;
              for (int i = 0; i < gate->FaninSize(); i++) {
                cop_[gate->GetGId()][0] = cop_[gate->GetGId()][0] * (1 - cop_[gate->FaninGates()[i]->GetGId()][0])
                        + (1 - cop_[gate->GetGId()][0]) * cop_[gate->FaninGates()[i]->GetGId()][0];
              }

              if (gate->GetGType() == GType::G_XNOR) {
                cop_[gate->GetGId()][0] = 1 - cop_[gate->GetGId()][0];
              }
            } break;
            case GType::G_MUX: {
              auto se_c0 = 1 - cop_[gate->FaninGates()[0]->GetGId()][0];
              auto se_c1 = cop_[gate->FaninGates()[0]->GetGId()][0];
              auto in0_c0 = 1 - cop_[gate->FaninGates()[1]->GetGId()][0];
              auto in0_c1 = cop_[gate->FaninGates()[1]->GetGId()][0];
              auto in1_c0 = 1 - cop_[gate->FaninGates()[2]->GetGId()][0];
              auto in1_c1 = cop_[gate->FaninGates()[2]->GetGId()][0];
              cop_[gate->GetGId()][0] = se_c0 * in0_c1 + se_c1 * in1_c1;
            }
            case GType::G_DFF: {
              if (std::find(non_scan_dffs_.begin(), non_scan_dffs_.end(), gate) != non_scan_dffs_.end()) {
                cop_[gate->GetGId()][0] = -1;
              }
            } break;
            case GType::G_DLAT: {
              if (!is_seq_element_[gate->GetGId()]) {
                auto set_c0 = 1 - cop_[gate->FaninGates()[0]->GetGId()][0];
                auto set_c1 = cop_[gate->FaninGates()[0]->GetGId()][0];
                auto rst_c0 = 1 - cop_[gate->FaninGates()[1]->GetGId()][0];
                auto rst_c1 = cop_[gate->FaninGates()[1]->GetGId()][0];
                auto en_c0 = 1 - cop_[gate->FaninGates()[2]->GetGId()][0];
                auto en_c1 = cop_[gate->FaninGates()[2]->GetGId()][0];
                auto data_c0 = 1 - cop_[gate->FaninGates()[3]->GetGId()][0];
                auto data_c1 = cop_[gate->FaninGates()[3]->GetGId()][0];

                cop_[gate->GetGId()][0] = en_c1 * data_c1 * rst_c0 * set_c0 + set_c1 * rst_c0 * en_c0;
              } else {
                cop_[gate->GetGId()][0] = -1;
              }
            } break;
            case GType::G_TIEX: {
              cop_[gate->GetGId()][0] = 0;
            } break;
            case GType::G_TIE0: {
              cop_[gate->GetGId()][0] = 0;
            } break;
            case GType::G_TIE1: {
              cop_[gate->GetGId()][0] = 1;
            } break;
            default:
              LOG_ASSERT(false, "Unidentified primitive.")
          }
          if (cop_[gate->GetGId()][0] > 1) {
            LOG_INFO("{} {}", gate->GetInstName(), cop_[gate->GetGId()][0])
          }
					if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
						scoap_r_opt.report_debug_mode_cnt_++;
						LOG_DEBUG("[DEBUG MODE] [COP] SimulateCOP gate: {}, gid: {}, type: {}, cop[0]: {}",
											gate->GetInstName(), gate->GetGId(), GType2Name[gate->GetGType()],
											cop_[gate->GetGId()][0])
					}
        }
      }
			auto end_time = std::chrono::steady_clock::now();
			if (scoap_r_opt.report_detail_time_ && scoap_r_opt.report_detail_time_cnt_ < scoap_r_opt.report_detail_time_max_cnt_) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [COP] Finish calculating PrimNetlist::SimulateCOP control point cost time: {:.5f}s", cost_time.count())
			}
			start_time = std::chrono::steady_clock::now();

			for (auto po_gptr : GetPOGates()) {
        cop_[po_gptr->GetGId()][1] = 0.5;
      }
      for (const auto& chain : scan_chains_) {
        for (auto dff_gptr : chain->ScanChainDFFs()) {
          for (auto fanin_gptr : GetPrimNetlist()[dff_gptr->GetGId()]->FaninGates()) {
            cop_[fanin_gptr->GetGId()][1] = 0.5;
          }
        }
      }

      for (int level = level_prim_netlist_.size() - 1; level >= 0;
           level--) {
        for (const auto& gate : level_prim_netlist_[level]) {
					if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
						scoap_r_opt.report_debug_mode_cnt_++;
						LOG_DEBUG("[DEBUG MODE] [COP] SimulateCOP gate: {}, gid: {}, type: {}, cop[1]: {}",
											gate->GetInstName(), gate->GetGId(), GType2Name[gate->GetGType()],
											cop_[gate->GetGId()][1])
					}
          switch (gate->GetGType()) {
            case GType::G_PI:
            case GType::G_TIEX:
            case GType::G_TIE0:
            case GType::G_TIE1:
              break;
            case GType::G_PO:
            case GType::G_BUF:
            case GType::G_NOT:
            case GType::G_BRH:
            case GType::G_ABUF: {
              cop_[gate->FaninGates()[0]->GetGId()][1] = cop_[gate->GetGId()][1];
            } break;
            case GType::G_AND:
            case GType::G_NAND: {
              for (int i = 0; i < gate->FaninSize(); i++) {
                auto fanin_id = gate->FaninGates()[i]->GetGId();
                double other_sum = cop_[gate->GetGId()][1];
                for (int j = 0; j < gate->FaninSize(); j++) {
                  if (j == i) {
                    continue;
                  }
                  other_sum = other_sum * cop_[gate->FaninGates()[j]->GetGId()][0];
                }
                cop_[fanin_id][1] = other_sum;
              }
            } break;
            case GType::G_OR:
            case GType::G_NOR: {
              for (int i = 0; i < gate->FaninSize(); i++) {
                auto fanin_id = gate->FaninGates()[i]->GetGId();
                double other_sum = cop_[gate->GetGId()][1];
                for (int j = 0; j < gate->FaninSize(); j++) {
                  if (j == i) {
                    continue;
                  }
                  other_sum = other_sum * (1 - cop_[gate->FaninGates()[j]->GetGId()][0]);
                }
                cop_[fanin_id][1] = other_sum;
              }
            } break;
            case GType::G_XOR:
            case GType::G_XNOR: {
              for (int i = 0; i < gate->FaninSize(); i++) {
                auto fanin_id = gate->FaninGates()[i]->GetGId();
                double other_sum = 0;
                for (int j = 0; j < gate->FaninSize(); j++) {
                  if (j == i) {
                    continue;
                  }
                  other_sum = other_sum * (1 - cop_[gate->FaninGates()[j]->GetGId()][0])
                          + (1 - other_sum) * cop_[gate->FaninGates()[j]->GetGId()][0];
                }
                cop_[fanin_id][1] = std::min(other_sum, 1 - other_sum) * cop_[gate->GetGId()][1];
              }
            } break;
            case GType::G_MUX: {
              auto se_c0 = 1 - cop_[gate->FaninGates()[0]->GetGId()][0];
              auto se_c1 = cop_[gate->FaninGates()[0]->GetGId()][0];
              auto in0_c0 = 1 - cop_[gate->FaninGates()[1]->GetGId()][0];
              auto in0_c1 = cop_[gate->FaninGates()[1]->GetGId()][0];
              auto in1_c0 = 1 - cop_[gate->FaninGates()[2]->GetGId()][0];
              auto in1_c1 = cop_[gate->FaninGates()[2]->GetGId()][0];

              auto ob = cop_[gate->GetGId()][1];
              cop_[gate->FaninGates()[0]->GetGId()][1] = ob * std::min(in0_c0 + in1_c0, in0_c1 + in1_c1);
              cop_[gate->FaninGates()[1]->GetGId()][1] = ob * se_c0;
              cop_[gate->FaninGates()[2]->GetGId()][1] = ob * se_c1;
            } break;
            case GType::G_DFF:
              if (std::find(non_scan_dffs_.begin(), non_scan_dffs_.end(), gate) != non_scan_dffs_.end()) {
                auto en_c0 = 1 - cop_[gate->FaninGates()[2]->GetGId()][0];
                auto en_c1 = cop_[gate->FaninGates()[2]->GetGId()][0];

                auto ob = cop_[gate->GetGId()][1];
                cop_[gate->FaninGates()[3]->GetGId()][1] = ob * en_c1;
                cop_[gate->FaninGates()[2]->GetGId()][1] = ob * std::min(cop_[gate->FaninGates()[3]->GetGId()][0],
                                                                         1 - cop_[gate->FaninGates()[3]->GetGId()][0]);
              }
              break;
            case GType::G_DLAT: {
              if (!is_seq_element_[gate->GetGId()]) {
                auto en_c0 = 1 - cop_[gate->FaninGates()[2]->GetGId()][0];
                auto en_c1 = cop_[gate->FaninGates()[2]->GetGId()][0];

                auto ob = cop_[gate->GetGId()][1];
                cop_[gate->FaninGates()[3]->GetGId()][1] = ob * en_c1;
                cop_[gate->FaninGates()[2]->GetGId()][1] = ob * std::min(cop_[gate->FaninGates()[3]->GetGId()][0],
                                                                         1 - cop_[gate->FaninGates()[3]->GetGId()][0]);
              }
            } break;
            default:
              LOG_ASSERT(false, "Unidentified primitive.")
          }
					for (int fanin_idx = 0; fanin_idx < gate->FaninSize(); fanin_idx++) {
						if (scoap_r_opt.debug_mode_ && scoap_r_opt.report_debug_mode_cnt_ < scoap_r_opt.report_debug_mode_max_cnt_) {
							scoap_r_opt.report_debug_mode_cnt_++;
							LOG_DEBUG("[DEBUG MODE] [COP] fanin idx: {}, gid: {}, gtype: {}, cop[1]: {}",
												gate->FaninGates()[fanin_idx]->GetInstName(), gate->FaninGates()[fanin_idx]->GetGId(),
												GType2Name[gate->FaninGates()[fanin_idx]->GetGType()],
												cop_[gate->FaninGates()[fanin_idx]->GetGId()][1])
						}
					}
        }
      }
		end_time = std::chrono::steady_clock::now();
		if (scoap_r_opt.report_detail_time_ && scoap_r_opt.report_detail_time_cnt_ < scoap_r_opt.report_detail_time_max_cnt_) {
			auto cost_time = std::chrono::duration<double>(end_time - start_time);
			LOG_INFO("[REPORT DETAIL RUNTIME] [COP] Finish calculating PrimNetlist::SimulateCOP observe point cost time: {:.5f}s", cost_time.count())
		}
}

void PrimNetlist::DumpSCOAP(const std::string &file_path, bool COP) {
  if (!COP && scoap_.empty()) {
    SimulateSCOAP();
  }
  if (COP && cop_.empty()) {
    SimulateCOP();
  }
  std::ofstream ofs(file_path);
  if (COP) {
    ofs << fmt::format("{:<50}{:<15}{:<15}{:<15}", "gate name",
                       "control 0", "control 1", "observe") << std::endl;
    for (auto &gptr: GetPrimNetlist()) {
      auto c0 = cop_[gptr->GetGId()][0];
      if (c0 >= 0) {
        c0 = 1 - c0;
      }
      ofs << fmt::format("{:<50}{:<15}{:<15}{:<15}", gptr->GetInstName(),
                         fmt::format("{:.5f}", c0),
                         fmt::format("{:.5f}", cop_[gptr->GetGId()][0]),
                         fmt::format("{:.5f}", cop_[gptr->GetGId()][1]))<< std::endl;
    }
  } else {
    ofs << fmt::format("{:<50}{:<15}{:<15}{:<15}", "gate name",
                       "control 0", "control 1", "observe") << std::endl;
    for (auto &gptr: GetPrimNetlist()) {
      ofs << fmt::format("{:<50}{:<15}{:<15}{:<15}", gptr->GetInstName(),
                         scoap_[gptr->GetGId()][0], scoap_[gptr->GetGId()][1], scoap_[gptr->GetGId()][2])<< std::endl;
    }
  }

  ofs.close();
}

}  // namespace ictest
