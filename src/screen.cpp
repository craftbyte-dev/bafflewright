#include "bafflewright/screen.hpp"

#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"

namespace bw::screen {

Limit limit(const species::Species& s, double length) {
    if (!(length > 0.01 && length <= s.length)) {
        throw InputError("a young fish's length is from 1 cm to its kind's design length");
    }
    return {&s, length, swim::cruising_speed(s, length), s.width * length};
}

Governing strictest(const std::vector<Limit>& limits) {
    if (limits.empty()) {
        throw InputError("a screen is set for one fish or more");
    }
    Governing g{limits.front().approach, limits.front().fish, limits.front().gap,
                limits.front().fish};
    for (const Limit& l : limits) {
        if (l.approach < g.approach) {
            g.approach = l.approach;
            g.approach_by = l.fish;
        }
        if (l.gap < g.gap) {
            g.gap = l.gap;
            g.gap_by = l.fish;
        }
    }
    return g;
}

Size size_for(double flow, double approach, double depth) {
    if (!(flow > 0) || !(approach > 0) || !(depth > 0) || !std::isfinite(flow)) {
        throw InputError("a screen's flow, approach and depth are more than nothing");
    }
    double area = flow / approach;
    return {area, area / depth};
}

}  // namespace bw::screen
