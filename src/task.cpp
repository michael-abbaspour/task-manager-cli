#include "task_manager/task.hpp"
#include <chrono>
#include <cstdint>
#include <optional>

namespace task_manager {

using json = nlohmann::json;
using Clock = std::chrono::system_clock;

static std::string status_to_string(Status status) {
  switch (status) {
  case Status::Pending:
    return "pending";
  case Status::InProgress:
    return "in_progress";
  case Status::Complete:
    return "complete";
  }
  return "pending"; // fallback
}

static Status string_to_status(const std::string &s) {
  if (s == "pending") {
    return Status::Pending;
  }
  if (s == "in_progress") {
    return Status::InProgress;
  }
  if (s == "complete") {
    return Status::Complete;
  }
  return Status::Pending; // fallback
}

static std::int64_t time_point_to_epoch_ms(const Clock::time_point &tp) {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             tp.time_since_epoch())
      .count();
}

static Clock::time_point epoch_ms_to_time_point(std::int64_t ms) {
  return Clock::time_point(std::chrono::milliseconds(ms));
}

void to_json(nlohmann::json &j, const Task &task) {
  j = json{{"id", task.id},
           {"title", task.title},
           {"status", status_to_string(task.status)},
           {"updated_at", time_point_to_epoch_ms(task.updated_at)}};

  if (task.description) {
    j["description"] = *task.description;
  } else {
    j["description"] = nullptr;
  }

  if (task.created_at) {
    j["created_at"] = time_point_to_epoch_ms(*task.created_at);
  } else {
    j["created_at"] = nullptr;
  }
}

void from_json(const nlohmann::json &j, Task &task) {
  task.id = j.at("id").get<int>();
  task.title = j.at("title").get<std::string>();

  if (j.contains("description") && !j.at("description").is_null()) {
    task.description = j.at("description").get<std::string>();
  } else {
    task.description.reset();
  }

  task.status = string_to_status(j.at("status").get<std::string>());

  // `created_at` is an optional field/property
  if (j.contains("created_at") && !j.at("created_at").is_null()) {
    task.created_at =
        epoch_ms_to_time_point(j.at("created_at").get<std::int64_t>());
  } else {
    task.created_at.reset();
  }

  // `updated_at` is non-optional
  task.updated_at =
      epoch_ms_to_time_point(j.at("updated_at").get<std::int64_t>());
}

}; // namespace task_manager
