cmake_minimum_required(VERSION 3.16)
project(campus_robot_pathfinding LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(pathfinding_core
    src/model.cpp
    src/pathfinding.cpp
    src/storage.cpp
)
target_include_directories(pathfinding_core PUBLIC include)

add_executable(campus_robot src/main.cpp)
target_link_libraries(campus_robot PRIVATE pathfinding_core)

add_executable(pathfinding_tests tests/test_main.cpp)
target_link_libraries(pathfinding_tests PRIVATE pathfinding_core)

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    add_executable(campus_robot_gui WIN32 gui/main_gui.cpp)
    target_link_libraries(campus_robot_gui PRIVATE pathfinding_core comctl32 comdlg32 gdi32 user32)
    add_test(NAME gui_smoke COMMAND campus_robot_gui --smoke-test)
    set_tests_properties(gui_smoke PROPERTIES TIMEOUT 10)
endif()

enable_testing()
add_test(NAME pathfinding_tests COMMAND pathfinding_tests)
