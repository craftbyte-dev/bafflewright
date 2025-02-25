#include "bafflewright/swim.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::swim {
namespace {

constexpr double infinite = std::numeric_limits<double>::infinity();

// a fish that holds a speed for 200 minutes holds it for as long as it swims
constexpr double cruising_time = 200 * 60;

double length_of(const species::Species& s, double length) {
    double l = length == 0 ? s.length : length;
    if (!(l > 0) || !std::isfinite(l)) {
        throw InputError("a fish's length is more than nothing, not " + text::fixed(l, 3));
    }
    return l;
}

}  // namespace

double contraction_time(double length, double temperature) {
    if (!(length > 0)) {
        throw InputError("a fish's length is more than nothing");
    }
    if (!(temperature >= 0 && temperature <= 30)) {
        throw InputError("fish swim in water from 0 C to 30 C, not " + text::fixed(temperature, 1) +
                         " C");
    }
    return 0.040 * std::pow(length, 0.26) * std::pow(2.0, (15 - temperature) / 10);
}

double burst_speed(const species::Species& s, double temperature, double length) {
    double l = length_of(s, length);
    double stride = s.mode == species::Mode::anguilliform ? 0.3 : 0.7;
    return stride * l / (2 * contraction_time(l, temperature));
}

double cruising_speed(const species::Species& s, double length) {
    double l = length_of(s, length);
    return l * (std::log(cruising_time) - s.endurance_a) / s.endurance_b;
}

double endurance(const species::Species& s, double speed, double length) {
    double l = length_of(s, length);
    if (speed <= cruising_speed(s, l)) {
        return infinite;
    }
    return std::exp(s.endurance_a + s.endurance_b * speed / l);
}

Ascent best_ascent(const species::Species& s, double water, double temperature, double length) {
    double l = length_of(s, length);
    if (!(water >= 0) || !std::isfinite(water)) {
        throw InputError("the water's speed is nothing or more");
    }
    double burst = burst_speed(s, temperature, l);
    double cruise = cruising_speed(s, l);
    if (water < cruise) {
        // it goes on at its cruising speed and never tires
        return {cruise, infinite, infinite, true, false};
    }
    if (burst <= water) {
        return {burst, 0, 0, false, true};
    }
    // the distance (U - water) T(U) is greatest where its slope is nothing: U = water - L / b
    double best = water - l / s.endurance_b;
    double speed = std::clamp(best, cruise, burst);
    double time = std::exp(s.endurance_a + s.endurance_b * speed / l);
    return {speed, (speed - water) * time, time, false, false};
}

double fastest_water(const species::Species& s, double distance, double temperature,
                     double length) {
    if (!(distance > 0) || !std::isfinite(distance)) {
        throw InputError("a distance to swim is more than nothing");
    }
    double l = length_of(s, length);
    double lo = 0;
    double hi = burst_speed(s, temperature, l);
    for (int i = 0; i < 80; ++i) {
        double mid = (lo + hi) / 2;
        Ascent a = best_ascent(s, mid, temperature, l);
        if (a.unlimited || a.distance >= distance) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return lo;
}

}  // namespace bw::swim
