#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/species.hpp"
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

}  // namespace

int convert_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto kind_word = args.option("kind");
    std::vector<std::string> words = args.finish(1, 1, "the quantity");
    std::string word = words[0];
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
              "250 l/s, 35cfs.\n";
    return ok;
}

}  // namespace bw::cli
