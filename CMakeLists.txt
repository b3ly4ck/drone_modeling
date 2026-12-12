cmake_minimum_required(VERSION 3.16)
project(drone_micro CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# модель - отдельная библиотека; по умолчанию статическая (.a),
# с -DBUILD_SHARED_LIBS=ON - динамическая (.dll)
option(BUILD_SHARED_LIBS "build drone_model as a shared library" OFF)
add_library(drone_model lib/drone_model.cpp)
target_include_directories(drone_model PUBLIC lib)
target_compile_options(drone_model PRIVATE -Wall -Wextra)

find_package(Threads REQUIRED)

add_executable(sweep src/sweep.cpp)
target_link_libraries(sweep PRIVATE drone_model Threads::Threads)

add_executable(flight src/flight.cpp)
target_link_libraries(flight PRIVATE drone_model)

foreach(t sweep flight)
    target_compile_options(${t} PRIVATE -Wall -Wextra)
    if(MINGW AND NOT BUILD_SHARED_LIBS)
        target_link_options(${t} PRIVATE -static)   # exe без зависимостей от MSYS2
    endif()
endforeach()
