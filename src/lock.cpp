#include "bafflewright/lock.hpp"

#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/units.hpp"

namespace bw::lock {
namespace {

void check(const Chamber& c) {
    if (!(c.area > 0) || !(c.depth > 0) || !(c.head > 0) || !(c.valve > 0) ||
        !std::isfinite(c.area + c.depth + c.head + c.valve)) {
        throw InputError("a lock's area, depth, head and valve are more than nothing");
    }
    if (!(c.valve < c.area)) {
        throw InputError("a lock's valve is smaller than its chamber");
    }
    if (!(c.coefficient > 0.2 && c.coefficient <= 1)) {
        throw InputError("a valve's discharge coefficient is from 0.2 to 1");
    }
}

}  // namespace

double fill_time(const Chamber& c) {
    check(c);
    return 2 * c.area * std::sqrt(c.head) /
           (c.coefficient * c.valve * std::sqrt(2 * units::gravity));
}

Cycle cycle(const Chamber& c, double attract, double exit) {
    if (!(attract >= 0) || !(exit >= 0)) {
        throw InputError("a lock stands open and full for nothing or more");
    }
    double t = fill_time(c);
    return {attract, t, exit, t};
}

double cycles_a_day(const Cycle& c) {
    if (!(c.total() > 0)) {
        throw InputError("a lock's cycle takes some time");
    }
    return std::floor(units::day / c.total());
}

double capacity(const Chamber& c, const Cycle& cy, double density) {
    check(c);
    if (!(density > 0)) {
        throw InputError("fish stand in a lock at a density of more than nothing");
    }
    return cycles_a_day(cy) * c.area * c.depth * density;
}

}  // namespace bw::lock
