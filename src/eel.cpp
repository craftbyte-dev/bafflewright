#include "bafflewright/eel.hpp"

#include <array>
#include <cmath>
#include <string>
#include <vector>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::eel {
namespace {

// Bristle boards serve eels of every size at up to 45 degrees; studs are laid less steep, small
// ones for elvers and large ones for yellow eels. The wetting flows are those trapped ramps are
// run at, a few tenths of a litre a second for each 10 cm of width.
constexpr std::array<Kind, 4> table{{
    {Substrate::bristle, "bristle", 0.05, 0.80, 45, 0.004, 0.04},
    {Substrate::small_studs, "small-studs", 0.05, 0.15, 35, 0.003, 0.03},
    {Substrate::large_studs, "large-studs", 0.12, 0.80, 35, 0.005, 0.05},
    {Substrate::mixed_studs, "mixed-studs", 0.05, 0.80, 30, 0.005, 0.035},
}};

}  // namespace

std::span<const Kind> kinds() {
    return table;
}

const Kind& named(std::string_view name) {
    std::string n = text::lower(text::trim(name));
    std::vector<std::string> names;
    for (const Kind& k : table) {
        if (k.name == n) {
            return k;
        }
        names.emplace_back(k.name);
    }
    auto near = text::nearest(n, names);
    throw InputError("no substrate " + n + (near ? "; did you mean " + *near + "?" : ""));
}

Plan plan(const Ramp& r, double least, double most) {
    if (!(r.head > 0 && r.head < 30)) {
        throw InputError("an eel ramp climbs a head of more than nothing and under 30 m");
    }
    if (!(r.angle > 5 && r.angle < 90)) {
        throw InputError("an eel ramp is laid at more than 5 and less than 90 degrees");
    }
    if (!(r.width > 0.05 && r.width < 5)) {
        throw InputError("an eel ramp is from 5 cm to 5 m wide");
    }
    if (!(least > 0 && least <= most)) {
        throw InputError("the eels' least length is more than nothing and at most the most");
    }
    const Kind& k = table[static_cast<std::size_t>(r.substrate)];
    Plan p{};
    p.length = r.head / std::sin(r.angle * units::pi / 180);
    p.rests = static_cast<int>(std::ceil(p.length / between_rests - 1e-9)) - 1;
    p.flow = k.wetting * r.width;
    p.climb_time = p.length / k.climb;
    p.too_steep = r.angle > k.steepest;
    p.serves = least >= k.least && most <= k.most;
    return p;
}

}  // namespace bw::eel
