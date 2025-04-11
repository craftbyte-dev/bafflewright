#include "bafflewright/culvert.hpp"

#include <cmath>
#include <limits>

#include "bafflewright/bypass.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/units.hpp"

namespace bw::culvert {

double leap_height(const species::Species& s, double temperature, double angle_degrees) {
    if (!(angle_degrees > 0 && angle_degrees <= 90)) {
        throw InputError("a leap is thrown up at more than nothing and at most upright");
    }
    if (!s.leaps) {
        return 0;
    }
    double u = swim::burst_speed(s, temperature) * std::sin(angle_degrees * units::pi / 180);
    return u * u / (2 * units::gravity);
}

double take_off(double fall) {
    return fall <= 0 ? 0 : 1.25 * fall;
}

double depth(const Box& b, double flow) {
    if (!(b.length > 0) || !(b.span > 0)) {
        throw InputError("a culvert's length and span are more than nothing");
    }
    if (!(b.perch >= 0) || !(b.pool >= 0)) {
        throw InputError("a culvert's perch and the pool below it are nothing or more");
    }
    bypass::Channel barrel{b.span, 0, b.slope, b.roughness};
    return barrel.normal_depth(flow);
}

Passage through(const Box& b, double flow, const species::Species& s, double temperature) {
    Passage p{};
    p.depth = depth(b, flow);
    p.speed = flow / (b.span * p.depth);
    swim::Ascent a = swim::best_ascent(s, p.speed, temperature);
    p.reach = a.unlimited ? std::numeric_limits<double>::infinity() : a.distance;
    if (b.perch > 0.05 && (leap_height(s, temperature) < b.perch || b.pool < take_off(b.perch))) {
        p.verdict = "the fall";
    } else if (p.depth < 2.5 * s.height * s.length) {
        p.verdict = "too shallow";
    } else if (a.stopped || p.reach < b.length) {
        p.verdict = "too fast";
    } else {
        p.verdict = "gets through";
    }
    return p;
}

}  // namespace bw::culvert
