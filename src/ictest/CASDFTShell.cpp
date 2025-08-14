// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "ictest/CASDFTShell.h"

namespace ictest {
    void CASDFTShell::ReadVY() {
      std::string prim;
      std::string cell;
      CLI::App cli_app{"Read vy format netlist."};
      cli_app.add_option("-p,--prim", prim, "primitive level vy path.Usage: --prim <prim vy file path>");
      cli_app.add_option("-c,--cell", cell,"cell level vy path.Usage: --cell <cell vy file path>");
      cli_app.add_flag("--report_levelize", report_levelize_,
                         "Report levelize function detail. Usage: --report_levelize_ <true|false>");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      // check args
      if (prim.empty()) {
        LOG_ERROR("Not specify prim vy path")
        return;
      }
      if (cell.empty()) {
        LOG_ERROR("Not specify cell vy path")
        return;
      }
      if (!std::filesystem::exists(prim)) {
        LOG_ERROR("Prim vy path : {} not exists", prim)
        return;
      }
      if (!std::filesystem::exists(cell)) {
        LOG_ERROR("Cell vy path : {} not exists", cell)
        return;
      }

      // run
      LOG_INFO("{:-^55}", "Begin read vy")
      auto start_time = std::chrono::steady_clock::now();
      sleep(3);
      if (netlist_manager_.GetPrimNetlist() == nullptr) {
        bool read_succeed=netlist_manager_.ReadPrimNetlist(prim, report_levelize_,
																													 debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
        if(!read_succeed){
          LOG_ERROR("ERROR:Read primitive vy file failed")
          return;
        }
        LOG_INFO("Finish read: " + prim)
      } else {
        LOG_ERROR("ERROR:Already read primitive vy")
        return;
      }
      if (netlist_manager_.GetCellNetlist() == nullptr) {
        netlist_manager_.ReadCellNetlist(cell);
        LOG_INFO("Finish read: " + cell)
      } else {
        LOG_ERROR("ERROR:Already read cell vy")
      }
      // 打印网表信息
      if (netlist_manager_.GetPrimNetlist() != nullptr) {
        netlist_manager_.GetPrimNetlist()->ReportNetlist();
      } else {
        LOG_ERROR("ERROR: primitive netlist is empty")
        return;
      }
      auto end_time = std::chrono::steady_clock::now();
      auto cost_time = std::chrono::duration<double>(end_time - start_time);
      LOG_INFO("Read VY cost time: {:.5f}s", cost_time.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Read vy] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish read vy")
    }

    void CASDFTShell::RunDRC() {
      std::string atpg_conf_file_path;
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      CLI::App cli_app{"Run DRC."};
      cli_app.add_option("-c, --config", atpg_conf_file_path, "atpg conf file path.");
			cli_app.add_flag("--debug_mode", debug_mode, "debug mode");
			cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      // check args
      if (atpg_conf_file_path.empty()) {
        LOG_ERROR("Not specify atpg conf path")
        return;
      }
      if (!std::filesystem::exists(atpg_conf_file_path)) {
        LOG_ERROR("Atpg conf path : {} not exists", atpg_conf_file_path)
        return;
      }

      // run
      LOG_INFO("{:-^55}", "Begin run drc")
      auto start_time = std::chrono::steady_clock::now();
      auto detail_start_time = std::chrono::steady_clock::now();
      if (netlist_manager_.GetPrimNetlist() == nullptr) {
        LOG_ERROR("ERROR:Need build primitive netlist firstly")
        return;
      }
      stil_parser_ = std::make_unique<STILParser>();
			auto end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [DRC] Build STILParser cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

			if (stil_parser_ == nullptr) {
        LOG_ERROR("ERROR:New stil parser failed")
        return;
      }
      // 读取.ictest.spf文件
      if (r_func_flow) {
      	LOG_INFO("[REPORT FUNCTION FLOW] STILParser::ReadICTestSPF")
      }
      stil_parser_->ReadICTestSPF(atpg_conf_file_path);
      LOG_INFO("Finish read: " + atpg_conf_file_path)
			end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [DRC] ReadICTestSPF cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

			drc_ = std::make_unique<DRC>(netlist_manager_.GetPrimNetlist().get(), stil_parser_.get());
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:New drc failed")
        return;
      }
			end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [DRC] Build DRC cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

			drc_->SetReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      // 执行端口识别和扫描链追踪
      drc_->RunDRC();
//      netlist_manager_.ConstructSimNetlist();
			end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [Run drc] RunDRC cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

      // 分析电路的类型
			if (r_func_flow) {
				LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::AnalyseNetlistType")
			}
      netlist_manager_.GetPrimNetlist()->AnalyseNetlistType();
			end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [Run drc] AnalyseNetlistType cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

			if (r_func_flow) {
				LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::SetGate2Status")
			}
      netlist_manager_.GetPrimNetlist()->SetGate2Status();
			end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [Run drc] SetGate2Status cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

      // 打印扫描链信息
      if (netlist_manager_.GetPrimNetlist() != nullptr) {
				if (r_func_flow) {
					LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::ReportScanChain")
				}
        netlist_manager_.GetPrimNetlist()->ReportScanChain();
				end_time = std::chrono::steady_clock::now();
				if (r_detail_runtime) {
					auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
					LOG_INFO("[REPORT DETAIL RUNTIME] [Run drc] ReportScanChain cost time: {:.5f}s", cost_time.count())
				}
				detail_start_time = std::chrono::steady_clock::now();

      } else {
        LOG_ERROR("ERROR: primitive netlist is empty")
      }
      if (saf_flist_ && !saf_flist_->GetUncollapsedSAFs().empty()) {
				if (r_func_flow) {
					LOG_INFO("[REPORT FUNCTION FLOW] PrimNetlist::FindDISAFs")
				}
        saf_flist_->FindDISAFs(); /// 预分析DI故障
      }

			end_time = std::chrono::steady_clock::now();
			if (r_detail_runtime) {
				auto cost_time = std::chrono::duration<double>(end_time - detail_start_time);
				LOG_INFO("[REPORT DETAIL RUNTIME] [Run drc] FindDISAFs cost time: {:.5f}s", cost_time.count())
			}
			detail_start_time = std::chrono::steady_clock::now();

      end_time = std::chrono::steady_clock::now();
      auto cost_time = std::chrono::duration<double>(end_time - start_time);
      LOG_INFO("Run DRC cost time: {:.5f}s", cost_time.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Run drc] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish run drc")
    }

