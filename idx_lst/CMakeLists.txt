cmake_minimum_required(VERSION 3.28)
project(idx_lst LANGUAGES CXX)

add_library(idx_lists lib/src/List.cpp lib/src/Index.cpp)
target_include_directories(idx_lists PUBLIC lib/include)
target_compile_features(idx_lists PUBLIC cxx_std_17)

foreach(app list_builder index_builder index_search deduplicate_list)
    add_executable(${app} src/${app}.cpp)
    target_link_libraries(${app} PRIVATE idx_lists)
endforeach()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME examples COMMAND ${CMAKE_COMMAND}
        -Dbin=$<TARGET_FILE_DIR:list_builder> -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/examples.cmake)
endif()
