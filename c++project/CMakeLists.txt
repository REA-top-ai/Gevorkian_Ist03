cmake_minimum_required(VERSION 3.16)
project(Billiards LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CMake сам найдёт заголовки и библиотеки установленной SFML.
find_package(SFML 3 REQUIRED COMPONENTS Graphics)
add_executable(billiards src/main.cpp src/Game.cpp src/Drawing.cpp)
# Здесь компилятор ищет заголовки из директив #include.
target_include_directories(billiards PRIVATE include)
target_link_libraries(billiards PRIVATE SFML::Graphics)

# macOS передаёт фокус клавиатуры приложению, запущенному через Finder.
if(APPLE)
    set_target_properties(billiards PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "local.cppproject.battlebilliards"
        MACOSX_BUNDLE_BUNDLE_NAME "Battle Billiards"
        OUTPUT_NAME "Battle Billiards"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
