# SPDX-FileCopyrightText: 2023-2025 CASTest Corporation Limited
# SPDX-FileCopyrightText: 2023-2025 Institute of Computing Technology, Chinese Academy of Sciences
# SPDX-License-Identifier: LGPL-v3
cmake_minimum_required(VERSION 3.16)


# Compile as C++17
set(CMAKE_CXX_STANDARD 17)
# Require C++11 support
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# We expect external libraries to be linked statically
set(BUILD_SHARED_LIBS OFF)

#set(CMAKE_CXX_COMPILER "/usr/bin/g++-9")
#set(CMAKE_C_COMPILER  "/usr/bin/gcc-9")

project(ICTest
        VERSION 1.0.0
        DESCRIPTION "CASTest DFT Tool"
        LANGUAGES C CXX   # Support C & CPP language
        )
find_package(OpenMP)
#debug
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
#set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -D_GLIBCXX_DEBUG")# -ftime-report
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wreturn-type")

#set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wall")
#set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Werror -Wno-error=unused-variable")
#set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wall")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0 -g")

#release
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -DRELEASE_SHELL")
#set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -DSIM_ONLY")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")#-fopt-info-optimized=optimized.log
#set(CMAKE_CXX_FLAGS_RELEASE  "${CMAKE_CXX_FLAGS_RELEASE} -flto")#链接时优化 可能会提升生一些性能 但会增加很多链接（编译）时间 如果不是最终release或者性能对比 不建议开启

# Include guards
if (PROJECT_BINARY_DIR STREQUAL PROJECT_SOURCE_DIR)
    message(FATAL_ERROR "The binary directory of CMake cannot be the same as source directory!"
            "Please consider use 'cmake -B build' to specify a different binary directory."
            "Otherwise ZENO may fail to build, or make Git hard to exclude binary files.")
endif ()

# Default is build release
# Debug is build by cmake -B build -DCMAKE_BUILD_TYPE=Debug
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()
# print ${CMAKE_BUILD_TYPE} info
message(STATUS "Build directory: ${PROJECT_BINARY_DIR}")
message(STATUS "ICTest Build Type: ${CMAKE_BUILD_TYPE}")


# CMake modules
add_subdirectory(src)
add_subdirectory(test)
add_subdirectory(thirdparty)

# Enable unit test
enable_testing()