    void CASDFTShell::SetFault() {
      // 保存故障来源
      std::string fault_src{"internal"};
      // 保存外部故障列表文件路径
      std::string external_file_path;
      // 保存故障类型
      std::string fault_type{"stuck-at"};
      // 保存transition故障模式
      std::string tf_mode{"loc"};
      // 保存故障格式
      std::string fault_format{"tmax"};
      // 保存是否使用压缩故障
      bool is_collapsed{true};

      CLI::App cli_app{"Set fault option."};
      cli_app.add_option("--fault_src", fault_src, "Specify fault source .Usage: --fault_src {external | internal}")->check([](const std::string& param)->std::string {
          if(param=="external" || param=="internal"){
            return {};
          }else {
            return R"("Argument of --fault_src must be "internal" or "external")";
          }
      });
      cli_app.add_option("--fault_format", fault_format,"Specify external fault format,CASDFT and tmax is same. Usage: --fault_format <CASDFT | tmax | tessent>");
      cli_app.add_option("--external_file", external_file_path,"Specify fault list path. Usage: --external_file <fault list path>");
      cli_app.add_option("--collapsed", is_collapsed,"Specify whether collapsed fault list ,our system may not response this flag and always be true. Usage: --collapsed <true | false>");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      if (fault_src=="internal") {
        if (!external_file_path.empty()) {
          LOG_ERROR("Not support specify fault list file path when fault_src is internal")
          external_file_path="";
        }
      } else {
        if (external_file_path.empty()) {
          LOG_ERROR("Not specify fault list file path")
          fault_src="internal";
        }
        if (!external_file_path.empty() && !std::filesystem::exists(external_file_path)) {
          LOG_ERROR("Fault list file path : {} not exists", external_file_path)
          fault_src="internal";
        }
      }

      LOG_INFO("{:-^55}", "Begin set fault option")
      option_->flist_source_ =
              fault_src == "external" ? "external" : "internal";
      option_->fault_format_ =
              fault_format == "tessent" ? "tessent" : "tmax";
      option_->external_flist_path_ = external_file_path;
      option_->fault_model_ = "stuck-at";
      is_collapsed_ = is_collapsed;

      LOG_INFO("Option: flist source : {}",option_->flist_source_)

