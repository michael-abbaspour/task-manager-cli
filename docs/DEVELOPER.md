# Developer

This document goes through this application's architecture, code, and design decisions.

## High-Level Architecture

This application is structured as a layered CLI application:


| CLI (main.cpp) |
| --- |
| - Argument parsing  |
| - Output formatting |

| Domain/Service (TaskRepository) |
| --- |
| - Business rules |
| - Persistence |
| - Filtering |

| Domain Model (Task, Status) |
| --- |
| - Strong typing |
| - Serialization |


### Design Goal(s)

- Strongly typed domain logic (ex: `Status`, `Task`)
- Minimal logic in the CLI layer
- Centralized persistence and invariants
- Easily extensible (ex: filters, dates, UI, tests)

## Core Domain Types

### Status

```cpp
enum class Status {
    Pending,
    InProgress,
    Complete
};
```

- Represents the lifecycle
- Used everywhere except CLI input parsing
- Serialized to JSON as a string (ex: "pending", "complete", etc.)

### Task

```cpp
struct Task {
  int id{};
  std::string title;
  std::optional<std::string> description;
  Status status{Status::Pending};
  std::optional<std::chrono::system_clock::time_point> created_at;
  std::chrono::system_clock::time_point updated_at;
};
```

**Invariants**
- `updated_at` is always set
- `created_at` is set on creation, optional for forward compatibility
- `status` is always valid (`enum class`)

## Persistence and Serialization

### Storage

#### JSON Storage

- Tasks are stored as an array in `tasks.array.json`
- Location is the current working directory
- JSON format uses epoch milliseconds (UTC) for timestamps

### Serialization Functions

Defined in `task.cpp`:

```cpp
void to_json(nlohmann::json &j, const Task &task);
void from_json(const nlohmann::json &j, Task &task);
```

Design notes:
- Uses string <-> enum mapping for `Status`
- Uses `int64_t` epoch milliseconds for timestamps
- JSON `null` maps to `std::optional::reset()`

## Repository Layer

### TaskRepository

The TaskRepository class is the single source of truth for:
- Task creation
- Status transitions
- Persistence
- Filtering

```cpp
class TaskRepository {
public:
  explicit TaskRepository(std::string storage_path);

  std::vector<const Task *> query_tasks(const TaskQuery &query) const;

  Task add_task(const std::string &title, const std::string &description = "");

  const std::vector<Task> &list_tasks() const noexcept;

  bool set_status(int id, Status status);
  bool set_status(int id, const std::string &status_string);

  bool mark_task_complete(int id);

  bool remove_task(int id);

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
```

### Status Updates

- `set_status(int id, Status status)` is the main (lack of a better word?) implementation.
- `mark_task_complete(int id)` delegates to `set_status(int id, const std::string &status_string)`;
- All status changes that occur:
    - Update the `updated_at` field
    - Persist immediately 

This helps ensure consistent behavior across all entry points.

### Filtering with TaskQuery

The `TaskQuery` struct is a custom type used to define fields for filtering tasks:

```cpp
struct TaskQuery {
  std::optional<Status> status;
};
```

Within the `TaskRepository` class, we have the declaration for `query_tasks()`. This is a
public method that serves as the query's interface:

```cpp
std::vector<const Task *> query_tasks(const TaskQuery &query) const;
```

It returns a read-only, vector of `Task` pointers into internal storage. 

Right now, a task's `Status` condition is the only property that can be filtered. In the future, I
hope to potentially add:

- Date ranges
- Sorting
- Text search

> [!NOTE] More information on extensibility below

## CLI Layer

Responsibilities:
- Parse arguments
- Call repository methods
- Format output

## Time Handling

- All internal timestamps use `std::chrono::system_clock::time_point`
- Serialized as epoch miliseconds
- Converted to local time for display only

## Extension Points

As mentioned throughout the project, this application is developed with the thought of being easily
extensible (hopefully!) if need-be.

Potential Additions:
- New `Status` state values
- New CLI commands
- Additional filters (using `TaskQuery`)
- Sorting (`updated_at`, `created_at`, etc.)
- New data storage and persistence such as SQLite
- Unit tests
