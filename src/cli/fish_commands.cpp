#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>

#include "bafflewright/culvert.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

// the kinds a unit belongs to, so a quantity says what it is by its unit alone
std::vector<units::Kind> kinds_of(const std::string& unit) {
    std::vector<units::Kind> out;
    for (units::Kind k : units::kinds) {
        if (units::knows(unit, k)) {
            out.push_back(k);
        }
    }
    return out;
}

units::Kind kind_named(const std::string& word) {
    std::vector<std::string> names;
    for (units::Kind k : units::kinds) {
        if (text::lower(word) == units::name(k)) {
            return k;
        }
        names.emplace_back(units::name(k));
    }
    auto near = text::nearest(word, names);
    throw UsageError("--kind: no kind " + word + (near ? "; did you mean " + *near + "?" : ""));
}

int convert_slope(const std::string& word, bool as_json, Streams& io) {
    double slope = 0;
    try {
        slope = hydraulics::parse_slope(word);
    } catch (const InputError& e) {
        throw UsageError(e.detail());
    }
    double degrees = std::atan(slope) * 180 / units::pi;
    if (as_json) {
        json::Value v = document("quantity");
        v.put("kind", "slope")
            .put("held", slope)
            .put("percent", 100 * slope)
            .put("one_in", 1 / slope)
            .put("degrees", degrees);
        io.out << v.str();
        return ok;
    }
    io.out << "slope: " << hydraulics::show_slope(slope) << "\n\n";
    facts(io.out, {
                      {"share", text::fixed(slope, 4)},
                      {"per cent", text::fixed(100 * slope, 2)},
                      {"one in", text::fixed(1 / slope, 1)},
                      {"degrees", text::fixed(degrees, 2)},
                  });
    return ok;
}

}  // namespace

int convert_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto kind_word = args.option("kind");
    std::vector<std::string> words = args.finish(1, 1, "the quantity");
    std::string word = words[0];
    // a slope written one in so many, or as a slope by --kind
    if (word.find(':') != std::string::npos || (kind_word && text::lower(*kind_word) == "slope")) {
        return convert_slope(word, as_json, io);
    }
    std::size_t split = 0;
    for (std::size_t i = word.size(); i > 0; --i) {
        if (text::number(word.substr(0, i))) {
            split = i;
            break;
        }
    }
    if (split == 0) {
        throw UsageError("the quantity starts with a number, not " + word);
    }
    std::string unit(text::trim(word.substr(split)));
    units::Kind kind = units::Kind::length;
    if (kind_word) {
        kind = kind_named(*kind_word);
    } else if (unit.empty()) {
        throw UsageError("a bare number needs --kind to say what it measures");
    } else {
        auto found = kinds_of(unit);
        if (found.empty()) {
            throw UsageError(unit + " is not a unit the program reads; see bafflewright units");
        }
        kind = found.front();
    }
    double held;
    try {
        held = units::parse(word, kind);
    } catch (const InputError& e) {
        throw UsageError(e.detail());
    }
    json::Value list = json::Value::object();
    text::Table t({"unit", "value"});
    for (const std::string& u : units::spellings(kind)) {
        double v = units::express(held, u, kind);
        list.put(u, v);
        t.row({u, text::fixed(v, std::abs(v) >= 100 ? 2 : 4)});
    }
    if (as_json) {
        json::Value v = document("quantity");
        v.put("kind", std::string(units::name(kind))).put("held", held).put("in", list);
        io.out << v.str();
        return ok;
    }
    io.out << units::name(kind) << ": " << units::show(held, kind) << "\n\n" << t.str();
    return ok;
}