      if (option_->flist_source_ == "external") {
        LOG_INFO("Option: external flist path : {}", option_->external_flist_path_)
      }
      LOG_INFO("Option: fault model : {}", option_->fault_model_)
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Set fault] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish set fault option")
    }

    void CASDFTShell::AddFault() {
      if(!drc_){
        LOG_ERROR("Need run drc before add fault ")
        return;
      }

      if (netlist_manager_.GetPrimNetlist() == nullptr) {
        LOG_ERROR("ERROR:Need build primitive netlist before add fault")
        return;
      }
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      CLI::App cli_app{"Add Fault."};
			cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
			cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
			cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
			cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      LOG_INFO("{:-^55}", "Begin add fault")
      auto start_time = std::chrono::steady_clock::now();
      saf_flist_ = std::make_unique<SAFList>();
      saf_flist_->SetReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      saf_flist_->SetupNetlist(netlist_manager_.GetPrimNetlist().get(), netlist_manager_.GetCellNetlist().get());
      saf_flist_->SetGate2SAFs();

      saf_flist_->GenerateInternalSAFs();
      saf_flist_->SetInternalSAFs(is_collapsed_);
      saf_flist_->SetCountSAFs();
      if (drc_) {
        saf_flist_->FindDISAFs();/// 预分析DI故障
      }
      auto end_time = std::chrono::steady_clock::now();
      auto cost_time = std::chrono::duration<double>(end_time - start_time);
      LOG_INFO("Add fault, fault total count: {}, cost time: {:.5f}s", saf_flist_->GetUncollapsedSAFs().size(), cost_time.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Add fault] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish add fault")
    }

    void CASDFTShell::AddPattern() {
      // 保存向量来源
      std::string pattern_src{"internal"};
      // 保存外部向量路径
      std::string external_file_path;
      bool report_sim_val = false;
      auto start = std::chrono::steady_clock::now();
      CLI::App cli_app{"Set pattern option."};
      cli_app.add_option("--pattern_src", pattern_src,
                         "Specify pattern source .Usage: --pattern_src {external | internal}")->check(
              [](const std::string &param) -> std::string {
                  if (param == "external" || param == "internal") {
                    return {};
                  } else {
                    return R"("Argument of --pattern_src must be "internal" or "external")";
                  }
              });
      cli_app.add_option("--external_file", external_file_path,
                         "Specify pattern file path. Usage: --external_file <pattern list path>");
      cli_app.add_option("--pattern_per_sim", pattern_per_sim_,
                         "Specify the pattern num per simulation ,range [1,64].");
      cli_app.add_flag("--report_sim_val", report_sim_val,
                         "Report Sim Val of Pattern.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      if (pattern_src == "internal") {
        if (!external_file_path.empty()) {
          LOG_ERROR("Not support specify pattern file path when pattern_src is internal")
          external_file_path = "";
        }
        if (report_sim_val) {
          LOG_ERROR("pattern is empty, can not report sim val")
          report_sim_val = false;
        }
      } else {
        if (external_file_path.empty()) {
          LOG_ERROR("Not specify pattern file path")
          return;
        }
        if (!external_file_path.empty() && !std::filesystem::exists(external_file_path)) {
          LOG_ERROR("pattern file path : {} not exists", external_file_path)
          return;
        }
      }
      if (pattern_per_sim_ < 1 || pattern_per_sim_ > 64) {
        LOG_ERROR("ERROR:pattern_per_sim should in [1,64]")
        return;
      }

      // run
      LOG_INFO("{:-^55}", "Begin set pattern")
      option_->pattern_source_ = pattern_src;
      option_->external_pattern_path_ = external_file_path;
      LOG_INFO("Option: pattern source is : {}", option_->pattern_source_)
      if (option_->pattern_source_ == "external") {
        LOG_INFO("Option: external pattern path :{}",
                 option_->external_pattern_path_)
      }
      LOG_INFO("{:-^55}", "Finish set pattern")

      LOG_INFO("{:-^55}", "Begin add pattern")
      if (netlist_manager_.GetPrimNetlist() == nullptr) {
        LOG_ERROR("ERROR:Need build primitive netlist before set pattern")
        return;
      }
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc before set pattern")
        return;
      }

      // 初始化pattern parser
      if (pat_parser_ == nullptr) {
        pat_parser_ = std::make_unique<ictest::PatternParser>();
        pat_parser_->SetupPrimNetlist(netlist_manager_.GetPrimNetlist().get());
      }

      if (pat_parser_ != nullptr) {
        // 对于SAF，无论是FULL还是PART电路，目前只支持单拍BASIC_SCAN_PT向量格式
        if (netlist_manager_.GetPrimNetlist()->GetNetlistType() ==
            ictest::NetlistType::COMB_CIRCUIT) {
          pat_parser_->SetPatternType(ictest::PatternType::COMB_PT);
        } else if (netlist_manager_.GetPrimNetlist()->GetNetlistType() ==
                   ictest::NetlistType::FULL_SCAN_CIRCUIT ||
                   netlist_manager_.GetPrimNetlist()->GetNetlistType() ==
                   ictest::NetlistType::PART_SCAN_CIRCUIT) {
          pat_parser_->SetPatternType(ictest::PatternType::BASIC_SCAN_PT);
        }
        if (option_->pattern_source_ == "external") {
          pat_parser_->SetParallelBitSize(pattern_per_sim_);
          // 读取故障列表文件
          pat_parser_->ReadPatternFile(option_->external_pattern_path_);
          // 将串行向量，转换为比特并行向量
          pat_parser_->TransformSerialToParallelForSAF(
                  pat_parser_->GetSerialPatternSet(),
                  pat_parser_->GetParallelPatternSet(), true);
          LOG_INFO("Finish read: " + option_->external_pattern_path_)
        }
      }
			auto end = std::chrono::steady_clock::now();
			auto cost_time = std::chrono::duration<double>(end - start);
			if (r_detail_runtime) {
				LOG_INFO("[REPORT DETAIL RUNTIME] [Add pattern] cost time: {:.4f}s", cost_time.count())
			}
      // 打印向量信息
      if (pat_parser_ != nullptr) {
        pat_parser_->ReportPattern(report_sim_val);
      } else {
        LOG_ERROR("ERROR: No pattern in pattern set")
      }
      end = std::chrono::steady_clock::now();
      cost_time = std::chrono::duration<double>(end - start);
      LOG_INFO("Add Pattern cost time: {:.4f}s", cost_time.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Add pattern] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish add pattern")
    }

    void CASDFTShell::ReportPattern() {
      LOG_INFO("{:-^55}", "Begin report pattern")
      bool report_sim_val = false;
      CLI::App cli_app{"Report pattern."};
      cli_app.add_flag("--report_sim_val", report_sim_val,
                       "Report Sim Val of Pattern.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      // 打印向量信息
      if (pat_parser_ != nullptr && !pat_parser_->GetParallelPatternSet().empty()) {
        pat_parser_->ReportPattern(report_sim_val);
      } else if(atpg_engine_ != nullptr && atpg_engine_->GetPatternParser()
      && (!atpg_engine_->GetPatternParser()->GetParallelPatternSet().empty()
      || !atpg_engine_->GetPatternParser()->GetSerialPatternSet().empty())) {
        atpg_engine_->GetPatternParser()->ReportPattern(report_sim_val);
      }
      else {
          LOG_ERROR("ERROR: No pattern in pattern set")
      }
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Report pattern] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish report pattern")
    }

    void CASDFTShell::SetATPG() {
      std::string hold_pi_token;
      std::string po_mask_token;
      int abort_limit{10};
      CLI::App cli_app{"Set atpg."};
      cli_app.add_option("--abort_limit", abort_limit, "Atpg max backtrace num");
      cli_app.add_option("--dump_path", atpg_flist_dump_path_,"Specify atpg fault list file dump path.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      LOG_INFO("{:-^55}", "Begin set ATPG")
      option_->abort_limit_ = abort_limit;
      option_->pattern_per_sim_ = pattern_per_sim_;
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Set ATPG] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish set ATPG")
    }

    void CASDFTShell::BuildSimEngine() {
      if (!netlist_manager_.GetPrimNetlist()) {
        LOG_ERROR("ERROR:Need build primitive netlist")
        return;
      }
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc")
        return;
      }
      sim_engine_ = std::make_unique<SimEngine>(netlist_manager_.GetPrimNetlist().get(), m_option_);
    }

    bool CASDFTShell::BuildAtpgSystem() {
      if (!netlist_manager_.GetPrimNetlist()) {
        LOG_ERROR("ERROR:Need build primitive netlist before run atpg")
        return false;
      }
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc before run atpg")
        return false;
      }
//  SetSimOption(false, 0, 0);
      if(!sim_engine_){
        BuildSimEngine();
      }
