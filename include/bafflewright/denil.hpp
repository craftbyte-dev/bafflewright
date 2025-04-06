#pragma once

#include <vector>

#include "bafflewright/species.hpp"

namespace bw::denil {

/// A Denil pass: a steep straight channel lined with closely set baffles, each cut with a
/// U-shaped opening, that slow the water so fish swim up it without rest. It climbs a head in
/// flights, each no longer than the weakest fish swims against its water, with a resting pool
/// between two flights.
struct Channel {
    /// The slope of its floor, as a share.
    double slope;
    /// The width of the baffles' opening, m: about three fifths of the channel's.
    double opening;
    /// The water's depth over the bottom of the openings, m.
    double depth;
};

/// The flow down a plane Denil channel, m3/s, by Larinier's fit to model tests:
/// Q = 1.35 sqrt(g S b^5) (h / b)^1.584 with b the opening and h the depth over its bottom.
double flow(const Channel& c);

/// The water's mean speed through the openings, m/s: the flow over the opening's area.
double speed(const Channel& c);

/// A fish against a flight of the channel: how far it swims up its water before it tires.
struct Reach {
    const species::Species* fish;
    double distance;
    bool unlimited;
};

/// A Denil pass laid out for a head: its flights and resting pools, the longest flight every fish
/// gets up with a fifth of its reach to spare, and each fish's reach.
struct Layout {
    double flow;
    double speed;
    /// The channel's length along its floor, all flights together, m.
    double channel;
    double flight;
    int flights;
    int resting_pools;
    std::vector<Reach> reaches;
    /// The fish whose reach is shortest, which sets the flights.
    const species::Species* weakest;
};

/// Lays out a channel for a head and a set of fish at a water temperature. Throws InputError for a
/// slope outside 5 to 25 per cent, or a fish that does not get up the channel's water at all.
Layout lay_out(const Channel& c, double head, const std::vector<const species::Species*>& fish,
               double temperature);

/// The longest flight a fish's reach allows, as a share of it.
inline constexpr double margin = 0.8;

}  // namespace bw::denil
