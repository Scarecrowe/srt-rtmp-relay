cmake_minimum_required(VERSION 3.16)
project(srt_rtmp_relay VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(srt-rtmp-relay
    src/main.cpp
    src/AppContext.cpp
    src/Config.cpp
    src/FfmpegSupervisor.cpp
    src/Logger.cpp
    src/RelayServer.cpp
    src/SrtHelpers.cpp
    src/TSAligner.cpp
)

target_include_directories(srt-rtmp-relay PRIVATE include)

find_package(Threads REQUIRED)
find_library(SRT_LIBRARY srt REQUIRED)

target_link_libraries(srt-rtmp-relay PRIVATE ${SRT_LIBRARY} Threads::Threads)
