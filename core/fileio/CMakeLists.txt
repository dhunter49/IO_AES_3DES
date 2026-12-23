cmake_minimum_required(VERSION 3.16)

project(fileio LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

add_library(fileio SHARED

  fileio.cpp
  fileio.h
)

target_link_libraries(fileio PRIVATE Qt${QT_VERSION_MAJOR}::Core)
target_include_directories(fileio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fileio PRIVATE errors)

target_compile_definitions(fileio PRIVATE FILEIO_LIBRARY)
