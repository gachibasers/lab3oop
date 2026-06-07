cmake_minimum_required(VERSION 3.16)
project(lab3oop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_executable(lab3oop
    src/main.cpp
    src/Matrix.cpp
    src/ThreadPool.cpp
    src/Task.cpp
    src/Worker.cpp
    src/Order.cpp
    src/Benchmark.cpp
)

target_include_directories(lab3oop PRIVATE ${CMAKE_SOURCE_DIR}/src)

find_package(Threads REQUIRED)
target_link_libraries(lab3oop PRIVATE Threads::Threads)
