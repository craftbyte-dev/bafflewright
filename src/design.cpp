#include "bafflewright/design.hpp"

#include <algorithm>
#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/units.hpp"

namespace bw::design {

double round_up(double length) {
    // a hair under a whole step stays on it, so 0.30 is not taken up to 0.35
    return std::ceil(length / 0.05 - 1e-9) * 0.05;
}

Range operating_range(const site::Site& site, const flows::Record& record, unsigned mask,
                      double low, double high) {
    if (!(low > high)) {
        throw InputError("the low flow is exceeded on more days than the high flow");
    }
    flows::Record season = record.months(mask);
    Range r{};
    r.months = mask;
    r.low_flow = season.exceeded(low);
    r.high_flow = season.exceeded(high);
    r.headwater_low = site.headwater(r.low_flow);
    r.headwater_high = site.headwater(r.high_flow);
    r.tailwater_low = site.tailwater(r.low_flow);
    r.tailwater_high = site.tailwater(r.high_flow);
    r.head_most = 0;
    r.head_least = 1e9;
    for (int i = 0; i <= 20; ++i) {
        // evenly in the logarithm of the flow, as the levels rise with it
        double q = r.low_flow * std::pow(r.high_flow / r.low_flow, i / 20.0);
        double h = site.head(q);
        if (h > r.head_most) {
            r.head_most = h;
            r.head_most_at = q;
        }
        r.head_least = std::min(r.head_least, h);
    }
    return r;
}

SlotPass vertical_slot(const needs::Needs& needs, double head, double headwater,
                       double coefficient) {
    if (!(head > 0) || !std::isfinite(head)) {
        throw InputError("a pass climbs a head of more than nothing");
    }
    SlotPass p{};
    p.slots = static_cast<int>(std::ceil(head / needs.drop - 1e-9));
    p.pools = p.slots - 1;
    p.drop = head / p.slots;
    p.slot = round_up(needs.slot);
    p.depth = round_up(needs.depth);
    p.flow = hydraulics::slot_flow(p.slot, p.depth, p.drop, coefficient);
    p.jet = hydraulics::jet_speed(p.drop);
    // a pool of the usual shape is ten slots long and eight wide, or what the fish need
    p.pool_length = round_up(std::max(needs.pool_length, 10 * p.slot));
    p.pool_width = round_up(std::max(needs.pool_width, 8 * p.slot));
    // larger, keeping its shape, until the water in it is calm enough
    for (int i = 0; i < 200; ++i) {
        p.dissipation =
            hydraulics::dissipation(p.flow, p.drop, p.pool_length * p.pool_width * p.depth);
        if (p.dissipation <= needs.dissipation) {
            break;
        }
        p.pool_length = round_up(p.pool_length * 1.05);
        p.pool_width = round_up(p.pool_width * 1.05);
    }
    p.exit_floor = headwater - p.depth;
    // the last slot's sill is a step above the water below at the design flow
    p.entrance_floor = p.exit_floor - (p.slots - 1) * p.drop;
    p.length = std::max(p.pools, 1) * (p.pool_length + wall);
    p.slope = head / p.length;
    return p;
}

}  // namespace bw::design
