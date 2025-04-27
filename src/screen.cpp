#include "bafflewright/screen.hpp"

#include <array>
#include <cmath>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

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

namespace {

struct ShapeInfo {
    const char* name;
    double beta;
};

constexpr std::array<ShapeInfo, 4> shapes{{
    {"rectangular", 2.42},
    {"rounded-front", 1.83},
    {"rounded", 1.79},
    {"teardrop", 0.76},
}};

void check(const Bars& b) {
    if (!(b.gap > 0) || !(b.thickness > 0) || !std::isfinite(b.gap) ||
        !std::isfinite(b.thickness)) {
        throw InputError("a rack's gaps and bars are more than nothing");
    }
    if (!(b.angle > 0 && b.angle <= 90)) {
        throw InputError("a rack stands at more than 0 and at most 90 degrees to the flow");
    }
}

double radians(double degrees) {
    return degrees * units::pi / 180;
}

}  // namespace

const char* shape_name(Shape s) {
    return shapes[static_cast<std::size_t>(s)].name;
}

Shape shape_named(std::string_view name) {
    std::string n = text::lower(name);
    std::vector<std::string> names;
    for (std::size_t i = 0; i < shapes.size(); ++i) {
        if (n == shapes[i].name) {
            return static_cast<Shape>(i);
        }
        names.emplace_back(shapes[i].name);
    }
    auto near = text::nearest(n, names);
    throw InputError("no bar shape " + n + (near ? "; did you mean " + *near + "?" : ""));
}

double open_share(const Bars& b) {
    check(b);
    return b.gap / (b.gap + b.thickness);
}

double through_gaps(const Bars& b, double approach) {
    return approach / open_share(b);
}

double head_loss(const Bars& b, double approach) {
    check(b);
    double beta = shapes[static_cast<std::size_t>(b.shape)].beta;
    return beta * std::pow(b.thickness / b.gap, 4.0 / 3.0) * approach * approach /
           (2 * units::gravity) * std::sin(radians(b.angle));
}

double sweeping(const Bars& b, double speed) {
    check(b);
    return speed * std::cos(radians(b.angle));
}

double pressing(const Bars& b, double speed) {
    check(b);
    return speed * std::sin(radians(b.angle));
}

}  // namespace bw::screen
