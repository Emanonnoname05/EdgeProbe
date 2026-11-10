cmake_minimum_required(VERSION 3.16)
project(EdgeProbe CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(edgeprobe_core STATIC
    src/transports.cpp
    src/frame_unpacker.cpp
)
target_include_directories(edgeprobe_core PUBLIC include)

add_executable(test_edgeprobe tests/test_unpacker.cpp)
target_link_libraries(test_edgeprobe PRIVATE edgeprobe_core)
