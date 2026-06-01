#pragma once

#include "config/scalar.h"
#include "sim_state.h"
#include "util/rolling_buffer.h"
#include <array>
#include <cstdint>

constexpr int kNumRollingPts = 200;

struct AutoScroller {
    float last_y_min = -10;
    float last_y_max = 10;
    float last_y_range = last_y_max - last_y_min;
    bool can_trigger_auto_scroll = false;
};

struct AutoScrollers {
    AutoScroller torque;
    AutoScroller power;
    AutoScroller angular_vel;
};

struct PlotWindowConfig {
    bool window_open = true;
    bool foc_only = false;
};

struct RollingBuffers {

    RollingBufferContext ctx{kNumRollingPts};

    std::array<Scalar, kNumRollingPts> timestamps;

    std::array<std::array<Scalar, kNumRollingPts>, 3> phase_vs;
    std::array<std::array<Scalar, kNumRollingPts>, 3> phase_currents;
    std::array<std::array<Scalar, kNumRollingPts>, 3> bEmfs;
    std::array<std::array<Scalar, kNumRollingPts>, 3> normed_bEmfs;
    std::array<Scalar, kNumRollingPts> torque;
    std::array<Scalar, kNumRollingPts> rotor_angular_vel;
    std::array<Scalar, kNumRollingPts> pwm_level;
    std::array<std::array<Scalar, kNumRollingPts>, 3> pwm_duties;
    std::array<std::array<Scalar, kNumRollingPts>, 3> gate_states;
    std::array<Scalar, kNumRollingPts> current_q;
    std::array<Scalar, kNumRollingPts> current_d;
    std::array<Scalar, kNumRollingPts> current_q_err;
    std::array<Scalar, kNumRollingPts> current_q_integral;
    std::array<Scalar, kNumRollingPts> current_d_err;
    std::array<Scalar, kNumRollingPts> current_d_integral;
    std::array<Scalar, kNumRollingPts> power_draw; // power drawn from v_bus
};

std::string to_csv(const RollingBuffers& rolling_buffers);

struct VizOptions {
    bool use_rotor_frame = true; // space vector viz
    float rolling_history = 1;   // sec
    std::array<bool, 3> coil_visible = {true, false, false};
    bool advanced_motor_config = false;

    PlotWindowConfig plot_angular_vel    = {true, false};
    PlotWindowConfig plot_torque         = {true, false};
    PlotWindowConfig plot_power          = {true, false};
    PlotWindowConfig plot_currents       = {true, false};
    PlotWindowConfig plot_gate           = {true, false};
    PlotWindowConfig plot_pwm            = {false, true};
    PlotWindowConfig plot_current_qd     = {true, false};
    PlotWindowConfig plot_current_qd_err = {false, true};
    PlotWindowConfig plot_current_qd_int = {false, true};
    bool show_about = false;
};

struct VizData {
    std::array<Scalar, 50> circle_xs;
    std::array<Scalar, 50> circle_ys;
    std::array<uint32_t, 3> coil_colors;

    RollingBuffers rolling_buffers;
    AutoScrollers auto_scrollers;
};

void init_viz_data(VizData* viz_data);

void update_rolling_buffers(const Scalar time, const BoardState& board,
                            const MotorState& motor, const FocState& foc,
                            RollingBuffers* buffers);

void run_gui(VizData& viz_data, VizOptions* viz_options,
             SimState* sim_state);
