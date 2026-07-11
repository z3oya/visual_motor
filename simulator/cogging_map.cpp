#include "simulator/cogging_map.h"

#include "util/math_constants.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

void generate_random_cogging_map(unsigned seed, int num_pole_pairs,
                                 std::array<Scalar, 3600>* out) {
    std::mt19937 gen;
    if (seed == 0) {
        std::random_device rd{};
        gen = std::mt19937{rd()};
    } else {
        gen = std::mt19937{seed};
    }
    std::normal_distribution<> d{0, 1};

    // cos terms are even idx, sin terms are odd idx
    std::array<Scalar, 12> fourier_coeffs;
    // arbitrarily choose some frequencies that might be dominant in the
    // cogging map, plus some fudging to make it look interesting
    std::array<int, 6> fourier_frequencies{
        1, num_pole_pairs, num_pole_pairs * 2 + 1, num_pole_pairs * 3 + 2,
        num_pole_pairs * 7 + 3, num_pole_pairs * 10 + 4};
    std::array<Scalar, 6> fourier_frequencies_scale{0.5, 1.5, 1.0, 1.5, 0.5, 0.25};

    for (int i = 0; i < 12; ++i) {
        fourier_coeffs[i] = d(gen) * fourier_frequencies_scale[i / 2];
    }

    for (int i = 0; i < out->size(); ++i) {
        const Scalar progress = Scalar(i) / out->size();
        Scalar val = 0;
        for (int n = 0; n < 6; ++n) {
            const Scalar k1 = fourier_coeffs[2 * n];
            const Scalar k2 = fourier_coeffs[2 * n + 1];
            const Scalar c =
                std::cos(progress * 2 * kPI * fourier_frequencies[n]);
            const Scalar s =
                std::sin(progress * 2 * kPI * fourier_frequencies[n]);
            val += k1 * c + k2 * s;
        }
        (*out)[i] = val;
    }

    // rescale to a max absolute value of 0.01 N.m
    Scalar max_abs = 0;
    for (const Scalar torque : *out) {
        max_abs = std::max(max_abs, std::abs(torque));
    }
    for (Scalar& torque : *out) {
        torque *= 0.01 / max_abs;
    }

    // sanity check energy conservation
    Scalar energy = 0;
    for (const Scalar torque : *out) {
        energy += torque;
    }
    energy *= 2 * kPI / out->size();
    if (std::abs(energy) > 1e-8) {
        printf("Energy conservation violated by cogging map\n");
    }
}
