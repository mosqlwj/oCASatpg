// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#ifndef ICTEST_NETLISTMANAGER_H
#define ICTEST_NETLISTMANAGER_H
#include "CellNetlist.h"
#include "PrimNetlist.h"
#include <memory>
#include "util/Log.h"
//#include "netlist/ATPGNetlist.h"
//#include "netlist/GateLevelNetlist.h"
namespace ictest {
    class NetlistManager {
    public:
        NetlistManager() = default;

        ~NetlistManager() = default;

        auto GetPrimNetlist() {
            return pnlist_;
        }

        bool ReadPrimNetlist(const std::string& prim_vy_file_path, bool report_levelize,
														 bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow);

        bool ReadCellNetlist(const std::string& cell_vy_file_path);

        auto GetCellNetlist() {
            return cnlist_;
        }

//        auto GetATPGNetlist() {
//            return atpg_netlist_;
//        }
//
//        auto GetGateLevelNetlist() {
//            return sim_netlist_;
//        }

//        void ConstructSimNetlist() {
//            if(!sim_netlist_){
//#ifdef ATPG_SIM_COMMON_NETLIST
//                if(!atpg_netlist_){
//                    atpg_netlist_=DoConstructATPGNetlist(
//                        true, true, true, false, 32);
//                }
//                sim_netlist_=atpg_netlist_;
//#else
//                sim_netlist_ = std::make_shared<GateLevelNetlist>(pnlist_.get(), true);
//#endif
//                pnlist_->SetSimNetlist(sim_netlist_);
//            }
//        }

        void SynchroPOMask();


//        void ConstructATPGNetlist(bool ununsed_config,
//                                  bool branch_config, bool buffer_config,
//                                  bool inverter_config, int fanout_limit) {
//            if (!atpg_netlist_) {
//                atpg_netlist_ = std::make_shared<atpg::ATPGNetlist>(pnlist_.get(),
//                                                                    ununsed_config, branch_config, buffer_config, inverter_config, fanout_limit);
//            }
//        }
        void Clear();

    private:
//        std::shared_ptr<atpg::ATPGNetlist> DoConstructATPGNetlist(bool ununsed_config,
//                                                                  bool branch_config, bool buffer_config,
//                                                                  bool inverter_config, int fanout_limit) {
//            return std::make_shared<atpg::ATPGNetlist>(pnlist_.get(),
//                                                       ununsed_config, branch_config, buffer_config, inverter_config, fanout_limit);
//        }
        std::shared_ptr<PrimNetlist> pnlist_{nullptr};
        std::shared_ptr<CellNetlist> cnlist_{nullptr};//may not used
//        std::shared_ptr<GateLevelNetlist> sim_netlist_{nullptr};
//        std::shared_ptr<atpg::ATPGNetlist> atpg_netlist_{nullptr};
    };
}// namespace ictest
#endif// ICTEST_NETLISTMANAGER_H
