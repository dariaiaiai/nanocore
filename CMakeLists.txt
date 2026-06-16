cmake_minimum_required(VERSION 3.16)
project(nanocore CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(nanocore_lib
    src/isa/decode.cpp
    src/isa/instructions.cpp
    src/cpu/alu.cpp
    src/cpu/core.cpp
    src/cpu/pipeline.cpp
    src/memory/memory.cpp
    src/memory/cache.cpp
    src/assembler/lexer.cpp
    src/assembler/parser.cpp
    src/assembler/assembler.cpp
    src/loader/loader.cpp
)
target_include_directories(nanocore_lib PUBLIC src)
target_compile_options(nanocore_lib PRIVATE -Wall -Wextra)

add_executable(nanocore src/sim/main.cpp)
target_link_libraries(nanocore PRIVATE nanocore_lib)
target_compile_options(nanocore PRIVATE -Wall -Wextra)

option(NANOCORE_BUILD_TESTS "Build unit tests" ON)
if(NANOCORE_BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_subdirectory(tests)
endif()
