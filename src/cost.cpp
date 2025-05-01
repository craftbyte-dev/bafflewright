#include "bafflewright/cost.hpp"

#include <cmath>

#include "bafflewright/design.hpp"
#include "bafflewright/error.hpp"

namespace bw::cost {

Quantities of(const pass::Pass& p, double water) {
    if (!(water > 0) || !std::isfinite(water)) {
        throw InputError("the water in a pass's pools is more than nothing deep");
    }
    Quantities q{};
    q.length = p.length();
    // a pool and weir pass's pools lie deeper than its notches
    q.height = water + p.pool_depth + freeboard;
    double outside = p.pool_width + 2 * side_thickness;
    q.dig = q.length * (outside + 1) * (q.height + floor_thickness);
    q.floor = q.length * outside * floor_thickness;
    q.sides = 2 * q.length * q.height * side_thickness;
    // each cross wall fills the pool's width but for its opening, to the walls' top
    double opening = p.type == pass::Type::vertical_slot ? p.slot * q.height : p.slot * 0.5;
    double wall_face = p.pool_width * q.height - opening;
    q.cross = p.slots * wall_face * design::wall;
    // both faces of the side walls inside and out, and of every cross wall
    q.shutters = 4 * q.length * q.height + 2 * p.slots * wall_face;
    return q;
}

Price price(const Quantities& q, const Rates& r) {
    if (!(r.dig >= 0) || !(r.concrete >= 0) || !(r.shutters >= 0) ||
        !(r.contingency >= 0 && r.contingency < 5)) {
        throw InputError("prices are nothing or more, and the contingency under five times");
    }
    Price p{};
    p.dig = q.dig * r.dig;
    p.concrete = q.concrete() * r.concrete;
    p.shutters = q.shutters * r.shutters;
    p.works = p.dig + p.concrete + p.shutters;
    p.total = p.works * (1 + r.contingency);
    return p;
}

}  // namespace bw::cost
