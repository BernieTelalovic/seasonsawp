cmake_minimum_required(VERSION 3.20)
project(seasonswap LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(FetchContent)

# toml++ (header-only)
FetchContent_Declare(
  tomlplusplus
  GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
  GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(tomlplusplus)

# Catch2 (tests)
FetchContent_Declare(
  catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.6.0
)
FetchContent_MakeAvailable(catch2)

add_library(seasonswap_core
  src/Image.cpp
  src/IO.cpp
  src/Config.cpp
  src/ColorSpace.cpp
  src/ColorAnalysis.cpp
  src/ColorMapping.cpp
  src/metrics.cpp
)

target_include_directories(seasonswap_core PRIVATE
    ${CMAKE_SOURCE_DIR}/external)

target_include_directories(seasonswap_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(seasonswap_core PUBLIC tomlplusplus::tomlplusplus)
target_compile_features(seasonswap_core PUBLIC cxx_std_20)
target_compile_definitions(seasonswap_core PUBLIC DEFAULT_CONFIG_PATH="${CMAKE_SOURCE_DIR}/config")

add_executable(seasonswap_euclidean
  apps/seasonswap_euclidean.cpp
  apps/seasonswap_main.hpp
)
target_link_libraries(seasonswap_euclidean PRIVATE seasonswap_core)
target_include_directories(seasonswap_euclidean PRIVATE ${CMAKE_SOURCE_DIR}/include)

add_executable(seasonswap_ciede2000
  apps/seasonswap_ciede2000.cpp
  apps/seasonswap_main.hpp
)
target_link_libraries(seasonswap_ciede2000 PRIVATE seasonswap_core)
target_include_directories(seasonswap_ciede2000 PRIVATE ${CMAKE_SOURCE_DIR}/include)

enable_testing()
add_executable(seasonswap_tests
  tests/test_config.cpp
  tests/test_color_space.cpp
  tests/test_mapping_rules.cpp
)
target_link_libraries(seasonswap_tests PRIVATE seasonswap_core Catch2::Catch2WithMain)
target_include_directories(seasonswap_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
include(Catch)
catch_discover_tests(seasonswap_tests)
