
#   Copyright 2026 Prism Compiler Authors
#
#   Licensed under the Apache License, Version 2.0 (the "License");
#   you may not use this file except in compliance with the License.
#   You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
#   Unless required by applicable law or agreed to in writing, software
#   distributed under the License is distributed on an "AS IS" BASIS,
#   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#   See the License for the specific language governing permissions and
#   limitations under the License.

cmake_minimum_required(VERSION 3.5.0...4.3.1)

set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)

set_directory_properties(PROPERTIES COMPILE_OPTIONS "")

project(prism LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_COMPILE_WARNING_AS_ERROR ON)

add_compile_options(
    -Wall -Wextra
    -Wno-c++20-extensions
    -Wno-pre-c++20-compat-pedantic
    -Wno-c++98-compat
    -Wno-c++98-compat-pedantic
    -Wno-padded
    -Wno-newline-eof
    -Wno-shadow
    -Wno-switch-default
    -Wno-switch-enum
)

add_compile_definitions(
    NOMINMAX
    _ITERATOR_DEBUG_LEVEL=0
    _HAS_ITERATOR_DEBUGGING=0
)

find_package(LLVM REQUIRED CONFIG)
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include_directories(SYSTEM ${LLVM_INCLUDE_DIRS})

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/dist/prism/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/dist/prism/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/dist/prism/lib")

add_subdirectory(prismc)
add_subdirectory(prism)

enable_testing()
add_subdirectory(prismc/tests)