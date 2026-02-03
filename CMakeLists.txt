cmake_minimum_required(VERSION 3.20)
project(LinearSeparabilityLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
# Dependencies
find_package(OpenMP REQUIRED)

# If using nlohmann_json from vcpkg or system
find_package(nlohmann_json REQUIRED)

# Core Library (The Geometry Logic)
add_library(lab5_logic
  src/core/GeometryUtils.cpp
)
target_link_libraries(lab5_logic PUBLIC
    OpenMP::OpenMP_CXX
)
target_include_directories( lab5_logic PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# GTKmm Application
add_executable(lab5_app
    src/gui/main.cpp
    src/gui/Canvas.cpp
    src/gui/AppWindow.cpp
)

target_link_libraries(lab5_app
    PRIVATE
    lab5_logic
    PkgConfig::GTKMM
)

# Compiler flags for safety and optimization
if(MSVC)
    target_compile_options(lab5_logic PRIVATE /W4 /permissive-)
else()
    target_compile_options(lab5_logic PRIVATE -Wall -Wextra -pedantic -O3)
endif()
