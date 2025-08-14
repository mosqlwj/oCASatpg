// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3

#ifndef ICTEST_DRC_H
#define ICTEST_DRC_H

#include <fstream>

#include "netlist/PrimNetlist.h"
#include "netlist/ScanChain.h"
#include "stil/STILParser.h"

namespace ictest {

class DRC {
 public:
  DRC() {}
  DRC(PrimNetlist* pnlist, STILParser* stil_parser)
      : pnlist_(pnlist), stil_parser_{stil_parser} {}

  // todo:
  void RunDRC();
  void IdentifyPIs();         // sort pi
  void IdentifyPOs();         // sort po
  void IdentifyCLKs();        // clk and offstate
  void IdentifySE();          // scan enable
  void IdentifyTM();          // test mode
  void IdentifyCTs();         // constraint
  void IdentifyScanChains();  // scan chain trace
  void IdentifyNonScanDFFs();
  void IdentifyMasterClks();
  void DumpScanChain(const std::string& scan_chain_file);

	void SetReportOption(bool debug_mode, bool r_detail_time, bool r_mem_usage, bool r_func_flow) {
		LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
							debug_mode, r_detail_time, r_mem_usage, r_func_flow)
		debug_mode_ = debug_mode;
		report_detail_time_ = r_detail_time;
		report_mem_usage_ = r_mem_usage;
		report_func_flow_ = r_func_flow;
	}

 private:
  void SortByNames(std::vector<std::string>& names, std::vector<Gate*>& gates);

  // Design Rule Check
  // void CheckClkRule_C0();
  // void CheckScanChainRule_S0();

 private:
  PrimNetlist* pnlist_{nullptr};
  STILParser* stil_parser_{nullptr};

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
#endif  // ICTEST_DRC_H
