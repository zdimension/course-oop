cmake_minimum_required(VERSION 3.20)
project(checkpoint_s05 LANGUAGES CXX)

add_library(components
    src/component.cpp
    src/resistor.cpp
    src/capacitor.cpp
    src/inductor.cpp
    src/series.cpp
    src/parallel.cpp
    src/filter_kind.cpp
    src/voltage_divider.cpp
    src/bode.cpp
)
target_include_directories(components PUBLIC include)
target_compile_features(components PUBLIC cxx_std_20)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(components PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(s05_demo main.cpp)
target_link_libraries(s05_demo PRIVATE components)

enable_testing()
add_executable(s05_tests tests.cpp)
target_link_libraries(s05_tests PRIVATE components)
add_test(NAME s05_tests COMMAND s05_tests)

# Plotting, only when Matplot++ is found (preset "plots", with vcpkg).
find_package(Matplot++ CONFIG QUIET)
if(Matplot++_FOUND)
    add_executable(s05_bode bode_demo.cpp ../../common/bode_plotter.cpp)
    target_include_directories(s05_bode PRIVATE ../../common)
    target_link_libraries(s05_bode PRIVATE components Matplot++::matplot)
endif()
