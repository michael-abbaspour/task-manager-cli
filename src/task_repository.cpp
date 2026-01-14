#include "task_manager/task_repository.hpp"
#include "task_manager/task.hpp"
#include <cctype>
#include <chrono>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace {
using task_manager::Status;

bool parse_status_string(const std::string &str, Status &out) {
  std::string v;
  v.reserve(str.size());
  for (char c : str) {
    v.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }

  if (v == "pending") {
    out = Status::Pending;
    return true;
  }

  if (v == "in_progress" || v == "inprogress") {
    out = Status::InProgress;
    return true;
  }

  if (v == "complete" || v == "done") {
    out = Status::Complete;
    return true;
  }
  return false;
}

}; // namespace

namespace task_manager {

using json = nlohmann::json;
using Clock = std::chrono::system_clock;

TaskRepository::TaskRepository(std::string storage_path)
    : storage_path_(std::move(storage_path)) {
  load_from_file();
  recompute_next_id();
}

std::vector<const Task *>
TaskRepository::query_tasks(const TaskQuery &query) const {
  std::vector<const Task *> results;
  results.reserve(tasks_.size());

  for (const auto &task : tasks_) {
    if (query.status && task.status != *query.status) {
      continue;
    }
    // Future: date filters here (created_after/before, updated_after/before)

    results.push_back(&task);
  }

  return results;
}

Task TaskRepository::add_task(const std::string &title,
                              const std::string &description) {
  Task task{};

  task.id = next_id_++;
  task.title = title;
  if (!description.empty()) {
    task.description = description;
  }
  task.status = Status::Pending;

  auto time_now = Clock::now();
  task.created_at = time_now;
  task.updated_at = time_now;

  tasks_.push_back(task);
  save_to_file();

  return task;
}

const std::vector<Task> &TaskRepository::list_tasks() const noexcept {
  return tasks_;
}

bool TaskRepository::set_status(int id, Status status) {
  for (auto &task : tasks_) {
    if (task.id == id) {
      if (task.status != status) {
        task.status = status;
        task.updated_at = Clock::now();
        save_to_file();
      }
      return true;
    }
  }
  return false;
}

bool TaskRepository::set_status(int id, const std::string &status_string) {
  Status status{};
  if (!parse_status_string(status_string, status)) {
    return false; // invalid status string
  }
  return set_status(id, status);
}

bool TaskRepository::mark_task_complete(int id) {
  return set_status(id, Status::Complete);
}

bool TaskRepository::remove_task(int id) {
  auto it = std::remove_if(tasks_.begin(), tasks_.end(),
                           [id](const Task &task) { return task.id == id; });
  if (it == tasks_.end()) {
    return false;
  }

  tasks_.erase(it, tasks_.end());
  save_to_file();

  return true;
}

void TaskRepository::save() const { save_to_file(); }

void TaskRepository::load() {
  load_from_file();
  recompute_next_id();
}

void TaskRepository::load_from_file() {
  std::ifstream in(storage_path_);
  if (!in.is_open()) {
    // File does not exist yet: start empty
    tasks_.clear();
    return;
  }

  json j;
  in >> j;
  in.close();

  tasks_.clear();
  if (j.is_array()) {
    tasks_ = j.get<std::vector<Task>>();
  } else {
    // If the format is wrong, we could potentially throw an exception. But for
    // now we will treat it as empty.
    tasks_.clear();
  }
}

void TaskRepository::save_to_file() const {
  json j = tasks_;

  std::ofstream out(storage_path_, std::ios::trunc);
  if (!out.is_open()) {
    throw std::runtime_error("Failed to open storage file: " + storage_path_);
  }

  out << j.dump(2);
  out.close();
}

void TaskRepository::recompute_next_id() {
  int max_id = 0;
  for (const auto &task : tasks_) {
    if (task.id > max_id) {
      max_id = task.id;
    }
  }
  next_id_ = max_id + 1;
}

}; // namespace task_manager
