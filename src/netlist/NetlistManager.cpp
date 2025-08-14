// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "netlist/NetlistManager.h"
namespace ictest{

    bool NetlistManager::ReadPrimNetlist(const std::string &prim_vy_file_path, bool report_levelize,
																				 bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
      LOG_INFO("Start read prim netlist");
      // 1. test primitives netlist flow
      std::shared_ptr<PrimNetlist> pnlist = std::make_shared<PrimNetlist>();
      pnlist->InitPrimNetlist();
      pnlist->ReadPrimVY(prim_vy_file_path);
      pnlist->ConnectPrimNetlist();
      pnlist->AddPOGates();
      pnlist->AddBranchGates();
      pnlist->SetLevelizeReportOption(report_levelize, debug_mode, r_detail_time, r_mem_usage, r_func_flow);
      pnlist->Levelize();
      pnlist->AddPin2BranchGates();
      pnlist->ResizePrimNetlist();
      if (pnlist->CheckPrimNetlistValidation()) {
        return false;
      }
      pnlist_ = pnlist;
      return true;
    }

    bool NetlistManager::ReadCellNetlist(const std::string& cell_vy_file_path) {
      if (!pnlist_) {
        LOG_ERROR("Build Prim netlist before build cell netlist")
        return false;
      }
      LOG_INFO("Start read cell netlist");
      std::shared_ptr<CellNetlist> cnlist = std::make_shared<CellNetlist>();
      cnlist->InitCellNetlist();
      cnlist->ReadCellVy(cell_vy_file_path);
      cnlist->ConnectCellNetlist(pnlist_.get());
      cnlist->SetCellBorder();
      if (cnlist->CheckCellNetlistValidation()) {
        return false;
      }
      cnlist_ = cnlist;
      return true;
    }

//    void NetlistManager::SynchroPOMask(){
//      if(sim_netlist_){
//        sim_netlist_->po_mask_ids_.clear();
//        sim_netlist_->GenGateIdByPtr(sim_netlist_->po_mask_ids_,pnlist_->GetMaskPOGates(),false);
//      }
//    }

    void NetlistManager::Clear() {
      pnlist_.reset();
      cnlist_.reset();
//      sim_netlist_.reset();
//      atpg_netlist_.reset();
    }
}