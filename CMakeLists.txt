cmake_minimum_required(VERSION 3.24)
project(loteo_json C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -g -fsanitize=address,undefined)
add_link_options(-fsanitize=address,undefined)

add_subdirectory(../loteo_c loteo)

add_executable(ljson src/main.c)
target_link_libraries(ljson PRIVATE loteo)