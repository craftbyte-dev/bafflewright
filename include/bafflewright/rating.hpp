#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "bafflewright/csv.hpp"

namespace bw::rating {

/// A gauging: the water's level, m above a datum, and the flow measured at it, m3/s.
struct Gauging {
    double level;
    double flow;
};

/// A stage and discharge rating of the usual power form, Q = a (h - z)^b, with z the level the
/// river stops flowing at: how the water below a weir rises with the flow.
struct Power {
    double datum;
    double a;
    double b;

    /// The level the water stands at for a flow, m.
    double level(double flow) const;

    /// The flow at a level, m3/s; nothing at or below the datum.
    double flow(double level) const;
};

/// A rating fitted to gaugings, with how far the gaugings stand from it.
struct Fit {
    Power rating;
    /// The root mean square of the gaugings' flows' departure from the rating, as a share.
    double scatter;
    std::size_t gaugings;
};

/// Fits a power rating to gaugings by least squares on the logarithms of flow and depth. With
/// no datum given, the datum is the one that fits best, found by a golden section search below
/// the lowest gauging. Throws InputError for fewer than three gaugings, or two at one level.
Fit fit(const std::vector<Gauging>& gaugings, std::optional<double> datum = std::nullopt);

/// Reads gaugings from a table with a level column and a flow column.
std::vector<Gauging> read(const csv::Table& table);

/// Reads gaugings from a file.
std::vector<Gauging> load(const std::string& path);

/// The level above a weir: the crest and the head the flow over it stands at, m.
struct Weir {
    double crest;
    double width;
    double coefficient;

    /// The level for a flow over the weir, m.
    double level(double flow) const;
};

}  // namespace bw::rating
