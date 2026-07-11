#pragma once

#include "board/board_state.h"
#include "config/scalar.h"
#include "controls/foc_state.h"
#include "motor/motor_state.h"
#include "simulator/sim_config.h"

// Simulation-internal state. The GUI does NOT write here; it writes to
// SimConfig and reads this via const&. Evolved by step_simulation.
struct SimState {
    Scalar time = 0;

    MotorState motor;   // electrical/kinematic are sim-internal; params mirrored from config
    BoardState board;   // gate.actual / dead_time_remaining / pwm.timer / level are sim-internal
    FocState foc;       // iq/id controllers, voltage_qd, timer are sim-internal

    SimConfig config;   // current input snapshot, synced before stepping
};

inline void init_sim_state(SimState* state) {
    init_sim_config(&state->config);
    init_motor_state(&state->motor);
    state->board.gate.dead_time = 2 * state->config.dt;
}
