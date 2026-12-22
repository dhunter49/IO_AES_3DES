cmake_minimum_required(VERSION 3.16)

project(IOProject LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

include(GNUInstallDirs)

add_subdirectory(core/crypto)
add_subdirectory(core/modes)
add_subdirectory(core/benchmark)
add_subdirectory(core/report)
add_subdirectory(core/errors)
add_subdirectory(core/fileio)

add_subdirectory(cli)
add_subdirectory(gui)

include(CTest)