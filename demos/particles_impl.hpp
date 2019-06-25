#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL.h>

#include "util/sdl.hpp"

#define NUM_PARTICLES 5000

namespace particles {

#define system(NAME) \
    template<typename S> int NAME(S&)

system(move);
system(accel);
system(damage);
system(fade);
system(draw);

#undef system

} // namespace particles
