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

WeirPass pool_weir(const needs::Needs& needs, double head, double headwater, double coefficient) {
    if (!(head > 0) || !std::isfinite(head)) {
        throw InputError("a pass climbs a head of more than nothing");
    }
    WeirPass p{};
    p.weirs = static_cast<int>(std::ceil(head / needs.drop - 1e-9));
    p.pools = p.weirs - 1;
    p.drop = head / p.weirs;
    p.notch = round_up(needs.slot);
    p.head = round_up(needs.notch);
    p.pool_depth = round_up(std::max({needs.depth, 1.0, 2 * p.drop}));
    p.flow = hydraulics::weir_flow(p.notch, p.head, coefficient);
    p.jet = hydraulics::jet_speed(p.drop);
    p.streaming = p.head > p.drop;
    p.pool_length = round_up(std::max(needs.pool_length, 1.5));
    p.pool_width = round_up(std::max(needs.pool_width, 1.2));
    for (int i = 0; i < 200; ++i) {
        double volume = p.pool_length * p.pool_width * (p.pool_depth + p.head);
        p.dissipation = hydraulics::dissipation(p.flow, p.drop, volume);
        if (p.dissipation <= needs.dissipation) {
            break;
        }
        p.pool_length = round_up(p.pool_length * 1.05);
        p.pool_width = round_up(p.pool_width * 1.05);
    }
    p.exit_crest = headwater - p.head;
    p.entrance_crest = p.exit_crest - (p.weirs - 1) * p.drop;
    p.length = std::max(p.pools, 1) * (p.pool_length + wall);
    p.slope = head / p.length;
    return p;
}

pass::Pass as_pass(const SlotPass& d) {
    pass::Pass p{};
    p.type = pass::Type::vertical_slot;
    p.slots = d.slots;
    p.slot = d.slot;
    p.pool_length = d.pool_length;
    p.pool_width = d.pool_width;
    p.exit_floor = d.exit_floor;
    p.entrance_floor = d.entrance_floor;
    p.coefficient = 0.75;
    p.flights = 1;
    return p;
}

pass::Pass as_pass(const WeirPass& d) {
    pass::Pass p{};
    p.type = pass::Type::pool_weir;
    p.slots = d.weirs;
    p.slot = d.notch;
    p.pool_length = d.pool_length;
    p.pool_width = d.pool_width;
    p.pool_depth = d.pool_depth;
    p.exit_floor = d.exit_crest;
    p.entrance_floor = d.entrance_crest;
    p.coefficient = 0.62;
    p.flights = 1;
    return p;
}

pass::Pass as_pass(const denil::Layout& l, const denil::Channel& c, double head,
                   double exit_floor) {
    pass::Pass p{};
    p.type = pass::Type::denil;
    p.baffles = denil::Channel{c.slope, c.opening, c.opening};
    p.flights = l.flights;
    p.exit_floor = exit_floor;
    p.entrance_floor = exit_floor - head;
    p.slot = c.opening;
    p.pool_width = c.opening / 0.6;
    p.pool_length = p.length() / p.flights;
    p.slots = static_cast<int>(std::ceil(p.length() / (0.67 * p.pool_width)));
    p.coefficient = 0.75;
    return p;
}

}  // namespace bw::design
