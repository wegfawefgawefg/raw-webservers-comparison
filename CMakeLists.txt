cmake_minimum_required(VERSION 3.20)

project(cpp_webserver LANGUAGES CXX)

add_executable(cpp-webserver
  src/app.cpp
  src/http/request.cpp
  src/http/response.cpp
  src/http/router.cpp
  src/main.cpp
  src/net/fd.cpp
  src/net/server.cpp
)
target_compile_features(cpp-webserver PRIVATE cxx_std_20)
target_compile_options(cpp-webserver PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(cpp-webserver PRIVATE src)
