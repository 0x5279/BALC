cmake_minimum_required(VERSION 4.0)
project(BALC)

set(CMAKE_CXX_STANDARD 20)

add_executable(BALC src/main.cpp
        src/resources/classes/basic.cpp
        src/resources/classes/basic.hpp
        src/resources/classes/fileio/filein.cpp
        src/resources/classes/fileio/filein.hpp
        src/resources/classes/fileio/parser.cpp
        src/resources/classes/fileio/parser.hpp
        src/resources/classes/env.h)
