#pragma once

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

}  // namespace bw::screen