int species_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    bool speeds = args.flag("speeds");
    auto group = args.option("group");
    auto month = args.whole("month", 1, 12);
    double temperature = temperature_option(args);
    std::vector<std::string> words = args.finish(0, 1);
    if (words.size() == 1) {
        const species::Species& s = [&]() -> const species::Species& {
            try {
                return species::find(words[0]);
            } catch (const InputError& e) {
                throw UsageError(e.detail());
            }
        }();
        double burst = swim::burst_speed(s, temperature);
        double cruise = swim::cruising_speed(s);
        if (as_json) {
            json::Value v = document("species");
            v.put("key", std::string(s.key))
                .put("name", std::string(s.name))
                .put("latin", std::string(s.latin))
                .put("group", species::group_name(s.group))
                .put("mode", species::mode_name(s.mode))
                .put("length_m", s.length)
                .put("height_m", s.height * s.length)
                .put("leaps", s.leaps)
                .put("drop_m", s.drop)
                .put("dissipation_w_per_m3", s.dissipation)
                .put("migrates", species::months(s.months))
                .put("temperature_c", temperature)
                .put("burst_m_per_s", burst)
                .put("cruising_m_per_s", cruise);
            io.out << v.str();
            return ok;
        }
        facts(io.out, {
                          {"fish", std::string(s.name) + " (" + std::string(s.latin) + ")"},
                          {"group", species::group_name(s.group)},
                          {"swims", std::string(species::mode_name(s.mode)) +
                                        (s.leaps ? ", leaps falls" : ", does not leap")},
                          {"design length", units::show(s.length, units::Kind::length)},
                          {"body height", units::show(s.height * s.length, units::Kind::length)},
                          {"step between pools", units::show(s.drop, units::Kind::length)},
                          {"pool power", units::show(s.dissipation, units::Kind::dissipation)},
                          {"migrates", species::months(s.months)},
                          {"burst", units::show(burst, units::Kind::speed) + " at " +
                                        text::fixed(temperature, 0) + " C"},
                          {"cruising", units::show(cruise, units::Kind::speed)},
                      });
        return ok;
    }
    if (speeds) {
        // each fish's burst and cruising speed in the water, and how long it holds half its burst
        text::Table t({"key", "length m", "burst m/s", "cruising m/s", "holds half its burst"});
        json::Value list = json::Value::array();
        for (const species::Species& s : species::all()) {
            if ((group && text::lower(*group) != species::group_name(s.group)) ||
                (month && !species::migrates(s, *month))) {
                continue;
            }
            double burst = swim::burst_speed(s, temperature);
            double cruise = swim::cruising_speed(s);
            double half = swim::endurance(s, std::max(burst / 2, cruise * 1.0001));
            t.row({std::string(s.key), text::fixed(s.length, 2), text::fixed(burst, 2),
                   text::fixed(cruise, 2), units::duration(half)});
            json::Value r = json::Value::object();
            r.put("key", std::string(s.key))
                .put("burst_m_per_s", burst)
                .put("cruising_m_per_s", cruise)
                .put("half_burst_endurance_s", half);
            list.add(r);
        }
        if (as_json) {
            json::Value v = document("speeds");
            v.put("temperature_c", temperature).put("species", list);
            io.out << v.str();
            return ok;
        }
        io.out << "In water at " << text::fixed(temperature, 0) << " C:\n\n" << t.str();
        return ok;
    }
    text::Table t({"key", "fish", "group", "length m", "step m", "W/m3", "migrates"});
    json::Value list = json::Value::array();
    for (const species::Species& s : species::all()) {
        if (group && text::lower(*group) != species::group_name(s.group)) {
            continue;
        }
        if (month && !species::migrates(s, *month)) {
            continue;
        }
        t.row({std::string(s.key), std::string(s.name), species::group_name(s.group),
               text::fixed(s.length, 2), text::fixed(s.drop, 2), text::fixed(s.dissipation, 0),
               species::months(s.months)});
        json::Value r = json::Value::object();
        r.put("key", std::string(s.key))
            .put("name", std::string(s.name))
            .put("group", species::group_name(s.group))
            .put("length_m", s.length)
            .put("drop_m", s.drop)
            .put("dissipation_w_per_m3", s.dissipation)
            .put("migrates", species::months(s.months));
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("species");
        v.put("species", list);
        io.out << v.str();
        return ok;
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << t.str();
    return ok;
}

