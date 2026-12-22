cmake_minimum_required(VERSION 3.16)
project(UDM11_Client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(Client
    main.cpp
    MainWindow.h
    MainWindow.cpp
    DropZoneWidget.h
    DropZoneWidget.cpp
    DownloadItemWidget.h
    DownloadItemWidget.cpp
)

target_link_libraries(Client PRIVATE Qt6::Widgets)