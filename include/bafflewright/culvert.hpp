#pragma once

#include <string>
#include <vector>

#include "bafflewright/species.hpp"

namespace bw::culvert {

/// The highest a fish leaps out of the water, m: its burst thrown up at an angle, (U sin a)^2 / 2g.
/// Nothing for a fish that does not leap.
double leap_height(const species::Species& s, double temperature, double angle_degrees = 60);

/// The depth of pool a fish needs under a fall to leap it, m: a deep take off for the burst, one
/// and a quarter times the fall, as Stuart found with salmon.
double take_off(double fall);

/// A box culvert: a concrete barrel under a road or track the river runs through.
struct Box {
    double length;
    double span;
    double slope;
    double roughness;
    /// How far its outlet's floor stands above the water below it, m: a culvert whose outlet is
    /// perched makes a fall a fish must leap.
    double perch;
    /// The depth of the pool below the outlet, m.
    double pool;
};

/// The water through a culvert at a flow, and a fish's way through it.
struct Passage {
    double depth;
    double speed;
    /// What holds the fish back, or "gets through": "the fall", "too shallow", "too fast".
    std::string verdict;
    /// How far it swims up the barrel's water before it tires, m; infinite when it cruises.
    double reach;
};

/// The water in a culvert at a flow, by Manning in its rectangular barrel.
double depth(const Box& b, double flow);

/// A fish's way up a culvert at a flow and a water temperature: it must leap the outlet's fall
/// from a deep enough pool, find water two and a half times its height deep, and get the whole
/// barrel's length before it tires.
Passage through(const Box& b, double flow, const species::Species& s, double temperature);

}  // namespace bw::culvert
