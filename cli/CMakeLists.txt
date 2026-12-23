cmake_minimum_required(VERSION 3.16)

project(cli LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

add_executable(cli
  main.cpp
  commands.h commands.cpp
  usageError.h
  argumentParsersAndValidators.h argumentParsersAndValidators.cpp
)
target_link_libraries(cli PRIVATE Qt${QT_VERSION_MAJOR}::Core)

include(GNUInstallDirs)
install(TARGETS cli
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

target_link_libraries(cli PRIVATE errors)
target_link_libraries(cli PRIVATE crypto)
target_link_libraries(cli PRIVATE fileio)
target_link_libraries(cli PRIVATE modes)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()