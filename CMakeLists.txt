cmake_minimum_required(VERSION 3.10)
project(api_interface_sl_c C)

# --- Found Dependencies ---
find_package(Threads REQUIRED)

# --- Find ZMQ ---
find_path(ZMQ_INCLUDE_DIR zmq.h
        HINTS /usr/include /usr/local/include)
find_library(ZMQ_LIBRARY NAMES zmq
        HINTS /usr/lib /usr/local/lib)
if(NOT ZMQ_INCLUDE_DIR OR NOT ZMQ_LIBRARY)
    message(FATAL_ERROR "Don find ZeroMQ (libzmq). runed 'sudo pacman -S zeromq'?")
endif()
message(STATUS "Found ZeroMQ Include: ${ZMQ_INCLUDE_DIR}")
message(STATUS "Found ZeroMQ Library: ${ZMQ_LIBRARY}")

# --- Include librery ---
include_directories(Include)
include_directories(${ZMQ_INCLUDE_DIR})
add_library(cjson Include/Lib/cJSON.c Include/Lib/cJSON.h)
target_include_directories(cjson PUBLIC Include/Lib)

# --- Define executes ---
add_executable(time_server Services/TimeServer/timeServer.c
        Services/TimeServer/timeServer.h)
add_executable(proxy_server Services/ProxyServer/proxyServer.c)
add_executable(sil_orchestrator Services/sil_orchestrator.c)

# --- ENLAZAR EJECUTABLES ---
target_link_libraries(time_server PRIVATE ${ZMQ_LIBRARY} Threads::Threads)
target_link_libraries(proxy_server PRIVATE ${ZMQ_LIBRARY} Threads::Threads)
target_link_libraries(sil_orchestrator PRIVATE ${ZMQ_LIBRARY} Threads::Threads cjson)