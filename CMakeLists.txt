cmake_minimum_required(VERSION 3.16)
project(sarl2py CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# ---------------------------------------------------------------------------
# ANTLR4 C++ runtime
#
# Pulled in via FetchContent so nobody has to hand-build/install it. This is
# the antlr4-runtime *library* (the C++ code that generated lexers/parsers
# link against) — separate from the antlr4 *tool* (a Java jar) that turns
# grammar/SARL.g4 into C++ source.
# ---------------------------------------------------------------------------
include(FetchContent)

# antlr4_runtime's own CMakeLists (runtime/Cpp/runtime/CMakeLists.txt) has
# `option(ANTLR_BUILD_CPP_TESTS "Build C++ tests." ON)` — ON by default. Left
# alone, it fetches and builds googletest plus its own internal test suite
# every time we pull in the runtime, even though we only need antlr4_static.
# That's wasted build time/memory (it's what overloaded the free GitHub
# Actions runner and got the job killed), and that googletest version's old
# cmake_minimum_required also fails outright on modern CMake. Force both off
# before FetchContent pulls the runtime in, and build only the static lib —
# we don't use the shared one.
set(ANTLR_BUILD_CPP_TESTS OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_SHARED OFF CACHE BOOL "" FORCE)

set(ANTLR4_TAG "4.13.2") # keep in sync with the antlr4 tool jar version used below

FetchContent_Declare(
  antlr4_runtime
  GIT_REPOSITORY https://github.com/antlr/antlr4.git
  GIT_TAG        ${ANTLR4_TAG}
  SOURCE_SUBDIR  runtime/Cpp
)
FetchContent_MakeAvailable(antlr4_runtime)

# ---------------------------------------------------------------------------
# ANTLR4 tool (Java jar) — generates C++ lexer/parser/visitor from SARL.g4
# at build time. Requires `java` on PATH. Not fetched by CMake: download it
# once into third_party/antlr.jar (see docs/architecture.md for the command).
# ---------------------------------------------------------------------------
find_program(JAVA_EXECUTABLE java REQUIRED)

set(ANTLR4_JAR "${CMAKE_SOURCE_DIR}/third_party/antlr.jar")
set(GRAMMAR_FILE "${CMAKE_SOURCE_DIR}/grammar/SARL.g4")
set(GENERATED_DIR "${CMAKE_SOURCE_DIR}/src/generated")

set(GENERATED_SOURCES
  ${GENERATED_DIR}/SARLLexer.cpp
  ${GENERATED_DIR}/SARLParser.cpp
  ${GENERATED_DIR}/SARLBaseVisitor.cpp
  ${GENERATED_DIR}/SARLVisitor.cpp
)

add_custom_command(
  OUTPUT ${GENERATED_SOURCES}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${GENERATED_DIR}
  COMMAND ${JAVA_EXECUTABLE} -jar ${ANTLR4_JAR}
          -Dlanguage=Cpp
          -visitor
          -no-listener
          -o ${GENERATED_DIR}
          ${GRAMMAR_FILE}
  DEPENDS ${GRAMMAR_FILE}
  COMMENT "Generating C++ lexer/parser from SARL.g4"
  VERBATIM
)

add_custom_target(generate_parser DEPENDS ${GENERATED_SOURCES})

# ---------------------------------------------------------------------------
# Main executable
# ---------------------------------------------------------------------------
file(GLOB_RECURSE SARL2PY_SOURCES
  ${CMAKE_SOURCE_DIR}/src/ast/*.cpp
  ${CMAKE_SOURCE_DIR}/src/semantics/*.cpp
  ${CMAKE_SOURCE_DIR}/src/codegen/*.cpp
  ${CMAKE_SOURCE_DIR}/src/errors/*.cpp
)

add_executable(sarl2py
  src/main.cpp
  ${SARL2PY_SOURCES}
  ${GENERATED_SOURCES}
)

add_dependencies(sarl2py generate_parser)

target_include_directories(sarl2py PRIVATE
  ${GENERATED_DIR}
  ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(sarl2py PRIVATE antlr4_static)

# ---------------------------------------------------------------------------
# Tests (optional — enabled once GoogleTest/Catch2 is wired in)
# ---------------------------------------------------------------------------
option(SARL2PY_BUILD_TESTS "Build unit/integration tests" OFF)
if(SARL2PY_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()