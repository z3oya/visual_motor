#pragma once

#include "config/scalar.h"
#include "motor/motor_state.h"
#include <array>

constexpr int kCommutationModeManual = 0;
constexpr int kCommutationModeSixStep = 1;
constexpr int kCommutationModeFOC = 2;

// User-tunable configuration. The GUI writes here.
// Simulation-internal state (currents, angles, controller integrals) is NOT here;
// it lives in SimState and is evolved by step_simulation.
struct SimConfig {
    // driver
    bool paused = false;
    Scalar dt = 1.0 / 1000000; // sec, 1MHz
    int step_multiplier = 100;

    // load
    Scalar load_torque = 0;

    // commutation
    int commutation_mode = kCommutationModeManual;
    Scalar six_step_phase_advance = 0; // proportion of a cycle (-0.5 to 0.5)
    std::array<bool, 3> manual_gate_command = {}; // only used in Manual mode

    // FOC user params
    Scalar foc_desired_torque = 0.0;
    Scalar foc_update_period = 1.0 / 10000; // sec, 10kHz controller update
    bool foc_use_qd_decoupling = false;
    bool foc_use_cogging_compensation = false;
    bool foc_non_sinusoidal_drive_mode = false;
    bool foc_pi_anti_windup = true;
    bool foc_pi_auto = true;     // true = derive gains from foc_bandwidth
    Scalar foc_bandwidth = 10000;
    Scalar foc_p_gain = 0;       // used only when foc_pi_auto == false
    Scalar foc_i_gain = 0;       // used only when foc_pi_auto == false

    // board config mirror (sim-internal gate.actual / pwm.timer stay in SimState)
    Scalar bus_voltage = 24;
    Scalar gate_dead_time = 0;
    Scalar gate_diode_active_voltage = 1;
    Scalar pwm_resolution = 0; // 0 = infinite

    // motor params (GUI-tunable)
    MotorParams motor_params;
};

// GUI-issued command to regenerate the cogging torque map. Owned by the main
// loop; populated by run_gui, consumed (and reset) by sync_config_to_state.
struct CoggingMapRequest {
    bool regenerate = false;
    unsigned random_seed = 0; // 0 = draw a fresh seed from random_device
};

inline void init_sim_config(SimConfig* config) {
    init_motor_params(&config->motor_params);
}
