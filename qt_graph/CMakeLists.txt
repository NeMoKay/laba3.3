cmake_minimum_required(VERSION 3.16)

project(qt_graph LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(LAB_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_executable(qt_graph
    main.cpp
    GraphWindow.cpp
)

target_include_directories(qt_graph PRIVATE ${LAB_INCLUDE})
target_compile_definitions(qt_graph PRIVATE LAB_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(qt_graph PRIVATE Qt6::Widgets)
