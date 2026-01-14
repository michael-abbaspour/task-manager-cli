# Task Manager CLI

A task manager application allowing a user to create and organize various tasks/todos through the use of a
command-line interface. The purpose of this project is primarily as a learning exercise to learn
C++, as well as working with the command-line.

## Features

- Adding tasks
- Marking tasks with a status label
    - Pending
    - In Progress
    - Complete
- Listing all of your tasks
- Deleting/removing tasks

## Storage 

- Leverages JSON as the primary form of data storage
- All functionality performs data exchange (ex: reading/writing) with a JSON file to a predetermined
storage location

**Current JSON Storage Location**: `./data/tasks.array.json`

## Building the Application

This project utilizes CMake as its configuration program to aid in generating a buildsystem. When
creating the buildsystem, the three properties that we must define are:

- The Source Tree: The top-level directory containing source files provided by the project
- The Build Tree: The top-level directory where the buildsystem files are stored.
- The Generator: The kind of buildsystem to generate. If you are on Windows, the default is Visual
Studio. Otherwise, the default is Unix Makefile. This is a simple application so this does not need
to be defined unless you want to use a generator that is different than your platform's default one.

To keep it simple, I like to define the source tree as the project's root directory, and the build
tree in a directory named `./build`. I primarily use a Mac when I program so Makefiles will be
generated in my case.

```sh
cmake -S . -B build
```

Once we create the buildsystem, we can then build the project:

```sh
cmake --build build
```

## Usage

### Adding a Task

**Syntax**:

```sh
<executable-file> add <title> [description]
```

#### Basic Add

```sh
./build/task_cli add "Pick up groceries for Mom"
```

#### Adding with a Description

```sh
./build/task_cli add "Finish history project" "Due this Friday"
```

### Listing Tasks

**Syntax**:

```sh
<executable-file> list [--status|-s <pending|in_progress|complete>]
```

#### List All Task(s) 

```sh
./build/task_cli list
```

Example output:

```sh
[1] [PENDING] Pick up groceries for Mom
    updated_at: 2025-02-12 17:55 | created_at: 2025-02-12 17:55

[2] [IN_PROGRESS] Finish history project - Due this Friday
    updated_at: 2025-02-12 18:01 | created_at: 2025-02-12 18:00
```

#### List All Task(s) Filtered by Status

For example, to list all task(s) with the `pending` status:

```sh
./build/task_cli list --status pending
```

Or using the `-s` short flag:

```sh
./build/task_cli list -s pending
```


### Marking Tasks

**Syntax**:

```sh
<executable-file> status <id> <pending|in_progress|complete> 
```

#### Marking Task Status as In Progress

If you are in the process of taking care of a task, you may mark its status as `in_progress`. In
the case of this example, let's say the `id` of our task is 3:

```sh
./build/task_cli status 3 in_progress
```

#### Marking Task Status as Complete

When you are finished with a task, you may mark it as `complete`:

```sh
./build/task_cli status 5 complete
```

##### Additional Syntax

Additionally, you may use the `done` command to mark a task's status as `complete`:

```sh
<executable-file> done <id> 
```

Example:

```sh
./build/task_cli done 4
```

#### Marking Task Status as Pending 

When you initially add a new task, its status automatically gets the `pending` status assigned to
it. If you mark a task's status as something else, but later down the road want to return it to `pending`, you may do so:

```sh
./build/task_cli status 7 pending
```

### Deleting Tasks

**Syntax**:

```sh
<executable-file> delete <id>
```

As an example, if we want to delete a task with an `id` of 6, we will write it like so:

```sh
./build/task_cli delete 6
```
