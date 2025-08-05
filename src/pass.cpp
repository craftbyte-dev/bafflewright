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

constexpr std::array<const char*, 4> type_names{"vertical-slot", "pool-weir", "bypass", "denil"};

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

double Pass::slope() const {
    if (channel) {
        return channel->slope;
    }
    if (baffles) {
        return baffles->slope;
    }
    return (exit_floor - entrance_floor) / length();
}

double Pass::length() const {
    if (channel) {
        return (exit_floor - entrance_floor) / channel->slope;
    }
    if (baffles) {
        return (exit_floor - entrance_floor) / std::sin(std::atan(baffles->slope));
    }
    return pools() * (pool_length + design::wall);
}

namespace {

Pass read_bypass(const ini::Section& s) {
    s.only({"type", "bed", "sides", "slope", "stones", "roughness", "exit_floor", "entrance_floor",
            "attraction"});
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
    p.flights = 1;
    return p;
}

Pass read_denil(const ini::Section& s) {
    s.only({"type", "slope", "opening", "flights", "exit_floor", "entrance_floor", "attraction"});
    Pass p{};
    p.type = Type::denil;
    denil::Channel c{};
    try {
        c.slope = hydraulics::parse_slope(s.get("slope", "15%"));
    } catch (const InputError& e) {
        throw InputError("slope: " + e.detail(), s.line("slope"));
    }
    c.opening = site::quantity(s, "opening", units::Kind::length);
    c.depth = c.opening;
    try {
        denil::flow(c);
    } catch (const InputError& e) {
        throw InputError(e.detail(), s.line());
    }
    p.baffles = c;
    double flights = site::number(s, "flights", 1);
    if (!(flights >= 1 && flights <= 50) || flights != std::floor(flights)) {
        throw InputError("flights is a whole number from 1 to 50", s.line("flights"));
    }
    p.flights = static_cast<int>(flights);
    p.exit_floor = site::quantity(s, "exit_floor", units::Kind::length);
    p.entrance_floor = site::quantity(s, "entrance_floor", units::Kind::length);
    if (!(p.entrance_floor < p.exit_floor)) {
        throw InputError("the entrance's floor is below the exit's", s.line("entrance_floor"));
    }
    // the channel is about five thirds of its baffles' opening wide, the baffles two thirds of
    // its width apart
    p.slot = c.opening;
    p.pool_width = c.opening / 0.6;
    p.pool_length = p.length() / p.flights;
    p.slots = static_cast<int>(std::ceil(p.length() / (0.67 * p.pool_width)));
    p.coefficient = 0.75;
    return p;
}

Pass read_pools(const ini::Section& s);

}  // namespace

Pass read(const ini::Section& s) {
    Pass p = type_of(s) == Type::bypass  ? read_bypass(s)
             : type_of(s) == Type::denil ? read_denil(s)
                                         : read_pools(s);
    p.attraction = s.has("attraction") ? site::quantity(s, "attraction", units::Kind::flow) : 0;
    if (!(p.attraction >= 0)) {
        throw InputError("attraction is a flow of nothing or more", s.line("attraction"));
    }
    return p;
}

namespace {

Pass read_pools(const ini::Section& s) {
    s.only({"type", "slots", "slot", "pool_length", "pool_width", "exit_floor", "entrance_floor",
            "coefficient", "pool_depth", "attraction"});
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
    p.flights = 1;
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

}  // namespace

std::string section(const Pass& p) {
    std::string out = "[pass]\ntype = " + std::string(type_name(p.type)) + "\n";
    auto line = [&](const char* key, const std::string& value) {
        out += std::string(key) + " = " + value + "\n";
    };
    if (p.channel) {
        line("bed", text::fixed(p.channel->bed, 2));
        line("sides", text::fixed(p.channel->sides, 2));
        line("slope", "1:" + text::fixed(1 / p.channel->slope, 0));
        line("roughness", text::fixed(p.channel->roughness, 4));
    } else if (p.baffles) {
        line("slope", text::fixed(100 * p.baffles->slope, 1) + "%");
        line("opening", text::fixed(p.baffles->opening, 2));
        line("flights", std::to_string(p.flights));
    } else {
        line("slots", std::to_string(p.slots));
        line("slot", text::fixed(p.slot, 2));
        line("pool_length", text::fixed(p.pool_length, 2));
        line("pool_width", text::fixed(p.pool_width, 2));
        if (p.type == Type::pool_weir) {
            line("pool_depth", text::fixed(p.pool_depth, 2));
        }
    }
    if (p.attraction > 0) {
        line("attraction", text::fixed(p.attraction, 3));
    }
    line("exit_floor", text::fixed(p.exit_floor, 3));
    line("entrance_floor", text::fixed(p.entrance_floor, 3));
    return out;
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
