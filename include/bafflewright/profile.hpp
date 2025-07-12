#pragma once

#include <vector>

#include "bafflewright/pass.hpp"
#include "bafflewright/site.hpp"

namespace bw::profile {

/// The water at one slot: its sill, the level above and below it, the depth over the sill and
/// the step and jet across it.
struct Slot {
    double sill;
    double above;
    double below;
    double depth;
    double drop;
    double jet;
};

/// The water in one pool, between two slots: its level, depth and volume, and the power the jet
/// from the slot above it brings in.
struct Pool {
    double level;
    double depth;
    double volume;
    double dissipation;
};

/// The water through a pass at one pair of levels: the flow it takes and every slot and pool.
struct Profile {
    double headwater;
    double tailwater;
    double flow;
    std::vector<Slot> slots;
    std::vector<Pool> pools;
    /// The water above stands no higher than the exit's sill: nothing runs through.
    bool dry;
    /// The water below stands as high as the water above: the pass holds no head.
    bool drowned;
    /// The slots are notches over weirs, and their depths the heads over the notches' crests.
    bool notches = false;
    /// The pass is a bypass channel: one slot stands for its length, its depth the channel's and
    /// its jet the water's speed down it, and one pool for its water, taking in rho g S V.
    bool channel = false;
    /// How far a fish swims through it without a rest, m: a Denil flight, the run between a
    /// bypass's stones; nothing in a pass of pools.
    double run = 0;
    /// The channel is a Denil's, its water slowed by baffles: a fish swims in their openings, so
    /// it needs the depth it needs over a notch, and the power the fall spends in the channel's
    /// water says nothing of how it fares.
    bool baffled = false;

    double most_drop() const;
    /// The shallowest water in the pass: in any pool or slot, but over notches, which are judged
    /// on their own, in the pools alone.
    double least_depth() const;
    /// The least head over a notch, m; nothing for a vertical slot pass.
    double least_notch() const;
    double most_dissipation() const;
};

/// The water through a pass between a headwater and a tailwater level. The flow is found by
/// halving: for a trial flow, the level falls slot by slot from the headwater, each slot passing
/// the flow at the step its depth asks; the right flow brings the level below the last slot down
/// to the tailwater, or to the last sill when the tailwater is below it and the slot falls free.
///
/// Through a pool and weir pass the levels are worked up from below instead: over a weir the
/// water below does not reach, the head is the one its notch passes the flow at, and a weir
/// drowned from below stands higher by Villemonte's share; the right flow is the one whose levels
/// reach the headwater at the top.
Profile through(const pass::Pass& p, double headwater, double tailwater);

/// The water through a site's pass at a river flow, the levels either side the weir's.
Profile at(const site::Site& s, const pass::Pass& p, double river_flow);

}  // namespace bw::profile
