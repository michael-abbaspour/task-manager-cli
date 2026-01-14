cmake_minimum_required(VERSION 4.0.3...4.2.1)
project(
  CPP_TASK_MANAGER_CLI
  VERSION 1.0
  DESCRIPTION "Task manager command-line interface programmed using C++."
  LANGUAGES CXX)

if(CMAKE_PROJECT_NAME STREQUAL CPP_TASK_MANAGER_CLI)
  # ---------------
  # Global Options
  # ---------------
  set(CMAKE_CXX_STANDARD 23)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  # Enables -fPIC for static libs
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
  # Nicely supports folders in IDEs
  set_property(GLOBAL PROPERTY USE_FOLDERS ON)

  # Sets the default build type
  if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
  endif()

  # Option for address sanitization
  option(CPP_TASK_MANAGER_CLI_ADDRESS_SANITIZATION "Enable AddressSanitizer" ON)
  if(CPP_TASK_MANAGER_CLI_ADDRESS_SANITIZATION)
    set(ASAN_CPPFLAGS
        "-fsanitize=address;-fsanitize-address-use-after-scope;-fno-omit-frame-pointer"
    )
    # Apply only to Debug config (generator expressions)
    add_compile_options("$<$<CONFIG:Debug>:${ASAN_CPPFLAGS}>")
    add_link_options("$<$<CONFIG:Debug>:-fsanitize=address>")
  endif()

  # Option for adding strict warnings
  option(CPP_TASK_MANAGER_CLI_ENABLE_WARNINGS "Add strict warnings" ON)

  # Include warning flags in a centralized area (a file in this case)
  # include(cmake/warnings.cmake)

  # Include CTest
  include(CTest)

  # ---------------
  # Data/Packages
  # ---------------
  include(FetchContent) # Used for header-only dependencies

  FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
  FetchContent_MakeAvailable(nlohmann_json)

endif()

# ---------------
# Core Library
# ---------------
add_library(task_manager_core src/task.cpp src/task_repository.cpp)
target_include_directories(task_manager_core
                           PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(task_manager_core PUBLIC nlohmann_json::nlohmann_json)
target_compile_features(task_manager_core PUBLIC cxx_std_23)

# ---------------
# Executable
# ---------------
add_executable(task_cli src/main.cpp)
target_link_libraries(task_cli PRIVATE task_manager_core)

# ---------------
# Testing (if main application)
# ---------------
# if((CMAKE_PROJECT_NAME STREQUAL CPP_TASK_MANAGER_CLI OR
# CPP_TASK_MANAGER_CLI_BUILD_TESTING) AND BUILD_TESTING) add_subdirectory(tests)
# endif()
