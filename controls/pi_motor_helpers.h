#pragma once

#include "config/scalar.h"
#include "controls/pi_control.h"

// Derive PI current-controller gains from the motor's electrical params and a
// desired closed-loop bandwidth. Moved out of the motor module so that motor/
// has no dependency on controls/.
PiParams make_motor_pi_params(Scalar bandwidth, Scalar resistance,
                              Scalar inductance);
