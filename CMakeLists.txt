cmake_minimum_required(VERSION 3.10)

project(TcpPingPong CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(pingpong
        main.cpp
)

find_package(Threads REQUIRED)
target_link_libraries(pingpong PRIVATE Threads::Threads)
