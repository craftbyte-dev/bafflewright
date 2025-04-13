#include "bafflewright/barrier.hpp"

#include <algorithm>
#include <cmath>

#include "bafflewright/culvert.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/swim.hpp"

namespace bw::barrier {
namespace {

void check(const Structure& s) {
    if (!(s.drop >= 0) || !(s.depth >= 0) || !(s.pool >= 0) || !std::isfinite(s.drop) ||
        !std::isfinite(s.depth) || !std::isfinite(s.pool)) {
        throw InputError("a structure's fall, depth and pool are nothing or more");
    }
    if (!(s.slope > 0) || !std::isfinite(s.slope)) {
        throw InputError("a structure's face slopes more than nothing");
    }
}

// a leaper at an upright fall: clear with room, or barely, or not at all
Score leap(const Structure& s, const species::Species& fish, double temperature) {
    double height = culvert::leap_height(fish, temperature);
    if (s.pool < culvert::take_off(s.drop)) {
        return {low, "the pool is too shallow to leap from"};
    }
    if (height >= 1.5 * s.drop) {
        return {free, "leaps it with room"};
    }
    if (height >= s.drop) {
        return {high, "leaps it at a stretch"};
    }
    return {impassable, "the fall is higher than it leaps"};
}

// a swimmer up a sloping face: the water runs as fast as the fall makes it
Score swim_up(const Structure& s, const species::Species& fish, double temperature) {
    double face = s.drop * std::sqrt(1 + 1 / (s.slope * s.slope));
    double speed = hydraulics::jet_speed(s.drop);
    swim::Ascent a = swim::best_ascent(fish, speed, temperature);
    if (a.unlimited || a.distance >= 2 * face) {
        return {free, "swims up its face"};
    }
    if (a.distance >= face) {
        return {high, "swims up its face at a stretch"};
    }
    if (a.distance >= 0.5 * face) {
        return {low, "tires halfway up its face"};
    }
    return {impassable, "its face runs too fast"};
}

}  // namespace

Score score(const Structure& s, const species::Species& fish, double temperature) {
    check(s);
    if (s.drop <= 0.05) {
        return {free, "drowned out, no fall to speak of"};
    }
    double need = 2.5 * fish.height * fish.length;
    if (s.depth < 0.4 * need) {
        return {impassable, "too little water over the crest"};
    }
    Score swum = s.slope >= 1 ? Score{impassable, "an upright fall it does not leap"}
                              : swim_up(s, fish, temperature);
    // a fish swimming over the crest needs water to swim in; one leaping it does not
    if (s.depth < need && swum.passability > low) {
        swum = {low, "shallow water over the crest"};
    }
    Score best = swum;
    if (fish.leaps) {
        Score jumped = leap(s, fish, temperature);
        if (jumped.passability > best.passability) {
            best = jumped;
        }
    }
    return best;
}

std::string band(double p) {
    if (p >= free) {
        return "free";
    }
    if (p >= high) {
        return "high";
    }
    if (p >= low) {
        return "low";
    }
    return "none";
}

}  // namespace bw::barrier
