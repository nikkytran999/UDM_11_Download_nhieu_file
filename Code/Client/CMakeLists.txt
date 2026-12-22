cmake_minimum_required(VERSION 3.16)
project(Client CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

add_executable(Client main.cpp DownloadWorker.cpp)
target_link_libraries(Client PRIVATE Qt6::Core)
