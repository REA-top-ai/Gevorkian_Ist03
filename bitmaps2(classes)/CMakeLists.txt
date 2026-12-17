cmake_minimum_required(VERSION 3.20)
project(bitmaps2)

set(CMAKE_CXX_STANDARD 20)

add_executable(bitmaps2
    src/main.cpp
    src/Bitmap.cpp
)

target_include_directories(bitmaps2 PRIVATE include)