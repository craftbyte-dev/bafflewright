#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "bafflewright/barrier.hpp"
#include "bafflewright/csv.hpp"
#include "bafflewright/species.hpp"

namespace bw::network {

/// A reach of river between two junctions or barriers, the barrier at its foot if there is one,
/// and the reach it runs into.
struct Reach {
    std::string name;
    /// The reach it runs into; empty for the river's mouth, the reach the sea's fish come in by.
    std::string parent;
    /// Its length, m.
    double length;
    std::optional<barrier::Structure> barrier;
    /// What easing the barrier would cost, in the river's own money; nothing when not given.
    double cost = 0;
    int line;
};

/// A river's reaches as a tree from its mouth.
class Network {
  public:
    explicit Network(std::vector<Reach> reaches);

    const std::vector<Reach>& reaches() const { return reaches_; }
    std::size_t mouth() const { return mouth_; }
    double length() const;

    /// The reach each reach runs into, by place; the mouth's is itself.
    std::size_t parent(std::size_t i) const { return parent_[i]; }

    /// The place of the reach of a name; an InputError naming the nearest when there is none.
    std::size_t find(const std::string& name) const;

    /// The length of river at and above a reach: it and every reach that runs into it, m.
    double above(std::size_t i) const;

    /// The reaches between a reach and the mouth, the reach first and the mouth last.
    std::vector<std::size_t> to_mouth(std::size_t i) const;

    /// The share of a fish that gets from one reach to another: the product of the passabilities
    /// of the barriers between them, given each reach's barrier's passability by place.
    double between(std::size_t i, std::size_t j, const std::vector<double>& pass) const;

    /// Cote's dendritic connectivity index for fish that come in from the sea, out of 100: the
    /// river's length each reach holds, weighted by the share of fish that reach it from the mouth.
    double diadromous(const std::vector<double>& pass) const;

    /// The index for fish that live their lives in the river, out of 100: every pair of reaches,
    /// weighted by their lengths and the share of fish that get from one to the other.
    double potamodromous(const std::vector<double>& pass) const;

    /// The length of river a sea fish reaches, its share discounted at each barrier, m.
    double reached(const std::vector<double>& pass) const;

    /// Each reach's barrier's passability for a fish, 1 where there is none.
    std::vector<double> passabilities(const species::Species& fish, double temperature) const;

  private:
    std::vector<Reach> reaches_;
    std::vector<std::size_t> parent_;
    std::size_t mouth_ = 0;
};

/// Reads a network from a table: a reach column, a parent column empty or "-" at the mouth, a
/// length column whose name may give its unit as "length km", m unless it does, and for a reach
/// with a barrier at its foot a drop, and perhaps a depth, slope, pool and barrier name.
Network read(const csv::Table& table);

/// The barriers to ease for the most river, and what they give.
struct Plan {
    /// The reaches whose barriers are eased, by place, in the order chosen.
    std::vector<std::size_t> eased;
    double cost;
    /// The mean of the fish's indexes for sea fish before and after.
    double before;
    double after;
};

/// The worth of a river to a set of fish: the mean of their indexes for sea fish, with the
/// barriers of the reaches in `eased` made as passable as `to` for every fish.
double worth(const Network& n, const std::vector<std::vector<double>>& pass,
             const std::vector<std::size_t>& eased, double to);

/// Eases barriers one at a time, each the one that adds most worth for its cost, until the
/// budget is spent. Quick, and near the best on most rivers.
Plan greedy(const Network& n, const std::vector<std::vector<double>>& pass, double budget,
            double to);

/// Tries every set of barriers within the budget for the one worth most. Throws InputError for a
/// river with more than twenty barriers with costs, as there are too many sets.
Plan exact(const Network& n, const std::vector<std::vector<double>>& pass, double budget,
           double to);

/// Reads a network from a file.
Network load(const std::string& path);

}  // namespace bw::network
