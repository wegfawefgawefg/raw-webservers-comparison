cmake_minimum_required(VERSION 3.20)

project(cpp_webserver LANGUAGES CXX)

add_executable(cpp-webserver src/main.cpp)
target_compile_features(cpp-webserver PRIVATE cxx_std_20)
target_compile_options(cpp-webserver PRIVATE -Wall -Wextra -Wpedantic)
