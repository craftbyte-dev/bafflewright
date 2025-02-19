#include "bafflewright/units.hpp"

#include <array>
#include <cctype>
#include <cmath>
#include <string>
#include <utility>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::units {
namespace {

std::string squeeze(std::string_view s) {
    std::string out;
    for (char c : s) {
        if (c != ' ') {
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return out;
}

/// A unit's spelling, its kind, and what takes a value in it to the held unit: value times
/// factor, plus offset.
struct Unit {
    const char* spelling;
    Kind kind;
    double factor;
    double offset = 0;
};

// how a unit is written for people, where that differs from its lower case spelling
std::string written(const char* spelling) {
    static const std::array<std::pair<const char*, const char*>, 10> cased{{
        {"c", "C"},
        {"k", "K"},
        {"f", "F"},
        {"l", "L"},
        {"l/s", "L/s"},
        {"ml/d", "ML/d"},
        {"kw", "kW"},
        {"w", "W"},
        {"w/m3", "W/m3"},
        {"kw/m3", "kW/m3"},
    }};
    for (const auto& [low, shown] : cased) {
        if (std::string(low) == spelling) {
            return shown;
        }
    }
    return spelling;
}

constexpr double inch = 0.0254;
constexpr double foot = 12 * inch;
constexpr double acre = 4046.8564224;
constexpr double cubic_foot = foot * foot * foot;
constexpr double fahrenheit = 5.0 / 9.0;

constexpr std::array<Unit, 46> table{{
    {"m", Kind::length, 1},
    {"cm", Kind::length, 0.01},
    {"mm", Kind::length, 0.001},
    {"km", Kind::length, 1000},
    {"in", Kind::length, inch},
    {"ft", Kind::length, foot},
    {"m2", Kind::area, 1},
    {"cm2", Kind::area, 1e-4},
    {"ha", Kind::area, 1e4},
    {"km2", Kind::area, 1e6},
    {"ft2", Kind::area, foot* foot},
    {"acre", Kind::area, acre},
    {"m3", Kind::volume, 1},
    {"l", Kind::volume, 0.001},
    {"ft3", Kind::volume, cubic_foot},
    {"c", Kind::temperature, 1},
    {"k", Kind::temperature, 1, -273.15},
    {"f", Kind::temperature, fahrenheit, -32 * fahrenheit},
    {"s", Kind::time, 1},
    {"min", Kind::time, 60},
    {"h", Kind::time, 3600},
    {"d", Kind::time, day},
    {"days", Kind::time, day},
    {"g", Kind::mass, 0.001},
    {"kg", Kind::mass, 1},
    {"t", Kind::mass, 1000},
    {"lb", Kind::mass, 0.45359237},
    {"m3/s", Kind::flow, 1},
    {"l/s", Kind::flow, 0.001},
    {"m3/h", Kind::flow, 1.0 / 3600},
    {"ml/d", Kind::flow, 1000.0 / day},
    {"cfs", Kind::flow, cubic_foot},
    {"m/s", Kind::speed, 1},
    {"cm/s", Kind::speed, 0.01},
    {"km/h", Kind::speed, 1.0 / 3.6},
    {"ft/s", Kind::speed, foot},
    {"w", Kind::power, 1},
    {"kw", Kind::power, 1000},
    {"mw", Kind::power, 1e6},
    {"hp", Kind::power, 745.69987},
    {"w/m3", Kind::dissipation, 1},
    {"kw/m3", Kind::dissipation, 1000},
    {"w/ft3", Kind::dissipation, 1 / cubic_foot},
    {"cms", Kind::flow, 1},
    {"lps", Kind::flow, 0.001},
    {"fps", Kind::speed, foot},
}};

// the unit a bare number is in, kind by kind
constexpr std::array<const char*, 10> bare{"m",  "m2",   "m3",  "c", "s",
                                           "kg", "m3/s", "m/s", "w", "w/m3"};

struct Shown {
    const char* unit;
    int places;
};

constexpr std::array<Shown, 10> shown_as{{
    {"m", 2},
    {"m2", 1},
    {"m3", 1},
    {"C", 1},
    {"s", 0},
    {"kg", 1},
    {"m3/s", 3},
    {"m/s", 2},
    {"W", 0},
    {"W/m3", 0},
}};

const Unit* find(std::string_view spelling, Kind kind) {
    std::string s = squeeze(spelling);
    for (const Unit& u : table) {
        if (u.kind == kind && s == u.spelling) {
            return &u;
        }
    }
    return nullptr;
}

}  // namespace

const char* name(Kind kind) {
    constexpr std::array<const char*, 10> names{"length", "area",           "volume", "temperature",
                                                "time",   "mass",           "flow",   "speed",
                                                "power",  "power in a pool"};
    return names[static_cast<std::size_t>(kind)];
}

bool knows(std::string_view unit, Kind kind) {
    return find(unit, kind) != nullptr;
}

double parse(std::string_view input, Kind kind) {
    std::string_view t = text::trim(input);
    // the number is the longest start that reads as one
    std::size_t split = 0;
    for (std::size_t i = t.size(); i > 0; --i) {
        if (text::number(t.substr(0, i))) {
            split = i;
            break;
        }
    }
    if (split == 0) {
        throw InputError(std::string(name(kind)) + " needs a number, not " + std::string(t));
    }
    double value = *text::number(t.substr(0, split));
    std::string_view rest = text::trim(t.substr(split));
    const Unit* u = find(rest.empty() ? bare[static_cast<std::size_t>(kind)] : rest, kind);
    if (!u) {
        throw InputError(std::string(rest) + " is not a unit of " + name(kind) + ", in " +
                         std::string(t));
    }
    double held = value * u->factor + u->offset;
    if (kind == Kind::temperature && held < -273.15) {
        throw InputError(std::string(t) + " is colder than absolute zero");
    }
    return held;
}

double held(double value, std::string_view unit, Kind kind) {
    const Unit* u = find(unit, kind);
    if (!u) {
        throw InputError(std::string(unit) + " is not a unit of " + name(kind));
    }
    return value * u->factor + u->offset;
}

double express(double held, std::string_view unit, Kind kind) {
    const Unit* u = find(unit, kind);
    if (!u) {
        throw InputError(std::string(unit) + " is not a unit of " + name(kind));
    }
    return (held - u->offset) / u->factor;
}

std::vector<std::string> spellings(Kind kind) {
    std::vector<std::string> out;
    for (const Unit& u : table) {
        if (u.kind == kind) {
            out.push_back(written(u.spelling));
        }
    }
    return out;
}

std::string bare_unit(Kind kind) {
    return written(bare[static_cast<std::size_t>(kind)]);
}

const char* unit_of(Kind kind) {
    return shown_as[static_cast<std::size_t>(kind)].unit;
}

std::string figure(double held, Kind kind) {
    const Shown& s = shown_as[static_cast<std::size_t>(kind)];
    return text::fixed(express(held, s.unit, kind), s.places);
}

std::string show(double held, Kind kind) {
    if (kind == Kind::time) {
        return duration(held);
    }
    return figure(held, kind) + " " + unit_of(kind);
}

std::string duration(double seconds) {
    double a = std::abs(seconds);
    if (a < 120) {
        return text::fixed(seconds, a < 10 ? 1 : 0) + " s";
    }
    if (a < 7200) {
        return text::fixed(seconds / 60, 0) + " min";
    }
    if (a < 2 * day) {
        return text::fixed(seconds / 3600, 1) + " h";
    }
    return text::fixed(seconds / day, 1) + " d";
}

}  // namespace bw::units