int units_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    args.finish(0, 0);
    json::Value list = json::Value::array();
    text::Table t({"kind", "a bare number is", "may be written in"});
    for (units::Kind k : units::kinds) {
        std::string names;
        json::Value spelt = json::Value::array();
        for (const std::string& n : units::spellings(k)) {
            names += (names.empty() ? "" : " ") + n;
            spelt.add(n);
        }
        t.row({units::name(k), units::bare_unit(k), names});
        json::Value r = json::Value::object();
        r.put("kind", std::string(units::name(k)))
            .put("bare", units::bare_unit(k))
            .put("units", spelt);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("units");
        v.put("kinds", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str()
           << "\nA quantity is written as a number and its unit, with or without a space: 15cm,\n"
              "250 l/s, 35cfs. A slope is written as a share (0.05), a percentage (5%) or one in\n"
              "so many (1:20); bafflewright convert 1:20 gives it every way.\n";
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {
namespace {

const species::Species& one_fish(const std::string& word) {
    try {
        return species::find(word);
    } catch (const InputError& e) {
        throw UsageError(e.detail());
    }
}

double fish_length(std::optional<double> given, const species::Species& s) {
    double l = given.value_or(s.length);
    if (!(l > 0.02 && l < 2.5)) {
        throw UsageError("--length is the fish's, from 2 cm to 2.5 m");
    }
    return l;
}

std::string held_for(double seconds) {
    return std::isinf(seconds) ? "without end" : units::duration(seconds);
}

}  // namespace

int swim_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double temperature = temperature_option(args);
    auto steps = args.whole("steps", 2, 40).value_or(8);
    auto length = args.quantity("length", units::Kind::length);
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1, "the fish");
    const species::Species& s = one_fish(words[0]);
    double l = fish_length(length, s);
    double burst = swim::burst_speed(s, temperature, l);
    if (svg_path) {
        // how far the fish gets in still water at each speed from its cruise to its burst
        svg::Chart chart;
        chart.title = "How far a " + std::string(s.name) + " swims before it tires";
        chart.x_label = "speed m/s";
        chart.y_label = "distance m";
        chart.y_min = 0;
        svg::Series line{"in still water", {}, {}, svg::colour(0), false, false};
        double from = swim::cruising_speed(s, l) * 1.05;
        for (int i = 0; i <= 30; ++i) {
            double u = from + (burst - from) * i / 30;
            line.x.push_back(u);
            line.y.push_back(u * swim::endurance(s, u, l));
        }
        chart.series.push_back(line);
        save(*svg_path, chart.str());
    }
    double cruise = swim::cruising_speed(s, l);
    text::Table t({"speed m/s", "lengths/s", "holds for", "covers m"});
    json::Value rows = json::Value::array();
    for (int i = 0; i <= steps; ++i) {
        double u = cruise + (burst - cruise) * i / steps;
        double time = swim::endurance(s, u, l);
        double covered = u * time;
        t.row({text::fixed(u, 2), text::fixed(u / l, 1), held_for(time),
               std::isinf(covered) ? "-" : text::fixed(covered, 0)});
        json::Value r = json::Value::object();
        r.put("speed_m_per_s", u).put("lengths_per_s", u / l).put("endurance_s", time);
        rows.add(r);
    }
    if (as_json) {
        json::Value v = document("swim");
        v.put("fish", std::string(s.key))
            .put("length_m", l)
            .put("temperature_c", temperature)
            .put("contraction_s", swim::contraction_time(l, temperature))
            .put("burst_m_per_s", burst)
            .put("cruising_m_per_s", cruise)
            .put("speeds", rows);
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"fish", std::string(s.name) + ", " + units::show(l, units::Kind::length)},
                      {"water", text::fixed(temperature, 1) + " C"},
                      {"muscle contracts in",
                       text::fixed(1000 * swim::contraction_time(l, temperature), 1) + " ms"},
                      {"burst", units::show(burst, units::Kind::speed)},
                      {"cruising", units::show(cruise, units::Kind::speed)},
                  });
    io.out << "\n" << t.str();
    return ok;
}

