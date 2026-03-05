cmake_minimum_required(VERSION 3.16)
project(battery_charge_percent_tests C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

add_executable(test_battery_charge_percent
  test_battery_charge_percent.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/battery_charge_percent.c
)

target_include_directories(test_battery_charge_percent PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

add_test(NAME battery_charge_percent_tests COMMAND test_battery_charge_percent)
