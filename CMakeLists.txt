cmake_minimum_required(VERSION 3.23)

project(RackSentinel)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(RackSentinel)

target_sources(
    RackSentinel
    PRIVATE
        main.cxx
)