namespace {

// the fastest water a fish gets up runs from a metre to two hundred, at the water's temperature
// and five degrees either side
int reach_curve(const species::Species& s, double l, double temperature, bool table,
                const std::optional<std::string>& svg_path, bool as_json, Streams& io) {
    constexpr std::array<double, 9> runs{1, 2, 5, 10, 20, 50, 100, 150, 200};
    std::array<double, 3> temperatures{std::max(0.0, temperature - 5), temperature,
                                       std::min(30.0, temperature + 5)};
    if (svg_path) {
        svg::Chart chart;
        chart.title = "The fastest water a " + std::string(s.name) + " of " +
                      units::show(l, units::Kind::length) + " gets up";
        chart.x_label = "run m";
        chart.y_label = "water m/s";
        chart.y_min = 0;
        for (std::size_t k = 0; k < temperatures.size(); ++k) {
            svg::Series line{
                text::fixed(temperatures[k], 0) + " C", {}, {}, svg::colour(k), k != 1, false};
            for (double run : runs) {
                line.x.push_back(run);
                line.y.push_back(swim::fastest_water(s, run, temperatures[k], l));
            }
            chart.series.push_back(line);
        }
        save(*svg_path, chart.str());
        if (!table) {
            return ok;
        }
    }
    text::Table t({"run m", "water m/s"});
    json::Value list = json::Value::array();
    for (double run : runs) {
        double v = swim::fastest_water(s, run, temperature, l);
        t.row({text::fixed(run, 0), text::fixed(v, 2)});
        json::Value r = json::Value::object();
        r.put("run_m", run).put("fastest_water_m_per_s", v);
        list.add(r);
    }
    if (as_json) {
        json::Value d = document("reach");
        d.put("fish", std::string(s.key))
            .put("length_m", l)
            .put("temperature_c", temperature)
            .put("curve", list);
        io.out << d.str();
        return ok;
    }
    io.out << "The fastest water a " << s.name << " of " << units::show(l, units::Kind::length)
           << " gets up a run at " << text::fixed(temperature, 0) << " C:\n\n"
           << t.str();
    return ok;
}

}  // namespace

int reach_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double temperature = temperature_option(args);
    auto water = args.quantity("water", units::Kind::speed);
    auto distance = args.quantity("distance", units::Kind::length);
    auto length = args.quantity("length", units::Kind::length);
    bool curve = args.flag("curve");
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1, "the fish");
    const species::Species& s = one_fish(words[0]);
    double l = fish_length(length, s);
    if (curve || svg_path) {
        if (water || distance) {
            throw UsageError("--curve and --svg take no --water or --distance");
        }
        return reach_curve(s, l, temperature, curve, svg_path, as_json, io);
    }
    if (water.has_value() == distance.has_value()) {
        throw UsageError("give --water, the speed it swims against, or --distance, the run");
    }
    if (distance) {
        if (!(*distance > 0)) {
            throw UsageError("--distance is more than nothing");
        }
        double v = swim::fastest_water(s, *distance, temperature, l);
        if (as_json) {
            json::Value d = document("reach");
            d.put("fish", std::string(s.key))
                .put("length_m", l)
                .put("temperature_c", temperature)
                .put("distance_m", *distance)
                .put("fastest_water_m_per_s", v);
            io.out << d.str();
            return ok;
        }
        io.out << "A " << s.name << " of " << units::show(l, units::Kind::length) << " gets up "
               << units::show(*distance, units::Kind::length) << " of water running at up to "
               << units::show(v, units::Kind::speed) << " at " << text::fixed(temperature, 0)
               << " C.\n";
        return ok;
    }
    if (!(*water >= 0)) {
        throw UsageError("--water is a speed of nothing or more");
    }
    swim::Ascent a = swim::best_ascent(s, *water, temperature, l);
    if (as_json) {
        json::Value d = document("reach");
        d.put("fish", std::string(s.key))
            .put("length_m", l)
            .put("temperature_c", temperature)
            .put("water_m_per_s", *water)
            .put("swims_m_per_s", a.speed)
            .put("distance_m", a.distance)
            .put("time_s", a.time)
            .put("unlimited", a.unlimited)
            .put("stopped", a.stopped);
        io.out << d.str();
        return a.stopped ? findings : ok;
    }
    if (a.unlimited) {
        io.out << "It cruises at " << units::show(a.speed, units::Kind::speed)
               << ", faster than the water, and goes as far as it needs.\n";
        return ok;
    }
    if (a.stopped) {
        io.out << "Its burst, " << units::show(a.speed, units::Kind::speed)
               << ", is no faster than the water: it does not get up.\n";
        return findings;
    }
    facts(io.out, {
                      {"swims at", units::show(a.speed, units::Kind::speed)},
                      {"over the ground", units::show(a.speed - *water, units::Kind::speed)},
                      {"for", units::duration(a.time)},
                      {"gets", units::show(a.distance, units::Kind::length)},
                  });
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