//  Prelearning();
      atpg_engine_ = std::make_unique<ictest::ATPGEngine>(
              netlist_manager_.GetPrimNetlist().get(), sim_engine_.get(), saf_flist_.get(),
              atpg_flist_dump_path_, option_);
      return true;
    }

    void CASDFTShell::RunATPG() {
      if(!atpg_engine_){
        bool build_succeed=BuildAtpgSystem();
        if(!build_succeed){
          return;
        }
      }
      CLI::App cli_app{"Run atpg."};
      cli_app.add_flag("--report_ffr", report_ffr_,
                         "Report find ffr free fanout region detail.");
      cli_app.add_flag("--report_spop", report_spop_,
                         "Report find ffr free fanout region detail.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
//	    int debug_mode_report_max_cnt = 3000;
//	    int report_detail_runtime_max_cnt = 3000;
//	    int report_func_flow_max_cnt = 3000;
//	    cli_app.add_option("--st_dmr_cnt", debug_mode_report_max_cnt, "set debug mode report max cnt.");
//	    cli_app.add_option("--st_drr_cnt", report_detail_runtime_max_cnt, "set report detail runtime max cnt.");
//	    cli_app.add_option("--st_ffr_cnt", report_func_flow_max_cnt, "set report function flow max cnt.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      LOG_INFO("{:-^55}", "Begin run atpg")
      atpg_engine_->SetReportOption(false, false, true, report_ffr_, report_spop_,
                                    debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      atpg_engine_->GenerateTestPatternForEveryFaultInList();
//  atpg_system_->GeneratePatternSet();
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Run atpg] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish run atpg")
    }

    void CASDFTShell::DumpEqvFaultList() {
      if(!saf_flist_){
        LOG_ERROR("Need add fault before dump")
        return;
      }
      if (!is_collapsed_) {
        LOG_ERROR("Need set_fault --collapsed true before dump")
        return;
      }
      std::string dump_path;
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      CLI::App cli_app{"Dump Pattern."};
      cli_app.add_option("-o, --out", dump_path, "Dump path.");
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      // check args
      if (dump_path.empty()) {
        LOG_ERROR("Not specify fault dump path")
        return;
      }
      LOG_INFO("{:-^55}", "Begin dump eqv fault list")
      std::ofstream dump_ofs;
      //  RemoveDir(dump_path_);
      if (access(dump_path.c_str(), F_OK) == -1) {
        mkdir(dump_path.c_str(), S_IRWXO | S_IRWXG | S_IRWXU);
      }
      std::string saf_dump_path = fmt::format("{}/{}.flist", dump_path, netlist_manager_.GetPrimNetlist()->GetTopModuleName());
      dump_ofs.open(saf_dump_path);
      if (!dump_ofs.is_open()) {
        LOG_ASSERT(false, "open Dump " + saf_dump_path + " fail")
      }

      for (const auto& faults : saf_flist_->GetEqvSAFs()) {
        for (int i = 0; i < faults.size(); i++) {
          auto fault = faults[i];
          if (fault->GetSAFType() == SAFType::SA0) {
            dump_ofs << "sa0"
                     << "  ";
          } else {
            dump_ofs << "sa1"
                     << "  ";
          }
          if (i == 0) {
            switch (fault->GetSAFStatus()) {
              case SAFStatus::DS:
                dump_ofs << "DS"
                         << "  ";
                break;
              case SAFStatus::UC:
                dump_ofs << "UC"
                         << "  ";
                break;
              case SAFStatus::UO:
                dump_ofs << "UO"
                         << "  ";
                break;
              case SAFStatus::ATPG_ABORT:
                dump_ofs << "AB"
                         << "  ";
                break;
              case SAFStatus::RE:
                dump_ofs << "RE"
                         << "  ";
                break;
              case SAFStatus::TI:
                dump_ofs << "TI"
                         << "  ";
                break;
              case SAFStatus::BL:
                dump_ofs << "BL"
                         << "  ";
                break;
              case SAFStatus::UU:
                dump_ofs << "UU"
                         << "  ";
                break;
              case SAFStatus::AU:
                dump_ofs << "AU"
                         << "  ";
                break;
              case SAFStatus::DI:
                dump_ofs << "DI"
                         << "  ";
                break;
              case SAFStatus::PT:
                dump_ofs << "PT"
                         << "  ";
                break;
              case SAFStatus::DT_CHAIN_TEST:
                dump_ofs << "CT"
                         << "  ";
                break;
              case SAFStatus::CONFLICT_FREE:
                dump_ofs << "CF"
                         << "  ";
                break;
              default:
                LOG_ERROR("no such fault status");
            }
          } else {
            dump_ofs << "--"
                     << "  ";
          }
          auto fault_name = fault->GetSAFName();
          int find_idx = 0;
          while (fault_name.find('=', find_idx) != -1) {
						find_idx = fault_name.find('=', find_idx);
            fault_name.erase(find_idx, 2);
            if (find_idx != 0) {
							fault_name.insert(find_idx, 1, '/');
						}
						find_idx = fault_name.find('=', find_idx);
					}
          dump_ofs << fault_name << std::endl;
        }
      }
      dump_ofs.close();
      LOG_INFO("Dump eqv fault list: {}", saf_dump_path)
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Dump eqv fault list] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish dump eqv fault list")
    }

    void CASDFTShell::DumpPattern() {
      if(!atpg_engine_){
        LOG_ERROR("Need run atpg before dump pattern")
        return;
      }
			auto start = std::chrono::steady_clock::now();
      std::string dump_path;
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      CLI::App cli_app{"Dump Pattern."};
      cli_app.add_option("-o, --out", dump_path, "Dump path.");
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
      LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      // check args
      if (dump_path.empty()) {
        LOG_ERROR("Not specify pattern dump path")
        return;
      }
      LOG_INFO("{:-^55}", "Begin dump pattern")
      std::ofstream dump_ofs;
      if (access(dump_path.c_str(), F_OK) == -1) {
        mkdir(dump_path.c_str(), S_IRWXO | S_IRWXG | S_IRWXU);
      }
      std::string pat_dump_path = fmt::format("{}/{}.pat", dump_path, netlist_manager_.GetPrimNetlist()->GetTopModuleName());
      atpg_engine_->SetReportOption(false, false, false, false, false, debug_mode,
                                    r_detail_runtime, r_mem_usage, r_func_flow);
      atpg_engine_->DumpATPGPattern(pat_dump_path);
      LOG_INFO("Dump pattern: {}", pat_dump_path)
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Dump pattern] mem usage {}", MemUtil::GetMemUsage())
	    }
			auto end = std::chrono::steady_clock::now();
			auto duration = std::chrono::duration<double>(end - start);
			if (r_detail_runtime) {
				LOG_INFO("[REPORT DETAIL RUNTIME] [Dump pattern] cost: {:.3f}s", duration.count())
			}
			LOG_INFO("{:-^55}", "Finish dump pattern")
    }

    void CASDFTShell::RunLearning() {
      LOG_INFO("{:-^55}", "Begin run learning")
      auto start = std::chrono::steady_clock::now();
      if (!netlist_manager_.GetPrimNetlist()) {
        LOG_ERROR("ERROR:Need build primitive netlist before run learning")
        return ;
      }
      bool static_learning = false;
      bool recur_learning = false;
      int recur_learning_depth = 5;
      CLI::App cli_app{"Run learning."};
      cli_app.add_flag("-s,--static", static_learning,
                         "Run Static Learning.");
      cli_app.add_flag("-r,--recursive", recur_learning,
                         "Run Recursive Learning.");
      cli_app.add_option("--depth", recur_learning_depth,
                       "Recursive Learning depth.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      if (static_learning) {
        if (static_learning_ == nullptr) {
          static_learning_ = std::make_unique<ictest::StaticLearning>();
          static_learning_->SetReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
          static_learning_->SetupNetlist(netlist_manager_.GetPrimNetlist().get());
          // 分配空间，保存learning过程中每个gate的学习状态
          netlist_manager_.GetPrimNetlist()->SetGate2Status();
          // 执行static learning分析
          static_learning_->RunStaticLearning();
          auto end = std::chrono::steady_clock::now();
          auto duration = std::chrono::duration<double>(end - start);
          LOG_INFO("Run learning, cost: {:.3f}s", duration.count())
        } else {
          LOG_ERROR("ERROR:Already run learning");
          return;
        }
      } else if (recur_learning) {
        if (recur_learning_ == nullptr) {
          recur_learning_ = std::make_unique<ictest::RecursiveLearning>();
					recur_learning_->SetReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
          recur_learning_->Setup(netlist_manager_.GetPrimNetlist().get(), recur_learning_depth);
          // 执行static learning分析
          recur_learning_->RunRecursiveLearning();
          auto end = std::chrono::steady_clock::now();
          auto duration = std::chrono::duration<double>(end - start);
          LOG_INFO("Run recursive learning, cost: {:.3f}s", duration.count())
        } else {
          LOG_ERROR("ERROR:Already run learning");
          return;
        }
      }
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Run learning] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish run learning")
    }

    void CASDFTShell::CombLoopCheck() {
      LOG_INFO("{:-^55}", "Begin comb loop check")
      auto start = std::chrono::steady_clock::now();
      if (!netlist_manager_.GetPrimNetlist()) {
        LOG_ERROR("ERROR:Need build primitive netlist before comb loop check")
        return ;
      }
      CLI::App cli_app{"Comb loop check."};
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

			netlist_manager_.GetPrimNetlist()->SetCombLoopCheckReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      auto loop_recorder = netlist_manager_.GetPrimNetlist()->AnalyseCombFeedbackLoop();
      if (!loop_recorder.empty()) {
        LOG_INFO("Exist comb loop, size: {}", loop_recorder.size())
      } else {
        LOG_INFO("No comb loop")
      }
      auto end = std::chrono::steady_clock::now();
      auto duration = std::chrono::duration<double>(end - start);
      LOG_INFO("Comb loop check, cost: {:.3f}s", duration.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Comb loop check] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish comb loop check")
    }

    void CASDFTShell::RunGSim() {
      if (!netlist_manager_.GetPrimNetlist()) {
        LOG_ERROR("ERROR:Need build primitive netlist before run good simulation")
        return;
      }
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc before run good simulation")
        return;
      }
      if (pat_parser_ == nullptr) {
        LOG_ERROR("ERROR:Need add pattern before run good simulation")
        return;
      }
      CLI::App cli_app{"Run Good Sim option."};
      cli_app.add_flag("--report", report_gsim_, "Report good simulation or not.");
      cli_app.add_flag("--report_event_queue", report_event_queue_,
                         "Report event queue fun detail.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      if(!sim_engine_){
        BuildSimEngine();
      }
      if (!sim_engine_) {
        LOG_ERROR("ERROR:Build sim engine error")
        return;
      }

      sim_engine_->SetReportOption(report_event_queue_, report_gsim_, report_fsim_,
                                   debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      sim_engine_->RunGoodSimulation(pat_parser_->GetParallelPatternSet());
//      sim_engine_->RunProofsGoodSimulation(pat_parser_->GetParallelPatternSet());
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Good simulation] mem usage {}", MemUtil::GetMemUsage())
	    }
    }

    void CASDFTShell::RunFSim() {
      if (!netlist_manager_.GetPrimNetlist()) {
        LOG_ERROR("ERROR:Need build primitive netlist before run fault simulation")
        return;
      }
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc before run fault simulation")
        return;
      }
      if (pat_parser_ == nullptr) {
        LOG_ERROR("ERROR:Need add pattern before run fault simulation")
        return;
      }
      bool proofs = false;
      bool ffr = false;
      int thread_nums = 1;
      CLI::App cli_app{"Run Fault Sim option."};
      cli_app.add_flag("--proofs", proofs, "Run proofs simulator.");
      cli_app.add_option("--thread_nums", thread_nums, "Run multi thread basic simulator.");
      cli_app.add_flag("--ffr", ffr, "Run ffr simulator.Will not run ffr sim while --proofs is set");
      cli_app.add_flag("--report", report_fsim_, "Report fault sim result.");
      cli_app.add_flag("--report_event_queue", report_event_queue_,
                         "Report event queue fun detail.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      if (proofs && pattern_per_sim_ != 1) {
        LOG_ERROR("ERROR:--pattern_per_sim should be 1 while proofs option is set")
        return;
      }
      if (thread_nums != 1 && (proofs || ffr)) {
        LOG_ERROR("ERROR:multi thread sim should be basic sim(not proofs or ffr)")
        return;
      }
      if(!sim_engine_){
        BuildSimEngine();
      }
      if (!sim_engine_) {
        LOG_ERROR("ERROR:Build sim engine error")
        return;
      }
      auto report_faults = [&]() -> void {
				if (debug_mode) {
					for (int i = 0; i < saf_flist_->GetUncollapsedSAFs().size(); i++) {
						LOG_DEBUG("[DEBUG MODE] [FAULT SIM] fault: {} {}, idx: {}, status: {}",
											saf_flist_->GetUncollapsedSAFs()[i]->GetSAFName(),
											SAFType2Name[saf_flist_->GetUncollapsedSAFs()[i]->GetSAFType()], i,
											SAFStatus2Tmax[saf_flist_->GetUncollapsedSAFs()[i]->GetSAFStatus()])
					}
				}
      };
      report_gsim_ = false;

      sim_engine_->SetReportOption(report_event_queue_, report_gsim_, report_fsim_,
                                   debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      if (report_fsim_) {
        LOG_INFO("{:-^55}", fmt::format("{}Fault Simulation Statistics", proofs ? "Proofs ": ""))
        LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", "total_pat_nums", "dt faults", "coverage", "cost time");
      }
      if (proofs) {
        sim_engine_->RunProofsSAFSimulation(pat_parser_->GetSerialPatternSet(),
                                              saf_flist_->GetUncollapsedSAFs(), report_fsim_);
//          report_faults();
//          sim_engine_->RunSAFSimulation(pat_parser_->GetParallelPatternSet(),
//                                        saf_flist_->GetUncollapsedSAFs(), true);
//          report_faults();
      } else if (ffr) {
        sim_engine_->RunSAFSimulation(pat_parser_->GetParallelPatternSet(),
                                            saf_flist_->GetUncollapsedSAFs(), report_fsim_,
                                            nullptr, ffr);
      } else {
        sim_engine_->SetSimThread(thread_nums);
        sim_engine_->RunSAFSimulation(pat_parser_->GetParallelPatternSet(),
                                      saf_flist_->GetUncollapsedSAFs(), report_fsim_);
      }
//        if (report_fsim_) {
//          LOG_INFO("{:-^55}", "Fault Simulation Statistics")
//          LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", "total_pat_nums", "dt faults", "coverage", "cost time");
//          auto fsim_record = sim_engine_->GetFSimRecord();
//          for (int i = 0; i < fsim_record.size(); i += 4) {
//            LOG_INFO("{0:^15}{1:^15}{2:^15}{3:^15}", fsim_record[i + 0].second, fsim_record[i + 1].second,
//                     fsim_record[i + 2].second, fsim_record[i + 3].second)
//          }
//        }
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Fault simulation ]mem usage {}", MemUtil::GetMemUsage())
	    }
    }

    void CASDFTShell::DumpSCOAP() {
      if(!netlist_manager_.GetPrimNetlist()){
        LOG_ERROR("Need read vy before dump scoap")
        return;
      }
      auto start = std::chrono::steady_clock::now();
      std::string dump_path;
      bool cop = false;
      CLI::App cli_app{"Dump SCOAP."};
      cli_app.add_option("--out", dump_path, "Dump path.");
      cli_app.add_flag("--COP", cop, "Dump COP.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
			cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
			cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report function flow or not.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      // check args
      if (dump_path.empty()) {
        LOG_ERROR("Not specify pattern dump path")
        return;
      }
      LOG_INFO("{:-^55}", "Begin dump scoap")
      std::ofstream dump_ofs;
      if (access(dump_path.c_str(), F_OK) == -1) {
        mkdir(dump_path.c_str(), S_IRWXO | S_IRWXG | S_IRWXU);
      }
      std::string scoap_dump_path;
      if (cop) {
        scoap_dump_path = fmt::format("{}/{}_cop.txt", dump_path, netlist_manager_.GetPrimNetlist()->GetTopModuleName());
      } else {
        scoap_dump_path = fmt::format("{}/{}_scoap.txt", dump_path, netlist_manager_.GetPrimNetlist()->GetTopModuleName());
      }
			netlist_manager_.GetPrimNetlist()->SetSCOAPReportOption(debug_mode, r_detail_runtime, r_mem_usage, r_func_flow);
      netlist_manager_.GetPrimNetlist()->DumpSCOAP(scoap_dump_path, cop);
      auto end = std::chrono::steady_clock::now();
      auto duration = std::chrono::duration<double>(end - start);
      LOG_INFO("Dump SCOAP: {}, cost: {:.3f}s", scoap_dump_path, duration.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Dump SCOAP or COP] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish dump scoap")
    }

    void CASDFTShell::DumpStil() {
      LOG_INFO("{:-^55}", "Begin dump stil")
      auto start = std::chrono::steady_clock::now();
      std::string stil_path;
      bool cop = false;
      CLI::App cli_app{"Dump STIL."};
      cli_app.add_option("-o, --out", stil_path, "Dump path.");
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

      auto *stil_gen = new ictest::STILGenerator();
      if (netlist_manager_.GetPrimNetlist() == nullptr) {
        LOG_ERROR("ERROR:Need build primitive netlist before dump stil")
        return;
      }
      if (stil_parser_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc before dump stil")
        return;
      }
      if (option_->pattern_source_ == "internal") {
        LOG_ASSERT(!atpg_engine_->GetPatternParser()->GetSerialPatternSet().empty(),
                   "ERROR: internal pattern is empty")
        stil_gen->Setup(netlist_manager_.GetPrimNetlist().get(), stil_parser_.get(),
                        atpg_engine_->GetPatternParser()->GetSerialPatternSet());
      } else {
        LOG_ASSERT(!pat_parser_->GetSerialPatternSet().empty(),
                   "ERROR: external pattern is empty")
        stil_gen->Setup(netlist_manager_.GetPrimNetlist().get(), stil_parser_.get(),
                        pat_parser_->GetSerialPatternSet());
      }

      stil_gen->SetOutputPath(stil_path);
      stil_gen->GenerateSTIL();
      delete stil_gen;
      auto end = std::chrono::steady_clock::now();
      auto duration = std::chrono::duration<double>(end - start);
      LOG_INFO("Dump Stil: {}, cost: {:.3f}s", stil_path, duration.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Dump STIL] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish dump stil")
    }

    void CASDFTShell::PatternCompaction() {
      if(!netlist_manager_.GetPrimNetlist()){
        LOG_ERROR("Need read vy before pattern compaction.")
        return;
      }
      if (drc_ == nullptr) {
        LOG_ERROR("ERROR:Need run drc")
        return;
      }
      auto start = std::chrono::steady_clock::now();
      std::string pattern_out_path;
      bool debug_mode = false;
      bool r_detail_runtime = false;
      bool r_mem_usage = false;
      bool r_func_flow = false;
      CLI::App cli_app{"Pattern Compaction."};
      cli_app.add_option("-o, --out", pattern_out_path, "Dump path.");
      cli_app.add_flag("--report_detail_runtime", r_detail_runtime, "report detail runtime or not.");
      cli_app.add_flag("--report_mem_usage", r_mem_usage, "report mem usage or not.");
      cli_app.add_flag("--function_flow", r_func_flow, "report mem usage or not.");
      cli_app.add_flag("--debug_mode", debug_mode, "debug mode.");
      cli_app.parse(line_, true);
      if (debug_mode) {
	      SET_LOG_LEVEL(spdlog::level::level_enum::debug)
      }
			LOG_TRACE("[TRACE] debug_mode: {}, report_detail_runtime: {}, report_mem_usage: {}, function_flow: {}",
								debug_mode, r_detail_runtime, r_mem_usage, r_func_flow)

	    if (!pat_parser_) {
		    LOG_ERROR("ERROR:should add_pattern first")
		    return;
	    }
	    if (option_->pattern_source_ != "external") {
		    LOG_ERROR("ERROR:pattern should be external")
		    return;
	    }
      if (pattern_per_sim_ != 1) {
        LOG_ERROR("ERROR:--pattern_per_sim should be 1")
        return;
      }
	    if (!saf_flist_ || saf_flist_->GetUncollapsedSAFs().empty()) {
		    LOG_ERROR("ERROR:should add_fault first")
		    return;
	    }
      if(!sim_engine_){
        BuildSimEngine();
      }
      if (!sim_engine_) {
        LOG_ERROR("ERROR:Build sim engine error")
        return;
      }

      // check args
      if (pattern_out_path.empty()) {
        LOG_ERROR("Not specify pattern output path")
        return;
      }
      LOG_INFO("{:-^55}", "Begin pattern compaction")
      if (access(pattern_out_path.c_str(), F_OK) == -1) {
        mkdir(pattern_out_path.c_str(), S_IRWXO | S_IRWXG | S_IRWXU);
      }
	    std::string dump_path = fmt::format("{}/{}_compacted.pat",
                                          pattern_out_path,
                                          netlist_manager_.GetPrimNetlist()->GetTopModuleName());
      sim_engine_->SetReportOption(false, false, false, false,
																	 r_detail_runtime, r_mem_usage, r_func_flow);
      auto pat2ignore = sim_engine_->RunPatternCompaction(pat_parser_->GetParallelPatternSet(),
                                    saf_flist_->GetUncollapsedSAFs());
      pat_parser_->SetReportOption(r_detail_runtime, r_mem_usage, r_func_flow);
      pat_parser_->DumpPatternFile(dump_path, pat2ignore);
      auto end = std::chrono::steady_clock::now();
      auto duration = std::chrono::duration<double>(end - start);
      LOG_INFO("Dump Compacted Pattern to {}, cost: {:.3f}s", dump_path, duration.count())
	    if (r_mem_usage) {
		    LOG_INFO("[REPORT MEM USAGE] [Dump compacted pattern] mem usage {}", MemUtil::GetMemUsage())
	    }
      LOG_INFO("{:-^55}", "Finish pattern compaction")
    }

    void CASDFTShell::SysCall(){
      std::string params = iss_.str();
      auto cmd_pos=params.find(op_);
      std::string_view cmd_line(params.data()+cmd_pos+op_.size());
      if (system(cmd_line.data()) == -1) {
        LOG_ERROR(strerror(errno))
      }
    }

    void CASDFTShell::Dofile() {
      std::string file_path;
      iss_ >> file_path;
      if (!std::filesystem::exists(file_path)) {
        LOG_ERROR("File {} not exist ")
        return;
      } else {
        std::ifstream ifs(file_path);
        if (!ifs.is_open()) {
          LOG_ERROR("Failed to open file {} ", file_path)
          return;
        }
        std::string token;
        while (getline(ifs, token)) {
          RunCMD(token);
        }
      }
    }

    void CASDFTShell::RunCMD(const std::string &line) {
      line_ = line;
      if (auto pos = line_.find('#'); pos != std::string::npos) {
        line_.resize(pos);
      }
      op_.clear();
      iss_.clear();
      iss_.str(line_);
      // 获取执行指令
      iss_ >> op_;
      // 空行
      if (op_.empty()) {
      } else if (op_ == "quit" || op_ == "exit") {
        quit_ = true;
        return;
      } else if (auto it = cmd_mapping_.find(op_); it != cmd_mapping_.end()) {
        LOG_INFO("[CMD]  {}",line_)
        Call(*it);
      } else {
        // 不存在的指令
        LOG_ERROR("ERROR: not support command {}", line_)
      }
    }

    void CASDFTShell::ls() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::cd() {
      size_t ptr = 0;
      for (; ptr + 1 < line_.size(); ptr++) {
        if (line_[ptr] == 'c' && line_[ptr + 1] == 'd') {
          ptr = ptr + 2;
          break;
        }
      }

      while (ptr < line_.size() && line_[ptr] == ' ') {
        ptr++;
      }

      if (chdir(line_.data() + ptr) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::pwd() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }
    void CASDFTShell::rm() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::cat() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::head() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::tail() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::clear() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::echo() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::which() {
      if (system(line_.data()) == -1) {
        LOG_ERROR( strerror(errno))
      }
    }

    void CASDFTShell::Call(const std::pair<std::string, std::function<void()>> &methord) {
      try {
        auto begin = std::chrono::steady_clock::now();
        methord.second();
        auto end = std::chrono::steady_clock::now();
        std::chrono::duration<double> duration =
                (std::chrono::steady_clock::now() - begin);
        auto time = duration.count();
        auto curr_cmd_line = iss_.str();
        history_.emplace_back(curr_cmd_line);
        perf_history_[curr_cmd_line] = {methord.first, time};
        m_time_second_ +=duration.count();
      } catch (const std::exception &e) {
        LOG_ERROR(e.what())
        LOG_ERROR("Unknow exception happened,system exit")
        exit(1);
      } catch (...) {
        LOG_ERROR("Unknow exception happened,system exit")
        exit(1);
      }
    }

    void CASDFTShell::DumpHistory() {
      std::string params = iss_.str();
      std::string path;
      CLI::App cli_app{"Dump history."};
      cli_app.add_option("-p,--path", path, "dump_path");
      CLI11_SHELL_PARSE(cli_app, params, true);
      DoDumpHistory(path);
    }

    void CASDFTShell::DoDumpHistory(const std::string &path) {
      auto dump = [this](std::ostream &os) {
          for (auto &history: history_) {
            os << history << '\n';
          }
          return true;
      };
      OpenAndWrite(path, dump);
    }

    bool CASDFTShell::OpenAndWrite(
            const std::filesystem::path& file_path,
            const std::function<bool(std::ostream& os)>& writter, std::_Ios_Openmode write_mode)noexcept {
      if (!std::filesystem::exists(file_path.parent_path())) {
        if (!std::filesystem::create_directories(file_path.parent_path())) {
          LOG_ERROR("Failed to create directory: {}",
                    file_path.parent_path().string())
          return false;
        }
      }
      std::ofstream output_file_stream(file_path,write_mode);
      if (!output_file_stream.is_open() || !output_file_stream.good()) {
        LOG_ERROR("Failed to open the file: {}", file_path.string())
        return false;
      }
      try {
        if (!writter(output_file_stream)) {
          return false;
        }
      } catch (const std::runtime_error& e) {
        LOG_ERROR("Err caused by: {}", e.what())
        return false;
      }
      output_file_stream.flush();
      output_file_stream.close();
      if (output_file_stream.fail()) {
        LOG_ERROR("Failed to write to the file: {}", file_path.string())
        return false;
      }
      LOG_INFO("Write file to : {} succeed", file_path.string())
      return true;
    }

    void CASDFTShell::TestSimValPerf() {

      std::random_device rd;
      std::mt19937_64 eng(rd());
      std::uniform_int_distribution<uint64_t> distr(0, std::numeric_limits<uint64_t>::max());
      const int num_random_numbers = 100000000;
      const int test_times=1;
      std::vector<val64_t> random_numbers;
      random_numbers.reserve(num_random_numbers);
      for (int i = 0; i < num_random_numbers; ++i) {
        random_numbers.emplace_back(distr(eng), distr(eng));
      }

      auto and_check=[](val64_t first,val64_t second,val64_t ret){
        for(int i=0;i<64;++i){
          char a=first.ToChar(i);
          char b=second.ToChar(i);
          char c=ret.ToChar(i);
          if(a=='0' || b=='0'){
            return c=='0';
          }
          if(a=='1' && b=='1'){
            return c=='1';
          }
          return c=='X';
        }
        return false;
      };
      auto or_check=[](val64_t first,val64_t second,val64_t ret){
          for(int i=0;i<64;++i){
            char a=first.ToChar(i);
            char b=second.ToChar(i);
            char c=ret.ToChar(i);
            if(a=='0' && b=='0'){
              return c=='0';
            }
            if(a=='1' || b=='1'){
              return c=='1';
            }
            return c=='X';
          }
          return false;
      };
      auto xor_check=[](val64_t first,val64_t second,val64_t ret){
          for(int i=0;i<64;++i){
            char a=first.ToChar(i);
            char b=second.ToChar(i);
            char c=ret.ToChar(i);
            if(a=='X' || a=='Z' || b=='X' || b=='Z'){
              return c=='X';
            }
            if(a!=b){
              return c=='1';
            }else{
              return c=='0';
            }
          }
          return false;
      };
      auto not_check=[](val64_t first,val64_t ret){
          for(int i=0;i<64;++i){
            char a=first.ToChar(i);
            char c=ret.ToChar(i);
            if(a=='X' || a=='Z'){
              return c=='X';
            }
            if(a=='0'){
              return c=='1';
            }else{
              return c=='0';
            }
          }
          return false;
      };

      LOG_INFO("Correctness test......")
      LOG_INFO("Logic AND test")
      for(int  i=0;i<test_times;++i){
        auto first = val64_t (distr(eng), distr(eng));
        auto second = val64_t (distr(eng), distr(eng));
        auto ret = second.MaskToX(second.GetBitZPos()) & first.MaskToX(first.GetBitZPos());
        LOG_INFO("\nOP1 {} \nOP2 {} \nRET {}\n",first.ToString(),second.ToString(),ret.ToString())
        auto pass=and_check(first,second,ret);
        if(pass){
          LOG_INFO("AND operator test pass\n")
        }else{
          LOG_ERROR("AND operator test fail\n")
        }
      }
      LOG_INFO("Correctness test......")
      LOG_INFO("Logic OR test")
      for(int  i=0;i<test_times;++i){
        auto first = val64_t (distr(eng), distr(eng));
        auto second = val64_t (distr(eng), distr(eng));
        auto ret = second.MaskToX(second.GetBitZPos()) | first.MaskToX(first.GetBitZPos());
        LOG_INFO("\nOP1 {} \nOP2 {} \nRET {}\n",first.ToString(),second.ToString(),ret.ToString())
        auto pass=or_check(first,second,ret);
        if(pass){
          LOG_INFO("OR operator test pass\n")
        }else{
          LOG_ERROR("OR operator test fail\n")
        }
      }

      LOG_INFO("Correctness test......")
      LOG_INFO("Logic Not test")
      for(int  i=0;i<test_times;++i){
        auto first = val64_t (distr(eng), distr(eng));
        auto ret=~(first.MaskToX(first.GetBitZPos()));
        LOG_INFO("\nOP1 {} \nRET {}\n",first.ToString(),ret.ToString())
        auto pass=not_check(first,ret);
        if(pass){
          LOG_INFO("Not operator test pass\n")
        }else{
          LOG_ERROR("Not operator test fail\n")
        }
      }

      LOG_INFO("Correctness test......")
      LOG_INFO("Logic XOR test")
      for(int  i=0;i<test_times;++i){
        auto first = val64_t (distr(eng), distr(eng));
        auto second = val64_t (distr(eng), distr(eng));
        auto ret = second.MaskToX(second.GetBitZPos()) ^ first.MaskToX(first.GetBitZPos());
        LOG_INFO("\n"
                 "OP1 {} \nOP2 {} \nRET {}",first.ToString(),second.ToString(),ret.ToString())
        auto pass=xor_check(first,second,ret);
        if(pass){
          LOG_INFO("XOR operator test pass\n")
        }else{
          LOG_ERROR("XOR operator test fail\n")
        }
      }

      auto temp = random_numbers;
      //and
      size_t len = random_numbers.size();
      for (int i = 1; i < len; ++i) {
        auto first = temp[i - 1];
        auto second = temp[i];
        temp[i - 1] = second.MaskToX(second.GetBitZPos()) & first.MaskToX(first.GetBitZPos());
      }
      temp = random_numbers;
      auto start_and = std::chrono::high_resolution_clock::now();
      for (int i = 1; i < len; ++i) {
        auto first = temp[i - 1];
        auto second = temp[i];
        temp[i - 1] = second.MaskToX(second.GetBitZPos()) & first.MaskToX(first.GetBitZPos());
      }
      auto end_and = std::chrono::high_resolution_clock::now();
      std::chrono::microseconds duration = std::chrono::duration_cast<std::chrono::microseconds>(end_and - start_and);
      LOG_INFO("{} times {} operator cost time {} ms\n", num_random_numbers, "&", duration.count()/1000)
      temp = random_numbers;
      auto start = std::chrono::high_resolution_clock::now();
      for (int i = 1; i < len; ++i) {
        auto first = temp[i - 1];
        auto second = temp[i];
        temp[i - 1] = second.MaskToX(second.GetBitZPos()) | first.MaskToX(first.GetBitZPos());
      }
      auto end = std::chrono::high_resolution_clock::now();
      duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
      LOG_INFO("{} times {} operator cost time {} ms\n", num_random_numbers, "|", duration.count()/1000)
      temp = random_numbers;
      start = std::chrono::high_resolution_clock::now();
      for (int i = 0; i < len; ++i) {
        temp[i] = ~(temp[i].MaskToX(temp[i].GetBitZPos()));
      }
      end = std::chrono::high_resolution_clock::now();
      duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
      LOG_INFO("{} times {} operator cost time {} ms\n", num_random_numbers, "~", duration.count()/1000)
      temp = random_numbers;
      start = std::chrono::high_resolution_clock::now();
      for (int i = 1; i < len; ++i) {
        auto first = temp[i - 1];
        auto second = temp[i];
        temp[i - 1] = second.MaskToX(second.GetBitZPos()) ^ first.MaskToX(first.GetBitZPos());
      }
      end = std::chrono::high_resolution_clock::now();
      duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
      LOG_INFO("{} times {} operator cost time {} ms\n", num_random_numbers, "^", duration.count()/1000)
    }
}  // namespace ictest