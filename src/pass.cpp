#include "bafflewright/pass.hpp"

#include <array>
#include <cmath>

#include "bafflewright/design.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::pass {
namespace {

constexpr std::array<const char*, 3> type_names{"vertical-slot", "pool-weir", "bypass"};

Type type_of(const ini::Section& s) {
    std::string t = text::lower(s.get("type", "vertical-slot"));
    std::vector<std::string> names;
    for (std::size_t i = 0; i < type_names.size(); ++i) {
        if (t == type_names[i]) {
            return static_cast<Type>(i);
        }
        names.emplace_back(type_names[i]);
    }
    auto near = text::nearest(t, names);
    throw InputError("no pass of type " + t + (near ? "; did you mean " + *near + "?" : ""),
                     s.line("type"));
}

}  // namespace

const char* type_name(Type t) {
    return type_names[static_cast<std::size_t>(t)];
}

double Pass::step() const {
    return (exit_floor - entrance_floor) / (slots - 1);
}

double Pass::sill(int k) const {
    return exit_floor - k * step();
}

double Pass::length() const {
    if (channel) {
        return (exit_floor - entrance_floor) / channel->slope;
    }
    return pools() * (pool_length + design::wall);
}

namespace {

Pass read_bypass(const ini::Section& s) {
    s.only(
        {"type", "bed", "sides", "slope", "stones", "roughness", "exit_floor", "entrance_floor"});
    Pass p{};
    p.type = Type::bypass;
    p.slots = 2;
    bypass::Channel c{};
    c.bed = site::quantity(s, "bed", units::Kind::length);
    c.sides = site::number(s, "sides", 1.5);
    try {
        c.slope = hydraulics::parse_slope(s.get("slope", "1%"));
    } catch (const InputError& e) {
        throw InputError("slope: " + e.detail(), s.line("slope"));
    }
    if (s.has("stones") && s.has("roughness")) {
        throw InputError("give stones or roughness, not both", s.line("roughness"));
    }
    try {
        c.roughness = s.has("roughness") ? site::number(s, "roughness", 0)
                                         : bypass::strickler(site::number(s, "stones", 0.25));
        bypass::Channel(c).normal_depth(1);
    } catch (const InputError& e) {
        throw InputError(e.detail(), s.line());
    }
    p.channel = c;
    p.slot = c.bed;
    p.exit_floor = site::quantity(s, "exit_floor", units::Kind::length);
    p.entrance_floor = site::quantity(s, "entrance_floor", units::Kind::length);
    if (!(p.entrance_floor < p.exit_floor)) {
        throw InputError("the entrance's floor is below the exit's", s.line("entrance_floor"));
    }
    p.pool_length = p.length();
    p.pool_width = c.top(0.5);
    p.coefficient = 0.75;
    return p;
}

}  // namespace

Pass read(const ini::Section& s) {
    if (type_of(s) == Type::bypass) {
        return read_bypass(s);
    }
    s.only({"type", "slots", "slot", "pool_length", "pool_width", "exit_floor", "entrance_floor",
            "coefficient", "pool_depth"});
    Pass p{};
    p.type = type_of(s);
    double slots = site::number(s, "slots", 0);
    if (!(slots >= 2 && slots <= 200) || slots != std::floor(slots)) {
        throw InputError("slots is a whole number from 2 to 200", s.line("slots"));
    }
    p.slots = static_cast<int>(slots);
    p.slot = site::quantity(s, "slot", units::Kind::length);
    p.pool_length = site::quantity(s, "pool_length", units::Kind::length);
    p.pool_width = site::quantity(s, "pool_width", units::Kind::length);
    for (const char* key : {"slot", "pool_length", "pool_width"}) {
        if (!(site::quantity(s, key, units::Kind::length) > 0)) {
            throw InputError(std::string(key) + " is more than nothing", s.line(key));
        }
    }
    if (p.slot >= p.pool_width) {
        throw InputError("a slot is narrower than its pool", s.line("slot"));
    }
    p.exit_floor = site::quantity(s, "exit_floor", units::Kind::length);
    p.entrance_floor = site::quantity(s, "entrance_floor", units::Kind::length);
    if (!(p.entrance_floor < p.exit_floor)) {
        throw InputError("the entrance's floor is below the exit's", s.line("entrance_floor"));
    }
    double fallback = p.type == Type::vertical_slot ? 0.75 : 0.62;
    p.coefficient = site::number(s, "coefficient", fallback);
    if (!(p.coefficient > 0.2 && p.coefficient <= 1)) {
        throw InputError("coefficient is from 0.2 to 1", s.line("coefficient"));
    }
    if (p.type == Type::pool_weir) {
        p.pool_depth = site::number(s, "pool_depth", 1.0);
        if (!(p.pool_depth > 0 && p.pool_depth < 10)) {
            throw InputError(
                "pool_depth is how far a pool's floor lies under its weir's crest, "
                "more than nothing",
                s.line("pool_depth"));
        }
    } else if (s.has("pool_depth")) {
        throw InputError("a vertical slot pass's pools are as deep as its slots: no pool_depth",
                         s.line("pool_depth"));
    }
    return p;
}

Pass of(const site::File& f) {
    const ini::Section* s = f.section("pass");
    if (!s) {
        throw InputError(
            "the site file has no [pass] section; bafflewright vslot SITE --ini "
            "sizes one");
    }
    return read(*s);
}

}  // namespace bw::pass
