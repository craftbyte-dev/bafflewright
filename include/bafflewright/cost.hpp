#pragma once

#include "bafflewright/pass.hpp"

namespace bw::cost {

/// What a pass's concrete channel takes to build: the ground dug out for it, the concrete of its
/// floor, side walls and cross walls, and the shuttering the concrete is cast against.
struct Quantities {
    /// The channel's length over its pools and its height, from floor to wall top, m.
    double length;
    double height;
    double dig;
    double floor;
    double sides;
    double cross;
    /// The stone a bypass's bed and banks are lined with, m3.
    double stone = 0;
    double concrete() const { return floor + sides + cross; }
    /// The faces shuttered, m2.
    double shutters;
};

/// The thickness of the floor and the side walls, m, and the freeboard above the highest water.
inline constexpr double floor_thickness = 0.3;
inline constexpr double side_thickness = 0.3;
inline constexpr double freeboard = 0.3;

/// The quantities for a pass whose water stands at most `water` deep in its pools. A concrete
/// channel is dug out to its floor's underside and a metre wider than it, and a cross wall is
/// solid save for its slot or notch. A bypass is dug to its section with a freeboard, lined with
/// half a metre of stone, and given a concrete sill at its inlet.
Quantities of(const pass::Pass& p, double water);

/// The prices the quantities are priced at, in the money a user works in.
struct Rates {
    double dig = 25;
    double concrete = 420;
    double shutters = 55;
    double stone = 85;
    /// The share added for design, the site's setting up and what is not foreseen.
    double contingency = 0.30;
};

/// A pass's price: each part, the sum and the sum with its contingency.
struct Price {
    double dig;
    double concrete;
    double shutters;
    double stone;
    double works;
    double total;
};

Price price(const Quantities& q, const Rates& r);

}  // namespace bw::cost
