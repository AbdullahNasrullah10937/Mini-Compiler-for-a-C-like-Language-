cmake_minimum_required(VERSION 3.16)
project(MiniCompiler LANGUAGES CXX)

# Require C++17 for std::optional and std::string_view
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable warnings
if(MSVC)
    add_compile_options(/W4 /WX-)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

# Build type defaults
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/error_handler.cpp
    src/symbol_table.cpp
    src/lexer.cpp
    src/parser.cpp
    src/semantic.cpp
    src/codegen.cpp
)

# Executable
add_executable(minicompiler ${SOURCES})

# Include path
target_include_directories(minicompiler PRIVATE src)

# Install target (optional)
install(TARGETS minicompiler DESTINATION bin)

message(STATUS "Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
