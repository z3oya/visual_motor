#include "simulator/sim_step.h"
#include "simulator/sim_state.h"
#include <cmath>
#include <cstdio>

// Headless smoke test: drives step_simulation directly (no SDL/GUI) to verify
// the extracted stepping loop behaves sanely in each commutation mode and that
// sync_config_to_state populates the FOC PI gains (the former auto-PI bug).
// Each section uses a freshly constructed SimState so default member
// initializers zero the kinematic state.
int main() {
    // --- FOC mode: apply a desired torque and confirm the rotor moves ---
    {
        SimState state;
        init_sim_state(&state);
        CoggingMapRequest cogging_request;

        state.config.commutation_mode = kCommutationModeFOC;
        state.config.foc_desired_torque = 0.1;
        sync_config_to_state(&state, &cogging_request);

        const Scalar p_gain = state.foc.i_controller_params.p_gain;
        const Scalar i_gain = state.foc.i_controller_params.i_gain;
        if (p_gain == 0 || i_gain == 0) {
            printf("FAIL: auto PI gains not populated (p=%f i=%f)\n", p_gain,
                   i_gain);
            return 1;
        }

        const Scalar vel_before = state.motor.kinematic.rotor_angular_vel;
        for (int frame = 0; frame < 2000; ++frame) { // ~0.2s of sim time
            step_simulation_frame(&state);
        }
        const Scalar vel_after = state.motor.kinematic.rotor_angular_vel;

        if (!std::isfinite(vel_after) ||
            !std::isfinite(state.motor.kinematic.rotor_angle)) {
            printf("FAIL: non-finite state after FOC stepping (vel=%f)\n",
                   vel_after);
            return 1;
        }
        if (std::abs(vel_after - vel_before) < 1e-6) {
            printf("FAIL: rotor velocity did not change under FOC\n");
            return 1;
        }
        printf("FOC: p_gain=%f i_gain=%f vel %f -> %f\n", p_gain, i_gain,
               vel_before, vel_after);
    }

    // --- Six-step mode: should step without crashing / NaN ---
    {
        SimState state;
        init_sim_state(&state);
        CoggingMapRequest cogging_request;

        state.config.commutation_mode = kCommutationModeSixStep;
        sync_config_to_state(&state, &cogging_request);
        for (int frame = 0; frame < 1000; ++frame) {
            step_simulation_frame(&state);
        }
        if (!std::isfinite(state.motor.kinematic.rotor_angle)) {
            printf("FAIL: non-finite state after six-step stepping\n");
            return 1;
        }
        printf("Six-step: angle=%f vel=%f\n",
               state.motor.kinematic.rotor_angle,
               state.motor.kinematic.rotor_angular_vel);
    }

    // --- Manual mode: all gates LOW -> rotor stays at rest ---
    {
        SimState state;
        init_sim_state(&state);
        CoggingMapRequest cogging_request;

        state.config.commutation_mode = kCommutationModeManual;
        sync_config_to_state(&state, &cogging_request);
        for (int frame = 0; frame < 100; ++frame) {
            step_simulation_frame(&state);
        }
        if (std::abs(state.motor.kinematic.rotor_angular_vel) > 1e-9) {
            printf("FAIL: rotor moved under Manual mode with all gates LOW "
                   "(vel=%f)\n",
                   state.motor.kinematic.rotor_angular_vel);
            return 1;
        }
        printf("Manual: rotor at rest (vel=%f)\n",
               state.motor.kinematic.rotor_angular_vel);
    }

    // --- Cogging map regeneration request is honored ---
    {
        SimState state;
        init_sim_state(&state);
        CoggingMapRequest cogging_request;
        cogging_request.regenerate = true;
        cogging_request.random_seed = 42;
        sync_config_to_state(&state, &cogging_request);

        if (cogging_request.regenerate) {
            printf("FAIL: cogging request flag not consumed\n");
            return 1;
        }
        Scalar sum = 0;
        for (const Scalar v : state.config.motor_params.cogging_torque_map) {
            sum += std::abs(v);
        }
        if (sum == 0) {
            printf("FAIL: cogging map not regenerated\n");
            return 1;
        }
        printf("Cogging: regenerated map (sum|x|=%f)\n", sum);
    }

    printf("PASS\n");
    return 0;
}
