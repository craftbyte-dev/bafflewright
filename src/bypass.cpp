#include "bafflewright/bypass.hpp"

#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/units.hpp"

namespace bw::bypass {
namespace {

void check(const Channel& c) {
    if (!(c.bed > 0) || !std::isfinite(c.bed)) {
        throw InputError("a bypass's bed is more than nothing wide");
    }
    if (!(c.sides >= 0) || !std::isfinite(c.sides)) {
        throw InputError("a bypass's banks lie at an upright or gentler slope");
    }
    if (!(c.slope > 0 && c.slope < 0.2)) {
        throw InputError("a bypass's bed slopes more than nothing and under one in five");
    }
    if (!(c.roughness > 0.01 && c.roughness < 0.3)) {
        throw InputError("a bypass's roughness is from 0.01 to 0.3");
    }
}

}  // namespace

double Channel::area(double depth) const {
    return (bed + sides * depth) * depth;
}

double Channel::wetted(double depth) const {
    return bed + 2 * depth * std::sqrt(1 + sides * sides);
}

double Channel::top(double depth) const {
    return bed + 2 * sides * depth;
}

double Channel::flow(double depth) const {
    if (depth <= 0) {
        return 0;
    }
    double a = area(depth);
    return a * std::pow(a / wetted(depth), 2.0 / 3.0) * std::sqrt(slope) / roughness;
}

double Channel::normal_depth(double q) const {
    check(*this);
    if (!(q > 0) || !std::isfinite(q)) {
        throw InputError("a bypass carries a flow of more than nothing");
    }
    double lo = 0;
    double hi = 1;
    while (flow(hi) < q) {
        hi *= 2;
        if (hi > 1e3) {
            throw InputError("no depth carries that flow");
        }
    }
    for (int i = 0; i < 100; ++i) {
        double mid = (lo + hi) / 2;
        (flow(mid) < q ? lo : hi) = mid;
    }
    return (lo + hi) / 2;
}

double strickler(double d50) {
    if (!(d50 > 0.001 && d50 < 3)) {
        throw InputError("a stone's median size is from 1 mm to 3 m");
    }
    return std::pow(d50, 1.0 / 6.0) / 21.1;
}

Water at(const Channel& c, double q) {
    double depth = c.normal_depth(q);
    double speed = q / c.area(depth);
    double hydraulic_depth = c.area(depth) / c.top(depth);
    return {depth, speed, hydraulics::froude(speed, hydraulic_depth),
            units::water * units::gravity * c.slope * speed};
}

}  // namespace bw::bypass
