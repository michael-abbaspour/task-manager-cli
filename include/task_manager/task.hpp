/**
 * @file task.hpp
 * @brief Declaration(s) for tasks.
 */

#pragma once

#include <chrono>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace task_manager {

enum class Status { Pending, InProgress, Complete };

struct Task {
  int id{};
  std::string title;
  std::optional<std::string> description;
  Status status{Status::Pending};
  std::optional<std::chrono::system_clock::time_point> created_at;
  std::chrono::system_clock::time_point updated_at;
};

// JSON (de)serialization helpers for Task
void to_json(nlohmann::json &j, const Task &task);
void from_json(const nlohmann::json &j, Task &task);

}; // namespace task_manager
