#pragma once

#include "config/scalar.h"
#include <array>

// Generate a random cogging torque map via a Fourier series with randomly
// drawn coefficients. The map is rescaled to a max absolute value of 0.01 N.m.
// seed == 0 draws a fresh seed from std::random_device.
void generate_random_cogging_map(unsigned seed, int num_pole_pairs,
                                 std::array<Scalar, 3600>* out);
