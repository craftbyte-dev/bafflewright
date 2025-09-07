#include "bafflewright/barrier.hpp"

#include <algorithm>
#include <cmath>

#include "bafflewright/culvert.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"

namespace bw::barrier {
namespace {

void check(const Structure& s) {
    if (!(s.drop >= 0) || !(s.depth >= 0) || !(s.pool >= 0) || !std::isfinite(s.drop) ||
        !std::isfinite(s.depth) || !std::isfinite(s.pool)) {
        throw InputError("a structure's fall, depth and pool are nothing or more");
    }
    if (!(s.slope > 0) || !std::isfinite(s.slope)) {
        throw InputError("a structure's face slopes more than nothing");
    }
}

// a leaper at an upright fall: clear with room, or barely, or not at all
Score leap(const Structure& s, const species::Species& fish, double temperature) {
    double height = culvert::leap_height(fish, temperature);
    // a fall higher than it leaps holds it back whatever the pool below
    if (height < s.drop) {
        return {impassable, "the fall is higher than it leaps"};
    }
    if (s.pool < culvert::take_off(s.drop)) {
        return {low, "the pool is too shallow to leap from"};
    }
    if (height >= 1.5 * s.drop) {
        return {free, "leaps it with room"};
    }
    return {high, "leaps it at a stretch"};
}

// a swimmer up a sloping face: the water runs as fast as the fall makes it
Score swim_up(const Structure& s, const species::Species& fish, double temperature) {
    double face = s.drop * std::sqrt(1 + 1 / (s.slope * s.slope));
    double speed = hydraulics::jet_speed(s.drop);
    swim::Ascent a = swim::best_ascent(fish, speed, temperature);
    if (a.unlimited || a.distance >= 2 * face) {
        return {free, "swims up its face"};
    }
    if (a.distance >= face) {
        return {high, "swims up its face at a stretch"};
    }
    if (a.distance >= 0.5 * face) {
        return {low, "tires halfway up its face"};
    }
    return {impassable, "its face runs too fast"};
}

}  // namespace

Score score(const Structure& s, const species::Species& fish, double temperature) {
    check(s);
    if (s.drop <= 0.05) {
        return {free, "drowned out, no fall to speak of"};
    }
    double need = 2.5 * fish.height * fish.length;
    if (s.depth < 0.4 * need) {
        return {impassable, "too little water over the crest"};
    }
    Score swum = s.slope >= 1 ? Score{impassable, "an upright fall it does not leap"}
                              : swim_up(s, fish, temperature);
    // a fish swimming over the crest needs water to swim in; one leaping it does not
    if (s.depth < need && swum.passability > low) {
        swum = {low, "shallow water over the crest"};
    }
    Score best = swum;
    if (fish.leaps) {
        Score jumped = leap(s, fish, temperature);
        // at an upright fall a leaper's fate is its leap, and so is the reason given
        if (jumped.passability > best.passability ||
            (s.slope >= 1 && jumped.passability == best.passability)) {
            best = jumped;
        }
    }
    return best;
}

std::vector<Structure> read(const csv::Table& table) {
    std::size_t name = table.column("name");
    std::size_t drop = table.column("drop");
    auto optional = [&](std::size_t r, const char* column, double fallback) {
        if (!table.has(column) || text::trim(table.text(r, table.column(column))).empty()) {
            return fallback;
        }
        return table.number(r, table.column(column));
    };
    std::vector<Structure> out;
    for (std::size_t r = 0; r < table.size(); ++r) {
        Structure s;
        s.name = std::string(text::trim(table.text(r, name)));
        s.drop = table.number(r, drop);
        s.depth = optional(r, "depth", 0.3);
        s.pool = optional(r, "pool", 0);
        std::string slope =
            table.has("slope") ? std::string(text::trim(table.text(r, table.column("slope")))) : "";
        try {
            s.slope = slope.empty() || text::lower(slope) == "upright"
                          ? 2
                          : hydraulics::parse_slope(slope);
            check(s);
        } catch (const InputError& e) {
            throw InputError(e.detail(), table.line(r));
        }
        if (s.name.empty()) {
            throw InputError("a structure has a name", table.line(r));
        }
        out.push_back(s);
    }
    if (out.empty()) {
        throw InputError("a survey holds one structure or more");
    }
    return out;
}

std::vector<Structure> load(const std::string& path) {
    try {
        return read(csv::load(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

std::string band(double p) {
    if (p >= free) {
        return "free";
    }
    if (p >= high) {
        return "high";
    }
    if (p >= low) {
        return "low";
    }
    return "none";
}

}  // namespace bw::barrier
