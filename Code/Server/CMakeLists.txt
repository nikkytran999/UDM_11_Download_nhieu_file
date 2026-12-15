cmake_minimum_required(VERSION 3.16)
project(Server CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(Server
    main.cpp
    FileServer.cpp
    Logger.cpp
    ../Shared/SocketUtils.cpp
    ../Shared/ConfigParser.cpp
)
target_include_directories(Server PRIVATE ../Shared)

if(MSVC)
    target_compile_options(Server PRIVATE /W4 /utf-8)
else()
    target_compile_options(Server PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_link_libraries(Server PRIVATE ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(Server PRIVATE Threads::Threads)
endif()

# Chep file cau hinh canh file chay de "Server" chay duoc ngay
add_custom_command(TARGET Server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/server_config.ini $<TARGET_FILE_DIR:Server>/server_config.ini)
