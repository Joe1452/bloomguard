cmake_minimum_required(VERSION 3.16)

project(BloomGuard
    VERSION 1.0.0
    DESCRIPTION "Privacy-preserving password similarity detection with Bloom filters"
    LANGUAGES CXX)

# ---- Standard & warnings --------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---- Dependencies ---------------------------------------------------------
find_package(OpenSSL REQUIRED)

# ---- Core library ---------------------------------------------------------
add_library(bloomguard_core
    src/BloomFilter.cpp
    src/Jaccard.cpp
    src/Preprocess.cpp)

target_include_directories(bloomguard_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(bloomguard_core PUBLIC OpenSSL::Crypto)

# ---- CLI executable -------------------------------------------------------
add_executable(bloomguard src/main.cpp)
target_link_libraries(bloomguard PRIVATE bloomguard_core)

# ---- Tests ----------------------------------------------------------------
enable_testing()
add_executable(bloomguard_tests tests/test_bloomguard.cpp)
target_link_libraries(bloomguard_tests PRIVATE bloomguard_core)
add_test(NAME bloomguard_tests COMMAND bloomguard_tests)
