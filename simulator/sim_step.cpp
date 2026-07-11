#include "simulator/sim_step.h"

#include "board/gate_state.h"
#include "board/pwm_state.h"
#include "config/scalar.h"
#include "controls/foc.h"
#include "controls/pi_control.h"
#include "controls/pi_motor_helpers.h"
#include "controls/six_step.h"
#include "controls/space_vector_modulation.h"
#include "motor/motor.h"
#include "motor/motor_state.h"
#include "simulator/cogging_map.h"
#include "util/clarke_transform.h"
#include "util/rotation.h"
#include "util/time.h"
#include <array>
#include <complex>

void sync_config_to_state(SimState* state, CoggingMapRequest* cogging_request) {
    SimConfig& cfg = state->config;

    if (cogging_request && cogging_request->regenerate) {
        generate_random_cogging_map(cogging_request->random_seed,
                                    cfg.motor_params.num_pole_pairs,
                                    &cfg.motor_params.cogging_torque_map);
        cogging_request->regenerate = false;
    }

    state->board.bus_voltage = cfg.bus_voltage;
    state->board.gate.dead_time = cfg.gate_dead_time;
    state->board.gate.diode_active_voltage = cfg.gate_diode_active_voltage;
    state->board.pwm.resolution = cfg.pwm_resolution;

    if (cfg.commutation_mode == kCommutationModeManual) {
        state->board.gate.commanded = cfg.manual_gate_command;
    }

    state->motor.params = cfg.motor_params;
    state->foc.period = cfg.foc_update_period;

    if (cfg.foc_pi_auto) {
        state->foc.i_controller_params = make_motor_pi_params(
            cfg.foc_bandwidth, cfg.motor_params.phase_resistance,
            cfg.motor_params.phase_inductance);
    } else {
        state->foc.i_controller_params.p_gain = cfg.foc_p_gain;
        state->foc.i_controller_params.i_gain = cfg.foc_i_gain;
    }
}

// Composes the FOC building blocks (controls/foc.h) with the anti-windup,
// inverse Park, qd decoupling and PWM duty computation that were previously
// inlined in the simulator main loop. File-local: not part of the public API.
static void step_foc_orchestration(const Scalar dt, const bool new_pwm_cycle,
                                   SimState* state) {
    const SimConfig& cfg = state->config;

    if (periodic_timer(state->foc.period, dt, &state->foc.timer)) {
        Scalar desired_torque = cfg.foc_desired_torque;
        if (cfg.foc_use_cogging_compensation) {
            desired_torque -= interp_cogging_torque(
                state->motor.kinematic.rotor_angle,
                state->motor.params.cogging_torque_map);
        }

        std::complex<Scalar> desired_current_qd;
        if (cfg.foc_non_sinusoidal_drive_mode) {
            desired_current_qd =
                get_desired_current_qd_non_sinusoidal(desired_torque, state->motor);
        } else {
            desired_current_qd = get_desired_current_qd(
                desired_torque, state->motor.params.normed_bEmf_coeffs(0));
        }

        step_foc_current_controller(desired_current_qd, state->motor,
                                    &state->foc);

        // anti-windup
        if (cfg.foc_pi_anti_windup) {
            const Scalar voltage_qd_norm = std::abs(state->foc.voltage_qd);
            if (voltage_qd_norm >
                state->board.bus_voltage * kClarkeScale) {
                const std::complex<Scalar> voltage_qd_saturation =
                    state->foc.voltage_qd *
                    (state->board.bus_voltage * kClarkeScale /
                     voltage_qd_norm);
                // unwind integral terms
                pi_unwind(state->foc.i_controller_params,
                          voltage_qd_saturation.real(),
                          &state->foc.iq_controller);
                pi_unwind(state->foc.i_controller_params,
                          voltage_qd_saturation.imag(),
                          &state->foc.id_controller);
            }
        }
    }

    // assert the requested qd voltage with PWM
    if (new_pwm_cycle) {
        const std::complex<Scalar> inv_park_transform = get_rotation(
            get_q_axis_electrical_angle(state->motor.params.num_pole_pairs,
                                        state->motor.kinematic.rotor_angle));

        std::complex<Scalar> voltage_ab =
            inv_park_transform * state->foc.voltage_qd;

        if (cfg.foc_use_qd_decoupling) {
            const std::complex<Scalar> existing_back_emf_ab =
                clarke_transform(state->motor.electrical.normed_bEmfs) *
                state->motor.kinematic.rotor_angular_vel;
            voltage_ab += existing_back_emf_ab;
        }

        state->board.pwm.duties =
            get_pwm_duties(state->board.bus_voltage, voltage_ab);
    }
}

void step_simulation(SimState* state, const int num_substeps) {
    const Scalar dt = state->config.dt;
    const Scalar load_torque = state->config.load_torque;
    const int commutation_mode = state->config.commutation_mode;
    const Scalar six_step_phase_advance = state->config.six_step_phase_advance;

    for (int i = 0; i < num_substeps; ++i) {
        const bool new_pwm_cycle = step_pwm_state(dt, &state->board.pwm);

        std::array<bool, 3> gate_command = {};

        // update relevant commutation modes
        if (commutation_mode == kCommutationModeManual) {
            // maintain the existing gate command set from the GUI via sync
            gate_command = state->board.gate.commanded;
        }

        if (commutation_mode == kCommutationModeSixStep) {
            gate_command = six_step_commutate(
                get_electrical_angle(state->motor.params.num_pole_pairs,
                                     state->motor.kinematic.rotor_angle),
                six_step_phase_advance);
        }

        if (commutation_mode == kCommutationModeFOC) {
            step_foc_orchestration(dt, new_pwm_cycle, state);
            gate_command = get_pwm_gate_command(state->board.pwm);
        }

        state->board.gate.commanded = gate_command;
        update_gate_state(dt, &state->board.gate);

        const Eigen::Matrix<Scalar, 3, 1> pole_voltages = get_pole_voltages(
            state->board.bus_voltage, state->motor.electrical.phase_currents,
            state->board.gate);

        step_motor(dt, load_torque, pole_voltages, &state->motor);

        state->time += dt;
    }
}
