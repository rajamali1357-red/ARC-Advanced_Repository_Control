
cmake_minimum_required(VERSION 3.21)

project(ARC LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)

add_executable(ARC WIN32
    main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
)

target_include_directories(ARC PRIVATE src)

target_link_libraries(ARC PRIVATE
    Qt6::Widgets
    Qt6::Concurrent
)
