#include "bafflewright/profile.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/units.hpp"

namespace bw::profile {
namespace {

constexpr double failed = -std::numeric_limits<double>::infinity();

// the level below the last slot at a trial flow, or failed when a slot runs out of water
double march(const pass::Pass& p, double headwater, double flow, std::vector<Slot>* slots) {
    double level = headwater;
    for (int k = 0; k < p.slots; ++k) {
        double sill = p.sill(k);
        double depth = level - sill;
        if (depth <= 1e-6) {
            return failed;
        }
        double ratio = flow / (p.coefficient * p.slot * depth);
        double drop = ratio * ratio / (2 * units::gravity);
        if (slots) {
            slots->push_back({sill, level, level - drop, depth, drop, hydraulics::jet_speed(drop)});
        }
        level -= drop;
    }
    return level;
}

}  // namespace

double Profile::most_drop() const {
    double m = 0;
    for (const Slot& s : slots) {
        m = std::max(m, s.drop);
    }
    return m;
}

double Profile::least_depth() const {
    double m = std::numeric_limits<double>::infinity();
    for (const Slot& s : slots) {
        m = std::min(m, s.depth);
    }
    for (const Pool& p : pools) {
        m = std::min(m, p.depth);
    }
    return slots.empty() ? 0 : m;
}

double Profile::most_dissipation() const {
    double m = 0;
    for (const Pool& p : pools) {
        m = std::max(m, p.dissipation);
    }
    return m;
}

Profile through(const pass::Pass& p, double headwater, double tailwater) {
    if (!std::isfinite(headwater) || !std::isfinite(tailwater)) {
        throw InputError("the levels either side of a pass are real numbers");
    }
    Profile out{headwater, tailwater, 0, {}, {}, false, false};
    double target = std::max(tailwater, p.sill(p.slots - 1));
    if (headwater <= p.sill(0)) {
        out.dry = true;
        return out;
    }
    if (headwater <= target) {
        out.drowned = true;
        return out;
    }
    // no more than the first slot passes with the whole fall across it
    double lo = 0;
    double hi =
        hydraulics::slot_flow(p.slot, headwater - p.sill(0), headwater - target, p.coefficient) *
        1.01;
    for (int i = 0; i < 200; ++i) {
        double mid = (lo + hi) / 2;
        if (march(p, headwater, mid, nullptr) > target) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    out.flow = lo;
    march(p, headwater, out.flow, &out.slots);
    for (int j = 1; j < p.slots; ++j) {
        const Slot& feeding = out.slots[static_cast<std::size_t>(j - 1)];
        double depth = feeding.below - p.sill(j);
        double volume = p.pool_length * p.pool_width * std::max(depth, 1e-6);
        out.pools.push_back({feeding.below, depth, volume,
                             hydraulics::dissipation(out.flow, feeding.drop, volume)});
    }
    return out;
}

Profile at(const site::Site& s, const pass::Pass& p, double river_flow) {
    return through(p, s.headwater(river_flow), s.tailwater(river_flow));
}

}  // namespace bw::profile
