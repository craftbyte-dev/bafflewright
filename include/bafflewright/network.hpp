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

/// Reads a network from a file.
Network load(const std::string& path);

}  // namespace bw::network
