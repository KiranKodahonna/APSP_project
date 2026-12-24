cmake_minimum_required(VERSION 3.16)
project(ParallelAPSP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

add_executable(apsp_engine src/main.cpp)
target_include_directories(apsp_engine PRIVATE include)
target_link_libraries(apsp_engine PRIVATE OpenMP::OpenMP_CXX)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(apsp_engine PRIVATE -g -O1 -Wall -Wextra -fsanitize=address,undefined)
    target_link_options(apsp_engine PRIVATE -fsanitize=address,undefined)
else()
    target_compile_options(apsp_engine PRIVATE -O3 -march=native -DNDEBUG)
endif()
