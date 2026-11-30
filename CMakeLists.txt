cmake_minimum_required(VERSION 3.25)
project(ctimeout LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(ctimeout main.c
        timeout.c
        timeout.h)
