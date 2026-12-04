cmake_minimum_required(VERSION 3.16)
project(GenericProgrammingLab CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LAB4_COVERAGE "Сборка с покрытием кода" OFF)

# Библиотека с логикой: Student.cpp + заголовки сортировок и графа
add_library(lab4_core src/sort/Student.cpp)
target_include_directories(lab4_core PUBLIC src)
target_compile_options(lab4_core PUBLIC -Wall -Wextra)

if(LAB4_COVERAGE)
    target_compile_options(lab4_core PUBLIC --coverage -O0 -g)
    target_link_options(lab4_core PUBLIC --coverage)
endif()

# Консольное приложение
add_executable(lab4 src/main.cpp src/ui/Input.cpp src/ui/ConsoleMenu.cpp)
target_link_libraries(lab4 PRIVATE lab4_core)

# Тесты: GoogleTest скачивается при первой конфигурации
include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
add_executable(lab4_tests ${TEST_SOURCES})
target_link_libraries(lab4_tests PRIVATE lab4_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(lab4_tests)
