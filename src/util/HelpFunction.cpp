// SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
// SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
// SPDX-License-Identifier: LGPL-v3
#include "util/HelpFunction.h"
#include "json.hpp"
#include "util/Log.h"
namespace ictest{

    bool OpenAndWrite(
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

    void FlattenJson(const nlohmann::ordered_json &source, std::string &result, const std::string &joint) {
      for (auto it = source.begin(); it != source.end(); ++it) {
        if (it->is_object()) {
          FlattenJson(it.value(), result, it.key() + joint);
        } else {
          if (it->is_string()) {
            result += fmt::format("{:<33}:    {:<}\n", it.key(), it->get<std::string>());
          } else {
            result += fmt::format("{:<33}:    {:<}\n", it.key(), it.value().dump());
          }
        }
      }
    }
}