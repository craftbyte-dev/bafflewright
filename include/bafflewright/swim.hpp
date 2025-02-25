#pragma once

#include "bafflewright/species.hpp"

namespace bw::swim {

/// The shortest time a fish's swimming muscle takes to contract, s. It grows with the fish's
/// length and doubles for every ten degrees the water is colder than 15 C, so a fish is slowest
/// in a cold spring.
double contraction_time(double length, double temperature);

/// The fastest a fish swims, for a few seconds, m/s: a stride of its length for every two
/// contractions, 0.7 of a length for a fish that swims with its tail and 0.3 for one that swims
/// with its whole body. A length of 0 is the species' design length.
double burst_speed(const species::Species& s, double temperature, double length = 0);

/// The speed a fish keeps up for 200 minutes and so for as long as it likes, m/s.
double cruising_speed(const species::Species& s, double length = 0);

/// How long a fish holds a speed, s: without end at or below its cruising speed, by its fatigue
/// curve above it.
double endurance(const species::Species& s, double speed, double length = 0);

/// The way a fish best gets up a run of water against it: the speed it swims at, how far it gets
/// before it tires and how long that takes. A fish swimming faster tires sooner, so the farthest
/// it gets is at the speed where the two balance, no faster than its burst.
struct Ascent {
    /// The fish's own speed through the water, m/s.
    double speed;
    /// How far it gets over the ground, m; infinite when it cruises faster than the water.
    double distance;
    /// How long it is swimming, s.
    double time;
    /// It cruises faster than the water runs, and so goes as far as it needs.
    bool unlimited;
    /// Even its burst is no faster than the water, and so it does not get up at all.
    bool stopped;
};

/// The best ascent against water running at `water` m/s. Throws InputError for a negative water
/// speed or a length that is not positive.
Ascent best_ascent(const species::Species& s, double water, double temperature, double length = 0);

/// The fastest water a fish gets `distance` metres up, m/s, found by halving.
double fastest_water(const species::Species& s, double distance, double temperature,
                     double length = 0);

}  // namespace bw::swim