namespace {

// the needs a kind of pass is judged by: pools by their steps, depth and power, notches by the
// water over them too, a bypass by its depth and power, a Denil channel by its openings
int needs_of_pass(const needs::Needs& n, const std::string& kind, bool as_json, Streams& io) {
    std::vector<std::pair<std::string, std::string>> rows;
    auto m = [](double v) { return units::show(v, units::Kind::length); };
    auto w = [](double v) { return units::show(v, units::Kind::dissipation); };
    if (kind == "vertical-slot") {
        rows = {{"step between pools", "at most " + m(n.drop)},
                {"slot", "at least " + m(n.slot)},
                {"pool", "at least " + m(n.pool_length) + " by " + m(n.pool_width)},
                {"water in the pools", "at least " + m(n.depth)},
                {"power in a pool", "at most " + w(n.dissipation)}};
    } else if (kind == "pool-weir") {
        rows = {{"step between pools", "at most " + m(n.drop)},
                {"notch", "at least " + m(n.slot)},
                {"water over a notch", "at least " + m(n.notch)},
                {"water in the pools", "at least " + m(n.depth)},
                {"power in a pool", "at most " + w(n.dissipation)}};
    } else if (kind == "bypass") {
        rows = {{"water in the channel", "at least " + m(n.depth)},
                {"power in the channel", "at most " + w(n.dissipation)},
                {"between resting stones", "a run the weakest fish swims, 10 m"}};
    } else if (kind == "denil") {
        rows = {{"water in the openings", "at least " + m(n.notch)},
                {"each flight", "no longer than the weakest fish swims up its water"}};
    } else {
        throw UsageError("--pass is vertical-slot, pool-weir, bypass or denil, not " + kind);
    }
    if (as_json) {
        json::Value v = document("needs");
        json::Value list = json::Value::object();
        for (const auto& [what, figure] : rows) {
            list.put(what, figure);
        }
        v.put("pass", kind).put("needs", list);
        io.out << v.str();
        return ok;
    }
    io.out << "A " << kind << " pass for these fish gives:\n\n";
    facts(io.out, rows);
    return ok;
}

}  // namespace

