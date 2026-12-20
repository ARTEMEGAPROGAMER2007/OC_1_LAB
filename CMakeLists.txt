cmake_minimum_required(VERSION 3.20)
project(OC_1_LAB C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(parent parent.c)
add_executable(child child.c)
add_dependencies(parent child)
configure_file(numbers.txt numbers.txt COPYONLY)

enable_testing()
add_test(NAME Lab1 COMMAND "${CMAKE_COMMAND}"
    "-DPARENT=$<TARGET_FILE:parent>" -P "${CMAKE_CURRENT_SOURCE_DIR}/test.cmake")
