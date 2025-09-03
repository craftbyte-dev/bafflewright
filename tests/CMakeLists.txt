include(FetchContent)

FetchContent_Declare(Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.8.0.tar.gz
  URL_HASH SHA256=1ab2de20460d4641553addfdfe6acd4109d871d5531f8f519a52ea4926303087
  SYSTEM)
FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(bafflewright_tests
  args_test.cpp
  assess_test.cpp
  barrier_commands_test.cpp
  barrier_test.cpp
  bypass_test.cpp
  check_test.cpp
  cli_fuzz_test.cpp
  cli_test.cpp
  cost_test.cpp
  counts_test.cpp
  csv_test.cpp
  culvert_test.cpp
  date_test.cpp
  denil_test.cpp
  design_commands_test.cpp
  design_test.cpp
  eel_test.cpp
  examples_test.cpp
  fish_commands_test.cpp
  flows_test.cpp
  hydraulics_commands_test.cpp
  hydraulics_test.cpp
  hydrology_commands_test.cpp
  ini_test.cpp
  json_shape_test.cpp
  json_test.cpp
  lock_test.cpp
  monitoring_commands_test.cpp
  needs_test.cpp
  network_test.cpp
  pass_test.cpp
  profile_test.cpp
  properties_test.cpp
  rating_test.cpp
  readers_fuzz_test.cpp
  readme_test.cpp
  report_commands_test.cpp
  river_commands_test.cpp
  screen_test.cpp
  site_errors_test.cpp
  site_test.cpp
  species_test.cpp
  svg_test.cpp
  swim_test.cpp
  table_errors_test.cpp
  telemetry_test.cpp
  temperature_test.cpp
  text_test.cpp
  topics_test.cpp
  units_test.cpp
  ways_commands_test.cpp)
target_link_libraries(bafflewright_tests PRIVATE bafflewright::cli Catch2::Catch2WithMain)
target_include_directories(bafflewright_tests PRIVATE ${PROJECT_SOURCE_DIR}/src/cli)
target_compile_definitions(bafflewright_tests PRIVATE
  BAFFLEWRIGHT_EXAMPLES="${PROJECT_SOURCE_DIR}/examples")
bafflewright_warnings(bafflewright_tests)
bafflewright_coverage(bafflewright_tests)
bafflewright_sanitize(bafflewright_tests)
catch_discover_tests(bafflewright_tests)
