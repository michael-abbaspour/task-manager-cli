#include "task_manager/task.hpp"
#include "task_manager/task_repository.hpp"
#include <iostream>

using namespace task_manager;

static void print_usage() {
  std::cout << "Usage:\n"
            << "  task_cli list [--status|-s "
               "<pending|in_progress|complete>]\n"
            << "  task_cli add <title> [description]\n"
            << "  task_cli done <id>\n"
            << "  task_cli delete <id>\n"
            << "  task_cli status <id> <pending|in_progress|complete>\n";
}

static bool colors_enabled() {
  // If NO_COLOR is set, disable colors.
  // May add a `--no-color` later.
  return std::getenv("NO_COLOR") == nullptr;
}

static const char *ansi_for_status(Status s) {
  // Pending: yellow, InProgress: blue, Complete: green
  switch (s) {
  case Status::Pending:
    return "\033[33m";
  case Status::InProgress:
    return "\033[34m";
  case Status::Complete:
    return "\033[32m";
  }
  return "\033[0m";
}

static const char *ansi_reset() { return "\033[0m"; }

static bool parse_status_cli(std::string s, Status &out) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });

  if (s == "pending") {
    out = Status::Pending;
    return true;
  }
  if (s == "in_progress" || s == "inprogress") {
    out = Status::InProgress;
    return true;
  }
  if (s == "complete" || s == "done") {
    out = Status::Complete;
    return true;
  }
  return false;
}

static const char *status_to_label(Status status) {
  switch (status) {
  case Status::Pending:
    return "PENDING";
  case Status::InProgress:
    return "IN_PROGRESS";
  case Status::Complete:
    return "COMPLETE";
  }
  return "UNKNOWN";
}

static void print_time(const std::chrono::system_clock::time_point &tp) {
  using Clock = std::chrono::system_clock;

  std::time_t tt = Clock::to_time_t(tp);
  std::tm tm{};

#if defined(_WIN32)
  localtime_s(&tm, &tt);
#else
  localtime_r(&tt, &tm);
#endif
  std::cout << std::put_time(&tm, "%m-%d-%Y %H:%M");
}

int main(int argc, char **argv) {
  // Default storage relative to the project's root directory
  std::string storage_path = "./data/tasks.array.json";

  TaskRepository repo(storage_path);

  if (argc < 2) {
    print_usage();
    return 1;
  }

  std::string command = argv[1];

  // ----------------
  // List
  // ----------------
  if (command == "list") {
    // TaskQuery allows us to parse options for the list.
    TaskQuery query{};

    for (int i = 2; i < argc; i++) {
      std::string arg = argv[i];

      if (arg == "--status" || arg == "-s") {
        if (i + 1 >= argc) {
          std::cerr << "Error: --status requires a value.\n";
          return 1;
        }
        Status s{};
        if (!parse_status_cli(argv[i + 1], s)) {
          std::cerr << "Error: invalid status '" << argv[i + 1]
                    << "'. Use: pending, in_progress, complete\n";
          return 1;
        }
        query.status = s;
        i++; // Consumes the value
      } else {
        std::cerr << "Error: unknown option for list: " << arg << "\n";
        print_usage();
        return 1;
      }
    }

    const auto results = repo.query_tasks(query);

    if (results.empty()) {
      if (query.status) {
        std::cout << "No tasks matching the requested filter.\n";
      } else {
        std::cout << "No tasks.\n";
      }
      return 0;
    }

    const bool use_color = colors_enabled();

    for (const Task *tp : results) {
      const Task &task = *tp;

      std::cout << "[" << task.id << "] ";

      if (use_color) {
        std::cout << ansi_for_status(task.status);
      }
      std::cout << "[" << status_to_label(task.status) << "]";
      if (use_color) {
        std::cout << ansi_reset();
      }

      // Title
      std::cout << " " << task.title;

      // Description
      if (task.description && !task.description->empty()) {
        std::cout << " - " << *task.description;
      }

      // Updated_at
      std::cout << "\n  updated_at: ";
      print_time(task.updated_at);

      // Created_at
      if (task.created_at) {
        std::cout << " | created_at: ";
        print_time(*task.created_at);
      }

      std::cout << "\n";
    }

    // ----------------
    // Add
    // ----------------
  } else if (command == "add") {
    if (argc < 3) {
      std::cerr << "Error: title is required.\n";
      print_usage();
      return 1;
    }

    std::string title = argv[2];
    std::string description;
    if (argc >= 4) {
      description = argv[3];
    }

    Task task = repo.add_task(title, description);
    std::cout << "Added task [" << task.id << "] "
              << "[" << status_to_label(task.status) << "] " << task.title
              << "\n";

    // ----------------
    // Done (alias for Complete)
    // ----------------
  } else if (command == "done") {
    if (argc < 3) {
      std::cerr << "Error: id is required.\n";
      print_usage();
      return 1;
    }

    int id = std::stoi(argv[2]);
    if (repo.mark_task_complete(id)) {
      std::cout << "Marked task " << id << " as complete.\n";
    } else {
      std::cerr << "Task with id " << id << " not found.\n";
      return 1;
    }

    // ----------------
    // Status
    // ----------------
  } else if (command == "status") {
    if (argc < 4) {
      std::cerr << "Error: id and status are required.\n";
      print_usage();
      return 1;
    }

    int id = std::stoi(argv[2]);
    const std::string status_string = argv[3];

    if (!repo.set_status(id, status_string)) {
      std::cerr << "Invalid task id or status value.\n"
                << "Valid statuses: pending, in_progress, complete\n";
      return 1;
    }

    std::cout << "Updated task " << id << " status to " << status_string
              << ".\n";

    // ----------------
    // Delete
    // ----------------
  } else if (command == "delete") {
    if (argc < 3) {
      std::cerr << "Error: id is required.\n";
      print_usage();
      return 1;
    }

    int id = std::stoi(argv[2]);
    if (repo.remove_task(id)) {
      std::cout << "Deleted task " << id << ".\n";
    } else {
      std::cerr << "Task with id " << id << " not found.\n";
      return 1;
    }

  } else {
    std::cerr << "Unknown command: " << command << "\n";
    print_usage();
    return 1;
  }
  return 0;
}
