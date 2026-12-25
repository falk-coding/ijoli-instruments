cmake_minimum_required(VERSION 3.22)

if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minsta macOS-version")

project(fx1 VERSION 1.1.0 LANGUAGES C CXX)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../shared/kit/kit.cmake)

ijoli_machine(fx1 "FX-1" Fx01 FALSE)
