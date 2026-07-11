cmake_minimum_required(VERSION 3.16)
project(biro VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BIRO_BUILD_TESTS "Build tests" ON)

add_subdirectory(third_party)

# ========== Project Libraries ==========

# config (header-only)
add_library(scalar INTERFACE)
target_include_directories(scalar INTERFACE ${PROJECT_SOURCE_DIR})

# util - header-only
foreach(lib math_constants time rolling_buffer rotation quantization sine_series)
    add_library(${lib} INTERFACE)
    target_include_directories(${lib} INTERFACE ${PROJECT_SOURCE_DIR})
endforeach()

add_library(conversions INTERFACE)
target_include_directories(conversions INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(conversions INTERFACE eigen)

# util - compiled
add_library(clarke_transform STATIC util/clarke_transform.cpp)
target_include_directories(clarke_transform PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(clarke_transform PUBLIC conversions eigen)

# board (all header-only)
add_library(gate_state INTERFACE)
target_include_directories(gate_state INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(gate_state INTERFACE scalar eigen)

add_library(pwm_state INTERFACE)
target_include_directories(pwm_state INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(pwm_state INTERFACE scalar quantization time)

add_library(board_state INTERFACE)
target_include_directories(board_state INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(board_state INTERFACE scalar gate_state pwm_state)

# global_debug
add_library(global_debug STATIC global_debug/global_debug.cpp)
target_include_directories(global_debug PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/global_debug ${PROJECT_SOURCE_DIR})

# controls
add_library(pi_control STATIC controls/pi_control.cpp)
target_include_directories(pi_control PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(pi_control PUBLIC scalar)

add_library(pi_motor_helpers STATIC controls/pi_motor_helpers.cpp)
target_include_directories(pi_motor_helpers PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(pi_motor_helpers PUBLIC scalar pi_control)

add_library(six_step STATIC controls/six_step.cpp)
target_include_directories(six_step PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(six_step PUBLIC scalar math_constants)

add_library(foc_state INTERFACE)
target_include_directories(foc_state INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(foc_state INTERFACE scalar pi_control)

add_library(foc STATIC controls/foc.cpp)
target_include_directories(foc PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(foc PUBLIC motor_state clarke_transform conversions rotation foc_state)

add_library(space_vector_modulation STATIC controls/space_vector_modulation.cpp)
target_include_directories(space_vector_modulation PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(space_vector_modulation PUBLIC global_debug eigen math_constants
                      clarke_transform conversions scalar)

# simulator libs
add_library(motor_state STATIC motor/motor_state.cpp)
target_include_directories(motor_state PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(motor_state PUBLIC scalar eigen math_constants sine_series)

add_library(motor STATIC motor/motor.cpp)
target_include_directories(motor PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(motor PUBLIC scalar eigen sine_series motor_state)

add_library(sim_state INTERFACE)
target_include_directories(sim_state INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(sim_state INTERFACE scalar gate_state foc_state motor_state eigen)

add_library(cogging_map STATIC simulator/cogging_map.cpp)
target_include_directories(cogging_map PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(cogging_map PUBLIC scalar math_constants)

add_library(sim_step STATIC simulator/sim_step.cpp)
target_include_directories(sim_step PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(sim_step PUBLIC scalar board_state foc pi_control pi_motor_helpers
                      six_step space_vector_modulation motor motor_state clarke_transform
                      rotation time cogging_map sim_state)

add_library(gui STATIC simulator/gui.cpp)
target_include_directories(gui PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(gui PUBLIC pwm_state board_state scalar foc_state pi_control
                      imgui_base implot clarke_transform conversions math_constants
                      rolling_buffer rotation sine_series motor motor_state sim_state)

# wrappers
add_library(sdl_context STATIC wrappers/sdl_context.cpp)
target_include_directories(sdl_context PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(sdl_context PUBLIC sdl2)

add_library(sdl_imgui STATIC wrappers/sdl_imgui_context.cpp)
target_include_directories(sdl_imgui PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(sdl_imgui PUBLIC sdl2 imgui_sdl)

# ========== Executables ==========

add_executable(simulator simulator/simulator.cpp)
target_link_libraries(simulator PRIVATE gui sim_step glad imgui_sdl implot
                      sdl_context sdl_imgui)
if(NOT WIN32)
    target_link_libraries(simulator PRIVATE stdc++fs)
endif()

add_executable(single_phase_model experiments/single_phase_model.cpp)
target_include_directories(single_phase_model PRIVATE ${PROJECT_SOURCE_DIR})
target_link_libraries(single_phase_model PRIVATE pi_control rolling_buffer time
                      sdl_context sdl_imgui glad implot)

# ========== Tests ==========

if(BIRO_BUILD_TESTS)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/release-1.10.0.zip
        URL_HASH SHA256=94c634d499558a76fa649edb13721dce6e98fb1e7018dfaeba3cd7a083945e91
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(pi_control_test controls/pi_control_test.cpp)
    target_link_libraries(pi_control_test PRIVATE scalar global_debug pi_control gtest_main)
    add_test(NAME pi_control_test COMMAND pi_control_test)

    add_executable(space_vector_modulation_test controls/space_vector_modulation_test.cpp)
    target_link_libraries(space_vector_modulation_test PRIVATE pwm_state scalar global_debug
                          clarke_transform conversions math_constants
                          space_vector_modulation gtest_main)
    add_test(NAME space_vector_modulation_test COMMAND space_vector_modulation_test)

    add_executable(clarke_transform_test util/clarke_transform_test.cpp)
    target_link_libraries(clarke_transform_test PRIVATE clarke_transform scalar gtest_main)
    add_test(NAME clarke_transform_test COMMAND clarke_transform_test)

    add_executable(quantization_test util/quantization_test.cpp)
    target_link_libraries(quantization_test PRIVATE quantization scalar gtest_main)
    add_test(NAME quantization_test COMMAND quantization_test)

    add_executable(sine_series_test util/sine_series_test.cpp)
    target_link_libraries(sine_series_test PRIVATE sine_series scalar gtest_main)
    add_test(NAME sine_series_test COMMAND sine_series_test)

    add_executable(sim_step_smoke_test simulator/sim_step_smoke_test.cpp)
    target_link_libraries(sim_step_smoke_test PRIVATE sim_step scalar)
    add_test(NAME sim_step_smoke_test COMMAND sim_step_smoke_test)
endif()
