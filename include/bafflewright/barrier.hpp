#pragma once

#include <string>
#include <vector>

#include "bafflewright/csv.hpp"
#include "bafflewright/species.hpp"

namespace bw::barrier {

/// A structure across a river as a walkover survey finds it: the fall over it, the water over its
/// crest, the slope of its face and the pool under it.
struct Structure {
    std::string name;
    /// The fall from the water above to the water below, m.
    double drop;
    /// The water's depth over its crest, m.
    double depth;
    /// The slope of its face, as a share; 1 or more for an upright face.
    double slope;
    /// The depth of the pool under it, m.
    double pool;
};

/// How a fish fares at a structure: the share of the fish that get past it, as a coarse survey
/// scores it, 0, 0.3, 0.6 or 1, and why.
struct Score {
    double passability;
    std::string reason;
};

/// The passability bands a coarse survey scores in.
inline constexpr double impassable = 0;
inline constexpr double low = 0.3;
inline constexpr double high = 0.6;
inline constexpr double free = 1;

/// Scores a structure for a fish at a water temperature. A fish leaps an upright face if its leap
/// clears the fall with room and the pool is deep enough to take off from; it swims a sloping face
/// if it gets the face's length up water running as the fall makes it, with twice that to spare
/// for a free pass. Either way the water over the crest must be deep enough to swim in.
Score score(const Structure& s, const species::Species& fish, double temperature);

/// Reads a survey's structures from a table: a name, a drop and perhaps a depth (0.3 m unless
/// given), a slope (upright unless given) and a pool (none unless given).
std::vector<Structure> read(const csv::Table& table);

/// Reads a survey from a file.
std::vector<Structure> load(const std::string& path);

/// The band a passability falls in, as "high"; a figure off the bands is named by the band under
/// it.
std::string band(double passability);

}  // namespace bw::barrier
