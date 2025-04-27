#pragma once

#include <string_view>
#include <vector>

#include "bafflewright/species.hpp"

namespace bw::screen {

/// What a screen across an intake must hold to for a young fish of a length to get away from it:
/// water no faster coming at it than the fish cruises, and gaps no wider than the fish is thick.
struct Limit {
    const species::Species* fish;
    double length;
    double approach;
    double gap;
};

/// The limit for a fish at a length: its cruising speed and its width.
Limit limit(const species::Species& s, double length);

/// The strictest of several fish's limits: the slowest approach and the narrowest gap, each with
/// the fish that sets it.
struct Governing {
    double approach;
    const species::Species* approach_by;
    double gap;
    const species::Species* gap_by;
};

Governing strictest(const std::vector<Limit>& limits);

/// A screen sized for a flow: the wetted area the approach limit asks for, and how wide it is at a
/// depth of water.
struct Size {
    double area;
    double width;
};

/// The screen a flow needs at an approach speed and a depth. Throws InputError for a flow, speed
/// or depth that is not more than nothing.
Size size_for(double flow, double approach, double depth);

/// The shapes of bar Kirschmer measured, by the loss each makes.
enum class Shape { rectangular, rounded_front, rounded, teardrop };

/// The name of a shape as written on the command line.
const char* shape_name(Shape s);

/// The shape of a name; an InputError naming the shapes there are when it is none of them.
Shape shape_named(std::string_view name);

/// A rack of bars: the gap between two, a bar's thickness across the flow, its shape, and the
/// angle the rack stands at to the flow, 90 degrees square across it.
struct Bars {
    double gap;
    double thickness;
    Shape shape;
    double angle;
};

/// The rack's share of its area that is open.
double open_share(const Bars& b);

/// How fast the water goes through the gaps, m/s, at an approach speed square to the rack.
double through_gaps(const Bars& b, double approach);

/// The head the rack loses at an approach speed, m, by Kirschmer:
/// beta (t / s)^(4/3) v^2 / 2g sin a, with beta from the bars' shape.
double head_loss(const Bars& b, double approach);

/// The water's speed along a rack set at an angle, m/s, that sweeps fish past it to a bypass:
/// the share of the speed along the rack, and the share square to it that presses them on it.
double sweeping(const Bars& b, double speed);
double pressing(const Bars& b, double speed);

}  // namespace bw::screen
