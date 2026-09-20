SET(CMAKE_EXPORT_COMPILE_COMMANDS 1)
cmake_minimum_required(VERSION 4.0.2)
project(chessengine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_FLAGS "-g -O3 -flto=auto -Wall -Winline")

set(SRC_FILES
    src/main.cpp
    src/chess/lookups.cpp
    src/interface/utils.cpp
    src/interface/uci.cpp
    src/chess/debug.cpp
)

add_executable(chessenginedebug ${SRC_FILES})
target_include_directories(chessenginedebug PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(chessenginedebug PRIVATE atomic)

add_executable(chessengine ${SRC_FILES})
target_include_directories(chessengine PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(chessengine PRIVATE atomic)
target_compile_definitions(chessengine PRIVATE NDEBUG)