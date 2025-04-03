#pragma once

#include <string>
#include <vector>

#include "bafflewright/species.hpp"

namespace bw::needs {

/// What a pass must give every fish it is built for, each figure set by the fish that asks the
/// most of it: the smallest step, the calmest pool, the widest slot, the longest and widest pool
/// and the deepest water. Each figure names the fish that sets it.
struct Needs {
    /// The largest step in level between pools, m.
    double drop;
    std::string drop_by;
    /// The most power a pool may take in, W/m3.
    double dissipation;
    std::string dissipation_by;
    /// The narrowest slot or notch, m: three times the thickest fish's width, and 0.15 m at the
    /// least, so a slot does not catch drift.
    double slot;
    std::string slot_by;
    /// The shortest clear length of a pool, three lengths of the longest fish, and the narrowest
    /// width, two of them, m.
    double pool_length;
    double pool_width;
    std::string pool_by;
    /// The shallowest water in a pool or over a notch, m: two and a half times the deepest fish's
    /// height, and 0.5 m in a pool at the least.
    double depth;
    std::string depth_by;
    /// The least head over a notch in a pool and weir pass, m: twice the deepest fish's height,
    /// and 0.2 m at the least.
    double notch;
};

/// What a pass must give a set of fish. Throws InputError for no fish.
Needs of(const std::vector<const species::Species*>& fish);

/// The least slot, pool and depth no pass is built smaller than, whatever its fish, m.
inline constexpr double least_slot = 0.15;
inline constexpr double least_depth = 0.5;
inline constexpr double least_notch = 0.2;

}  // namespace bw::needs
