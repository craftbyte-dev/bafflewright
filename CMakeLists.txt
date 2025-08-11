cmake_minimum_required(VERSION 3.25)

project(bafflewright
  VERSION 0.3.0
  DESCRIPTION "Designing and checking fish passes at weirs and dams"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BAFFLEWRIGHT_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(BAFFLEWRIGHT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/Warnings.cmake)
include(cmake/Coverage.cmake)
include(cmake/Sanitizers.cmake)
include(GNUInstallDirs)

add_library(bafflewright_core
  src/assess.cpp
  src/barrier.cpp
  src/bypass.cpp
  src/check.cpp
  src/cost.cpp
  src/counts.cpp
  src/csv.cpp
  src/culvert.cpp
  src/date.cpp
  src/denil.cpp
  src/design.cpp
  src/eel.cpp
  src/flows.cpp
  src/hydraulics.cpp
  src/ini.cpp
  src/json.cpp
  src/lock.cpp
  src/needs.cpp
  src/network.cpp
  src/pass.cpp
  src/profile.cpp
  src/rating.cpp
  src/screen.cpp
  src/site.cpp
  src/species.cpp
  src/svg.cpp
  src/swim.cpp
  src/telemetry.cpp
  src/temperature.cpp
  src/text.cpp
  src/topics.cpp
  src/units.cpp)
add_library(bafflewright::core ALIAS bafflewright_core)
configure_file(cmake/templates/version.hpp.in
  ${PROJECT_BINARY_DIR}/generated/bafflewright/version.hpp @ONLY)
target_include_directories(bafflewright_core PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(bafflewright_core PUBLIC cxx_std_20)
bafflewright_warnings(bafflewright_core)
bafflewright_coverage(bafflewright_core)
bafflewright_sanitize(bafflewright_core)

add_library(bafflewright_cli
  src/cli/args.cpp
  src/cli/barrier_commands.cpp
  src/cli/cli.cpp
  src/cli/common.cpp
  src/cli/design_commands.cpp
  src/cli/explain_commands.cpp
  src/cli/fish_commands.cpp
  src/cli/hydraulics_commands.cpp
  src/cli/hydrology_commands.cpp
  src/cli/monitoring_commands.cpp
  src/cli/report_commands.cpp
  src/cli/river_commands.cpp
  src/cli/table.cpp
  src/cli/ways_commands.cpp)
add_library(bafflewright::cli ALIAS bafflewright_cli)
target_link_libraries(bafflewright_cli PUBLIC bafflewright::core)
bafflewright_warnings(bafflewright_cli)
bafflewright_coverage(bafflewright_cli)
bafflewright_sanitize(bafflewright_cli)

add_executable(bafflewright src/cli/main.cpp)
target_link_libraries(bafflewright PRIVATE bafflewright::cli)
bafflewright_warnings(bafflewright)
bafflewright_coverage(bafflewright)
bafflewright_sanitize(bafflewright)

install(TARGETS bafflewright RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(TARGETS bafflewright_core EXPORT bafflewrightTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/bafflewright DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${PROJECT_BINARY_DIR}/generated/bafflewright/version.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bafflewright)
install(EXPORT bafflewrightTargets NAMESPACE bafflewright::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bafflewright)
install(FILES cmake/bafflewrightConfig.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bafflewright)

if(BAFFLEWRIGHT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
