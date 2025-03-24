#pragma once

#include "bafflewright/flows.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/site.hpp"

namespace bw::design {

/// The flows a pass must work over, the low flow the river is above on most days of the months
/// its fish run and the high flow it is above on few, and the levels and heads at each.
struct Range {
    double low_flow;
    double high_flow;
    double headwater_low;
    double headwater_high;
    double tailwater_low;
    double tailwater_high;
    /// The most and least head across the range, m, and the flow the most is at.
    double head_most;
    double head_least;
    double head_most_at;
    unsigned months;
};

/// The operating range over the months of `mask`: from the flow exceeded on `low` of their days,
/// 0.95 by custom, to the flow exceeded on `high`, 0.10. The head is read at twenty flows across
/// it, since it need not be greatest at either end.
Range operating_range(const site::Site& site, const flows::Record& record, unsigned mask,
                      double low = 0.95, double high = 0.10);

/// A vertical slot pass: a channel of pools, each wall cut by a slot from floor to top, the floor
/// stepping down a slot's drop at each, so the flow through every slot is alike and fish of every
/// size pass at every depth.
struct SlotPass {
    int slots;
    int pools;
    /// The step in level at each slot, m.
    double drop;
    double slot;
    /// The water's depth in the pools at the design flow, m.
    double depth;
    double flow;
    double pool_length;
    double pool_width;
    double dissipation;
    double jet;
    /// The sill of the slot at the exit, the top of the pass, and of the last slot, at the
    /// entrance at its foot, m.
    double exit_floor;
    double entrance_floor;
    /// The pass's length over its pools and the floor's slope.
    double length;
    double slope;
};

/// Sizes a vertical slot pass for a head with the headwater at `headwater`. The slot and depth are
/// the needs', the drop the most the needs allow that splits the head evenly, and the pools the
/// least the needs allow, made larger until they are calm enough. Lengths are rounded up to 5 cm.
/// Throws InputError for a head that is not more than nothing.
SlotPass vertical_slot(const needs::Needs& needs, double head, double headwater,
                       double coefficient = 0.75);

/// The thickness of a wall between pools, m.
inline constexpr double wall = 0.2;

/// A length rounded up to a whole number of 5 cm.
double round_up(double length);

}  // namespace bw::design
