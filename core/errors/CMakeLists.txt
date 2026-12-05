cmake_minimum_required(VERSION 3.16)

project(errors LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(errors STATIC
  errors.h
)

target_compile_definitions(errors PRIVATE ERRORS_LIBRARY)

target_include_directories(errors PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
