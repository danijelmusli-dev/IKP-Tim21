cmake_minimum_required(VERSION 3.20)

project(pmq
    VERSION 0.1.0
    DESCRIPTION "IKP-Tim21 - Priority Message Queue (tema 2.c)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(PMQ_BUILD_TESTS "Gradi GoogleTest testove" ON)
option(PMQ_SANITIZE "ASan + UBSan (samo GCC/Clang)" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(PmqCompileOptions)

if(PMQ_BUILD_TESTS)
    enable_testing()
    include(PmqTesting)
endif()

# Slojevi bez windows.h / WinSock - grade se i testiraju i na Linuxu.
add_subdirectory(contract)
add_subdirectory(core)
add_subdirectory(protocol)
add_subdirectory(server)

# Slojevi vezani za Win32 (CRITICAL_SECTION, CreateThread, WinSock2).
if(WIN32)
    add_subdirectory(platform)
    add_subdirectory(transport)
    add_subdirectory(apps)
endif()
