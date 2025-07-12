#include "bafflewright/profile.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "bafflewright/denil.hpp"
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

// the head over a notch with the water below it at `below` that passes a flow, m
double notch_head(const pass::Pass& p, double crest, double below, double flow) {
    double free = hydraulics::weir_head(p.slot, flow, p.coefficient);
    double h2 = below - crest;
    if (h2 <= 0) {
        return free;
    }
    // drowned: the head rises until the drowned weir passes the flow, found by halving
    double lo = h2;
    double hi = h2 + free + 1;
    // a tenth of a micrometre is closer than any level is known
    for (int i = 0; i < 100 && hi - lo > 1e-7; ++i) {
        double mid = (lo + hi) / 2;
        // at the level below the weir passes nothing, and halving may come to rest on it
        double q = mid <= h2 ? 0
                             : hydraulics::weir_flow(p.slot, mid, p.coefficient) *
                                   hydraulics::submergence(mid, h2);
        if (q < flow) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return hi;
}

// the levels up a pool and weir pass at a flow, from the tailwater to above the top notch
double climb(const pass::Pass& p, double tailwater, double flow, std::vector<Slot>* slots) {
    double below = tailwater;
    std::vector<Slot> up;
    for (int k = p.slots - 1; k >= 0; --k) {
        double crest = p.sill(k);
        double head = notch_head(p, crest, below, flow);
        double above = crest + head;
        double drop = above - std::max(below, crest - p.pool_depth);
        up.push_back({crest, above, below, head, drop, hydraulics::jet_speed(std::max(drop, 0.0))});
        below = above;
    }
    if (slots) {
        slots->assign(up.rbegin(), up.rend());
    }
    return below;
}

Profile over_weirs(const pass::Pass& p, double headwater, double tailwater) {
    Profile out{headwater, tailwater, 0, {}, {}, false, false, true, false, 0, false};
    if (headwater <= p.sill(0)) {
        out.dry = true;
        return out;
    }
    if (tailwater >= headwater) {
        out.drowned = true;
        return out;
    }
    double lo = 0;
    double hi = hydraulics::weir_flow(p.slot, headwater - p.sill(0), p.coefficient) * 1.01;
    if (climb(p, tailwater, 1e-9, nullptr) >= headwater) {
        out.drowned = true;
        return out;
    }
    // halved until the flow is known to a part in ten thousand million
    for (int i = 0; i < 200 && hi - lo > 1e-10 * hi; ++i) {
        double mid = (lo + hi) / 2;
        if (climb(p, tailwater, mid, nullptr) < headwater) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    out.flow = lo;
    climb(p, tailwater, out.flow, &out.slots);
    for (int j = 1; j < p.slots; ++j) {
        const Slot& feeding = out.slots[static_cast<std::size_t>(j - 1)];
        double depth = feeding.below - p.floor(j);
        double volume = p.pool_length * p.pool_width * std::max(depth, 1e-6);
        out.pools.push_back({feeding.below, depth, volume,
                             hydraulics::dissipation(out.flow, feeding.drop, volume)});
    }
    return out;
}

// the water down a bypass: it runs at the depth it stands at over the inlet, as deep all the way
// down, unless the water below backs up over its outfall deeper still
Profile down_channel(const pass::Pass& p, double headwater, double tailwater) {
    Profile out{headwater, tailwater, 0, {}, {}, false, false, false, true, 10, false};
    double depth = headwater - p.exit_floor;
    if (depth <= 0) {
        out.dry = true;
        return out;
    }
    if (tailwater >= headwater) {
        out.drowned = true;
        return out;
    }
    const bypass::Channel& c = *p.channel;
    out.flow = c.flow(depth);
    double speed = out.flow / c.area(depth);
    double below = std::max(p.entrance_floor + depth, tailwater);
    out.slots.push_back({p.exit_floor, headwater, below, depth, 0, speed});
    double volume = c.area(depth) * p.length();
    out.pools.push_back(
        {headwater, depth, volume, units::water * units::gravity * c.slope * speed});
    return out;
}

// the water down a Denil channel: as deep over the baffles' openings as it stands over the top
// one, its flow by Larinier's fit, and the power the whole fall spends in its water
Profile down_baffles(const pass::Pass& p, double headwater, double tailwater) {
    Profile out{headwater, tailwater, 0, {}, {}, false, false, false, true, p.length() / p.flights,
                true};
    double depth = headwater - p.exit_floor;
    if (depth <= 0) {
        out.dry = true;
        return out;
    }
    if (tailwater >= headwater) {
        out.drowned = true;
        return out;
    }
    denil::Channel c = *p.baffles;
    c.depth = depth;
    out.flow = denil::flow(c);
    double speed = denil::speed(c);
    double below = std::max(p.entrance_floor + depth, tailwater);
    out.slots.push_back({p.exit_floor, headwater, below, depth, 0, speed});
    double volume = p.pool_width * depth * p.length();
    out.pools.push_back(
        {headwater, depth, volume,
         hydraulics::dissipation(out.flow, p.exit_floor - p.entrance_floor, volume)});
    return out;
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
    if (!notches) {
        for (const Slot& s : slots) {
            m = std::min(m, s.depth);
        }
    }
    for (const Pool& p : pools) {
        m = std::min(m, p.depth);
    }
    return slots.empty() ? 0 : m;
}

double Profile::least_notch() const {
    if (!notches || slots.empty()) {
        return 0;
    }
    double m = std::numeric_limits<double>::infinity();
    for (const Slot& s : slots) {
        m = std::min(m, s.depth);
    }
    return m;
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
    if (p.type == pass::Type::pool_weir) {
        return over_weirs(p, headwater, tailwater);
    }
    if (p.channel) {
        return down_channel(p, headwater, tailwater);
    }
    if (p.baffles) {
        return down_baffles(p, headwater, tailwater);
    }
    Profile out{headwater, tailwater, 0, {}, {}, false, false, false, false, 0, false};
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
    // halved until the flow is known to a part in ten thousand million
    for (int i = 0; i < 200 && hi - lo > 1e-10 * hi; ++i) {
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
