/**
 * @file task_repository.hpp
 * @brief Task repository declaration(s).
 */

#pragma once

#include "task_manager/task.hpp"
#include <optional>
#include <string>
#include <vector>

namespace task_manager {

struct TaskQuery {
  std::optional<Status> status;
  // Potential future implementation:
  // std::optional<std::chrono::system_clock::time_point> created_after;
  // std::optional<std::chrono::system_clock::time_point> created_before;
  // std::optional<std::chrono::system_clock::time_point> updated_after;
  // std::optional<std::chrono::system_clock::time_point> updated_before;
};

class TaskRepository {
public:
  explicit TaskRepository(std::string storage_path);

  // Query interface (returns pointers into internal storage)
  std::vector<const Task *> query_tasks(const TaskQuery &query) const;

  // Create a new task; status = Pending, timestamps set to now
  Task add_task(const std::string &title, const std::string &description = "");

  // Read-only view of all the tasks
  const std::vector<Task> &list_tasks() const noexcept;

  // Set an explicit status
  bool set_status(int id, Status status);
  // Convenience overload for higher layers (CLI, UI, etc.)
  bool set_status(int id, const std::string &status_string);

  // Mark a task as Complete (also updated `updated_at`)
  bool mark_task_complete(int id);

  // Remove a task entirely
  bool remove_task(int id);

  // Explicit persist / reload (usually not needed if we auto-save on change)
  void save() const;
  void load();

private:
  std::string storage_path_;
  std::vector<Task> tasks_;
  int next_id_{1};

  void load_from_file();
  void save_to_file() const;
  void recompute_next_id();
};

} // namespace task_manager
