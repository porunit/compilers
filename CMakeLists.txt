cmake_minimum_required(VERSION 3.16)
project(mylang CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_program(BISON_EXECUTABLE bison
  HINTS /opt/homebrew/opt/bison/bin /usr/local/opt/bison/bin
  PATHS ENV PATH)
find_package(BISON 3.2 REQUIRED)
find_package(FLEX REQUIRED)

find_program(M4_EXECUTABLE m4
  HINTS /opt/homebrew/opt/m4/bin /usr/local/opt/m4/bin
  PATHS ENV PATH)

set(GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GEN_DIR})

set(PARSER_CPP ${GEN_DIR}/parser.cpp)
set(PARSER_HPP ${GEN_DIR}/parser.hpp)
set(LEXER_CPP  ${GEN_DIR}/lexer.cpp)

add_custom_command(
  OUTPUT ${PARSER_CPP} ${PARSER_HPP}
  COMMAND ${CMAKE_COMMAND} -E env "M4=${M4_EXECUTABLE}"
          ${BISON_EXECUTABLE}
          --defines=${PARSER_HPP} -o ${PARSER_CPP}
          ${CMAKE_CURRENT_SOURCE_DIR}/grammar/parser.y
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/grammar/parser.y
  COMMENT "[BISON] parser.y -> parser.cpp / parser.hpp"
  VERBATIM)

add_custom_command(
  OUTPUT ${LEXER_CPP}
  COMMAND ${FLEX_EXECUTABLE} -o ${LEXER_CPP}
          ${CMAKE_CURRENT_SOURCE_DIR}/grammar/lexer.l
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/grammar/lexer.l ${PARSER_HPP}
  COMMENT "[FLEX] lexer.l -> lexer.cpp"
  VERBATIM)

add_executable(mylang
  src/main.cpp
  src/driver.cpp
  src/ast.cpp
  src/semantic.cpp
  src/value.cpp
  src/interpreter.cpp
  src/optimizer.cpp
  ${PARSER_CPP}
  ${LEXER_CPP})

target_include_directories(mylang PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${GEN_DIR})
