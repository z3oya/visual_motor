#pragma once

#include "simulator/sim_config.h"
#include "simulator/sim_state.h"

// Sync SimConfig into the simulation-internal state:
//   - board: bus_voltage / gate.dead_time / gate.diode_active_voltage / pwm.resolution
//   - board.gate.commanded: copied from config.manual_gate_command (Manual mode only)
//   - motor.params: copied from config.motor_params (including cogging_torque_map)
//   - foc.period: from config.foc_update_period
//   - foc.i_controller_params: auto mode recomputes via make_motor_pi_params,
//     manual mode uses config.foc_p_gain / foc_i_gain
//   - if cogging_request->regenerate: regenerates the cogging map and resets the flag
// Called once per frame, before stepping. This is the single config->state copy
// point and the only place make_motor_pi_params is invoked.
void sync_config_to_state(SimState* state, CoggingMapRequest* cogging_request);

// Advance the simulation by num_substeps steps of state->config.dt each.
// Reads config; mutates motor / board / foc / time. No SDL, no GUI, no rendering.
void step_simulation(SimState* state, int num_substeps);

inline void step_simulation_frame(SimState* state) {
    step_simulation(state, state->config.step_multiplier);
}
