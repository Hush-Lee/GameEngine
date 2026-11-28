cmake_minimum_required(VERSION 3.30)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

project(engine-learning LANGUAGES CXX)

add_compile_options(-Wall -Wextra -Wpedantic)

enable_testing()
add_subdirectory("engine")
add_subdirectory("sandbox")
add_subdirectory("tests")
