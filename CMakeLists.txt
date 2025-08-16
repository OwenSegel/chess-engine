cmake_minimum_required(VERSION 3.16)
project(chess_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(
    -O3
    -flto
    -fno-exceptions
    -fno-rtti
    -DNDEBUG
    -march=native
)
add_link_options(
    -flto
    -march=native
)

# Add include *before* adding executables
include_directories(${CMAKE_SOURCE_DIR}/include)

file(GLOB_RECURSE ENGINE_SOURCES src/*.cpp)
list(FILTER ENGINE_SOURCES EXCLUDE REGEX "benchmarks\\.cpp$")

add_executable(chess ${ENGINE_SOURCES} main.cpp)
target_link_libraries(chess PRIVATE pthread)

find_package(benchmark REQUIRED)
add_executable(chess_bench ${ENGINE_SOURCES} src/testing/benchmarks.cpp)
target_link_libraries(chess_bench PRIVATE benchmark::benchmark pthread)