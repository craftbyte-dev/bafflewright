#include "bafflewright/denil.hpp"

#include <cmath>
#include <limits>

#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::denil {
namespace {

void check(const Channel& c) {
    if (!(c.slope >= 0.05 && c.slope <= 0.25)) {
        throw InputError("a Denil channel slopes from 5 to 25 per cent, not " +
                         text::fixed(100 * c.slope, 1) + "%");
    }
    if (!(c.opening > 0) || !(c.depth > 0)) {
        throw InputError("a Denil channel's opening and depth are more than nothing");
    }
}

}  // namespace

double flow(const Channel& c) {
    check(c);
    return 1.35 * std::sqrt(units::gravity * c.slope * std::pow(c.opening, 5)) *
           std::pow(c.depth / c.opening, 1.584);
}

double speed(const Channel& c) {
    return flow(c) / (c.opening * c.depth);
}

Layout lay_out(const Channel& c, double head, const std::vector<const species::Species*>& fish,
               double temperature) {
    if (!(head > 0) || !std::isfinite(head)) {
        throw InputError("a pass climbs a head of more than nothing");
    }
    if (fish.empty()) {
        throw InputError("a pass is laid out for one fish or more");
    }
    Layout out{};
    out.flow = flow(c);
    out.speed = speed(c);
    out.channel = head / std::sin(std::atan(c.slope));
    double shortest = std::numeric_limits<double>::infinity();
    for (const species::Species* s : fish) {
        swim::Ascent a = swim::best_ascent(*s, out.speed, temperature);
        if (a.stopped) {
            throw InputError("a " + std::string(s->name) + " does not get up water running at " +
                             text::fixed(out.speed, 2) + " m/s at all");
        }
        out.reaches.push_back({s, a.distance, a.unlimited});
        if (!a.unlimited && a.distance < shortest) {
            shortest = a.distance;
            out.weakest = s;
        }
    }
    if (std::isinf(shortest)) {
        // every fish cruises up it: one flight
        out.flight = out.channel;
        out.flights = 1;
    } else {
        out.flights = static_cast<int>(std::ceil(out.channel / (margin * shortest) - 1e-9));
        out.flight = out.channel / out.flights;
    }
    out.resting_pools = out.flights - 1;
    return out;
}

}  // namespace bw::denil