int needs_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto fish = fish_option(args, "salmon,brown-trout,grayling,chub,dace");
    auto kind = args.option("pass");
    args.finish(0, 0);
    needs::Needs n = needs::of(fish);
    if (kind) {
        return needs_of_pass(n, *kind, as_json, io);
    }
    if (as_json) {
        json::Value v = document("needs");
        json::Value list = json::Value::array();
        for (const species::Species* s : fish) {
            list.add(std::string(s->key));
        }
        v.put("fish", list)
            .put("drop_m", n.drop)
            .put("drop_by", n.drop_by)
            .put("dissipation_w_per_m3", n.dissipation)
            .put("dissipation_by", n.dissipation_by)
            .put("slot_m", n.slot)
            .put("slot_by", n.slot_by)
            .put("pool_length_m", n.pool_length)
            .put("pool_width_m", n.pool_width)
            .put("pool_by", n.pool_by)
            .put("depth_m", n.depth)
            .put("depth_by", n.depth_by);
        io.out << v.str();
        return ok;
    }
    text::Table t({"the pass gives", "at most or least", "set by"});
    t.row({"step between pools", "at most " + units::show(n.drop, units::Kind::length), n.drop_by});
    t.row({"power in a pool", "at most " + units::show(n.dissipation, units::Kind::dissipation),
           n.dissipation_by});
    t.row({"slot or notch", "at least " + units::show(n.slot, units::Kind::length), n.slot_by});
    t.row(
        {"pool length", "at least " + units::show(n.pool_length, units::Kind::length), n.pool_by});
    t.row({"pool width", "at least " + units::show(n.pool_width, units::Kind::length), n.pool_by});
    t.row({"water depth", "at least " + units::show(n.depth, units::Kind::length), n.depth_by});
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << t.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int leap_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double temperature = temperature_option(args);
    double angle = args.number("angle").value_or(60);
    auto fall = args.quantity("fall", units::Kind::length);
    bool curve = args.flag("curve");
    std::vector<std::string> words = args.finish(1, 1, "the fish");
    const species::Species& s = one_fish(words[0]);
    if (!(angle > 0 && angle <= 90)) {
        throw UsageError("--angle is from more than 0 to 90 degrees");
    }
    if (curve) {
        // how high it leaps in the water of each season, 2 C to 20 C
        text::Table t({"water C", "burst m/s", "leaps m", "from a pool of m"});
        json::Value list = json::Value::array();
        for (int c = 2; c <= 20; c += 2) {
            double h = culvert::leap_height(s, c, angle);
            t.row({std::to_string(c), text::fixed(swim::burst_speed(s, c), 2), text::fixed(h, 2),
                   text::fixed(culvert::take_off(h), 2)});
            json::Value v = json::Value::object();
            v.put("temperature_c", c).put("height_m", h);
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("leap");
            v.put("fish", std::string(s.key)).put("angle_degrees", angle).put("curve", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    double height = culvert::leap_height(s, temperature, angle);
    bool clears = fall && height >= *fall;
    if (as_json) {
        json::Value v = document("leap");
        v.put("fish", std::string(s.key))
            .put("leaps", s.leaps)
            .put("temperature_c", temperature)
            .put("angle_degrees", angle)
            .put("height_m", height);
        if (fall) {
            v.put("fall_m", *fall)
                .put("take_off_m", culvert::take_off(*fall))
                .put("clears", clears);
        }
        io.out << v.str();
        return fall && !clears ? findings : ok;
    }
    if (!s.leaps) {
        io.out << "A " << s.name << " does not leap: it swims through or not at all.\n";
        return fall && *fall > 0 ? findings : ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"fish", std::string(s.name)},
        {"burst", units::show(swim::burst_speed(s, temperature), units::Kind::speed) + " at " +
                      text::fixed(temperature, 0) + " C"},
        {"leaps",
         units::show(height, units::Kind::length) + " at " + text::fixed(angle, 0) + " degrees"},
    };
    if (fall) {
        rows.emplace_back("fall", units::show(*fall, units::Kind::length) +
                                      (clears ? ", cleared" : ", too high"));
        rows.emplace_back("pool below",
                          "at least " + units::show(culvert::take_off(*fall), units::Kind::length));
    }
    facts(io.out, rows);
    return fall && !clears ? findings : ok;
}

}  // namespace bw::cli
