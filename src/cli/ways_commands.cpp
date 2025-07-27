#include <cmath>
#include <map>
#include <optional>
#include <string>

#include "bafflewright/bypass.hpp"
#include "bafflewright/counts.hpp"
#include "bafflewright/culvert.hpp"
#include "bafflewright/denil.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/eel.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/lock.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

// The other ways up a weir than a stair of pools: a Denil channel, a nature-like bypass, an eel
// ramp and a fish lock, and the culverts fish must get through on the way.

namespace bw::cli {
namespace {

using units::Kind;

std::string m(double v) {
    return units::show(v, Kind::length);
}

double needed_length(Args& args, std::string_view name) {
    auto v = args.quantity(name, Kind::length);
    if (!v) {
        throw UsageError("give --" + std::string(name));
    }
    return *v;
}

}  // namespace
}  // namespace bw::cli

namespace bw::cli {

int denil_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto head = args.quantity("head", Kind::length);
    double slope = slope_option(args, 0.15);
    auto opening = args.quantity("opening", Kind::length);
    auto depth = args.quantity("depth", Kind::length);
    double temperature = temperature_option(args);
    auto chosen = optional_fish(args);
    auto site_path = args.option("site");
    bool as_ini = args.flag("ini");
    args.finish(0, 0);
    std::vector<const species::Species*> fish =
        chosen.value_or(species::list("salmon,sea-trout,brown-trout"));
    // with a site, the head is the most the weir holds over its fish's flows, and the exit's
    // floor an opening's depth under the water above then
    std::optional<double> exit_floor;
    if (site_path) {
        if (head) {
            throw UsageError("give --head or --site, not both");
        }
        site::File f = site::load(*site_path);
        if (!chosen) {
            fish = f.site.fish;
        }
        design::Range r = site_range(f, fish, 0.95, 0.10);
        head = r.head_most;
        exit_floor = f.site.headwater(r.head_most_at) - depth.value_or(opening.value_or(0.6));
    } else if (as_ini) {
        throw UsageError("--ini writes a pass for a site: give --site");
    }
    if (!head || !(*head > 0)) {
        throw UsageError("give --head, the head the pass climbs, more than nothing");
    }
    denil::Channel c{slope, opening.value_or(0.6), depth.value_or(opening.value_or(0.6))};
    if (!(c.opening > 0) || !(c.depth > 0)) {
        throw UsageError("--opening and --depth are more than nothing");
    }
    denil::Layout l = denil::lay_out(c, *head, fish, temperature);
    if (as_ini) {
        io.out << pass::section(design::as_pass(l, c, *head, *exit_floor));
        return ok;
    }
    text::Table t({"fish", "reaches m", "flight"});
    json::Value reaches = json::Value::array();
    for (const denil::Reach& r : l.reaches) {
        t.row({std::string(r.fish->key), r.unlimited ? "without end" : text::fixed(r.distance, 1),
               r.unlimited || r.distance * denil::margin >= l.flight - 1e-9 ? "gets up"
                                                                            : "rests short"});
        json::Value v = json::Value::object();
        v.put("fish", std::string(r.fish->key)).put("unlimited", r.unlimited);
        if (!r.unlimited) {
            v.put("reach_m", r.distance);
        }
        reaches.add(v);
    }
    if (as_json) {
        json::Value v = document("denil");
        v.put("head_m", *head)
            .put("slope", slope)
            .put("opening_m", c.opening)
            .put("depth_m", c.depth)
            .put("flow_m3_per_s", l.flow)
            .put("speed_m_per_s", l.speed)
            .put("channel_m", l.channel)
            .put("flights", l.flights)
            .put("flight_m", l.flight)
            .put("resting_pools", l.resting_pools)
            .put("fish", reaches);
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"channel", m(l.channel) + " at " + hydraulics::show_slope(slope)},
                      {"opening", m(c.opening) + " wide, " + m(c.depth) + " of water"},
                      {"flow", units::show(l.flow, Kind::flow)},
                      {"speed", units::show(l.speed, Kind::speed)},
                      {"flights", std::to_string(l.flights) + " of " + m(l.flight) +
                                      (l.weakest ? ", set by " + std::string(l.weakest->key)
                                                 : ", every fish cruising up")},
                      {"resting pools", std::to_string(l.resting_pools)},
                      {"water", text::fixed(temperature, 1) + " C"},
                  });
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int bypass_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto head = args.quantity("head", Kind::length);
    double slope = slope_option(args, 0.01);
    auto flow = args.quantity("flow", Kind::flow);
    auto bed = args.quantity("bed", Kind::length);
    double sides = args.number("sides").value_or(1.5);
    auto stones = args.quantity("stones", Kind::length);
    auto roughness = args.number("roughness");
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,brown-trout,grayling,chub,dace");
    args.finish(0, 0);
    if (!head || !flow || !bed) {
        throw UsageError("give --head, --flow and --bed");
    }
    if (stones && roughness) {
        throw UsageError("give --stones or --roughness, not both");
    }
    double n = roughness ? *roughness : bypass::strickler(stones.value_or(0.25));
    bypass::Channel c{*bed, sides, slope, n};
    bypass::Water w = bypass::at(c, *flow);
    double length = *head / slope;
    text::Table t({"fish", "needs m", "the water", "the channel"});
    json::Value list = json::Value::array();
    int held = 0;
    for (const species::Species* s : fish) {
        double need = std::max(2.5 * s->height * s->length, 0.3);
        swim::Ascent a = swim::best_ascent(*s, w.speed, temperature);
        std::string verdict = "gets up";
        if (w.depth < need) {
            verdict = "too shallow";
        } else if (w.dissipation > s->dissipation) {
            verdict = "too rough";
        } else if (a.stopped) {
            verdict = "too fast";
        } else if (!a.unlimited && a.distance < 10) {
            // it rests behind the stones, but must get from one to the next
            verdict = "too fast between stones";
        }
        held += verdict == "gets up" ? 0 : 1;
        t.row({std::string(s->key), text::fixed(need, 2),
               a.unlimited ? "cruises up"
               : a.stopped ? "held back"
                           : text::fixed(a.distance, 0) + " m",
               verdict});
        json::Value r = json::Value::object();
        r.put("fish", std::string(s->key)).put("depth_needed_m", need).put("verdict", verdict);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("bypass");
        v.put("head_m", *head)
            .put("slope", slope)
            .put("length_m", length)
            .put("flow_m3_per_s", *flow)
            .put("roughness", n)
            .put("depth_m", w.depth)
            .put("speed_m_per_s", w.speed)
            .put("froude", w.froude)
            .put("dissipation_w_per_m3", w.dissipation)
            .put("fish", list);
        io.out << v.str();
        return held ? findings : ok;
    }
    facts(io.out,
          {
              {"channel", m(length) + " at " + hydraulics::show_slope(slope)},
              {"section", m(*bed) + " bed, banks " + text::fixed(sides, 1) + " to 1"},
              {"roughness", text::fixed(n, 3) + (roughness ? "" : " from the stones")},
              {"depth", m(w.depth)},
              {"speed", units::show(w.speed, Kind::speed) + ", Froude " + text::fixed(w.froude, 2)},
              {"power", units::show(w.dissipation, Kind::dissipation)},
          });
    io.out << "\n" << t.str();
    return held ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {

namespace {

// each fish's way through a culvert on each day of the months it runs, the culvert taking a
// share of the river's flow, as one of several barrels does
int culvert_season(const culvert::Box& b, const std::vector<const species::Species*>& fish,
                   const flows::Record& record, double share, double temperature, bool as_json,
                   Streams& io) {
    if (!(share > 0)) {
        throw UsageError("--share is the share of the river the culvert takes, more than 0");
    }
    text::Table t({"fish", "runs", "days", "gets through", "held by"});
    json::Value list = json::Value::array();
    int short_of = 0;
    for (const species::Species* f : fish) {
        int days = 0;
        int through = 0;
        std::map<std::string, int> held;
        for (const flows::Day& d : record.days()) {
            if (!species::migrates(*f, d.date.month) || !(d.flow > 0)) {
                continue;
            }
            ++days;
            std::string verdict = culvert::through(b, d.flow * share, *f, temperature).verdict;
            if (verdict == "gets through") {
                ++through;
            } else {
                ++held[verdict];
            }
        }
        std::string why;
        for (const auto& [verdict, n] : held) {
            why += (why.empty() ? "" : ", ") + verdict + " " + std::to_string(n);
        }
        double part = days ? static_cast<double>(through) / days : 0;
        short_of += part < 0.9 ? 1 : 0;
        t.row({std::string(f->key), species::months(f->months), std::to_string(days),
               text::fixed(100 * part, 0) + "%", why.empty() ? "-" : why});
        json::Value v = json::Value::object();
        v.put("fish", std::string(f->key)).put("days", days).put("share_through", part);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("culvert-season");
        v.put("record", record.name()).put("fish", list);
        io.out << v.str();
        return short_of ? findings : ok;
    }
    io.out << "Through the culvert on the days of " << record.name() << ":\n\n" << t.str();
    return short_of ? findings : ok;
}

}  // namespace

int culvert_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto length = args.quantity("length", Kind::length);
    auto span = args.quantity("span", Kind::length);
    auto flow = args.quantity("flow", Kind::flow);
    double slope = slope_option(args, 0.01);
    double roughness = args.number("roughness").value_or(0.015);
    double perch = args.quantity("perch", Kind::length).value_or(0);
    double pool = args.quantity("pool", Kind::length).value_or(1);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,brown-trout,chub,dace,eel");
    auto record_path = args.option("flows");
    double share = percent(args, "share", 1);
    args.finish(0, 0);
    if (!length || !span || (!flow && !record_path)) {
        throw UsageError("give --length, --span and --flow or --flows");
    }
    if (flow && record_path) {
        throw UsageError("give --flow or --flows, not both");
    }
    culvert::Box b{*length, *span, slope, roughness, perch, pool};
    if (record_path) {
        return culvert_season(b, fish, flows::load(*record_path), share, temperature, as_json, io);
    }
    text::Table t({"fish", "leaps m", "reach m", "the culvert"});
    json::Value list = json::Value::array();
    int held = 0;
    double d = 0;
    double v = 0;
    for (const species::Species* s : fish) {
        culvert::Passage p = culvert::through(b, *flow, *s, temperature);
        d = p.depth;
        v = p.speed;
        held += p.verdict == "gets through" ? 0 : 1;
        double leap = culvert::leap_height(*s, temperature);
        t.row({std::string(s->key), s->leaps ? text::fixed(leap, 2) : "-",
               std::isinf(p.reach) ? "without end" : text::fixed(p.reach, 0), p.verdict});
        json::Value r = json::Value::object();
        r.put("fish", std::string(s->key)).put("verdict", p.verdict);
        list.add(r);
    }
    if (as_json) {
        json::Value out = document("culvert");
        out.put("length_m", *length)
            .put("span_m", *span)
            .put("slope", slope)
            .put("flow_m3_per_s", *flow)
            .put("depth_m", d)
            .put("speed_m_per_s", v)
            .put("perch_m", perch)
            .put("fish", list);
        io.out << out.str();
        return held ? findings : ok;
    }
    facts(io.out, {
                      {"barrel", m(*length) + " long, " + m(*span) + " wide at " +
                                     hydraulics::show_slope(slope)},
                      {"water", m(d) + " deep at " + units::show(v, Kind::speed)},
                      {"outlet", perch > 0 ? m(perch) + " over the water below, " + m(pool) +
                                                 " of pool under it"
                                           : "at the water below"},
                  });
    io.out << "\n" << t.str();
    return held ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {

int eel_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto head = args.quantity("head", Kind::length);
    double angle = args.number("angle").value_or(30);
    double width = args.quantity("width", Kind::length).value_or(0.3);
    std::string substrate = args.option("substrate").value_or("bristle");
    double least = args.quantity("least", Kind::length).value_or(0.07);
    double most = args.quantity("most", Kind::length).value_or(0.4);
    args.finish(0, 0);
    if (!head) {
        throw UsageError("give --head, the head the ramp climbs");
    }
    const eel::Kind* k = nullptr;
    try {
        k = &eel::named(substrate);
    } catch (const InputError& e) {
        throw UsageError("--substrate: " + e.detail());
    }
    eel::Plan p = eel::plan({*head, angle, width, k->substrate}, least, most);
    bool fine = p.serves && !p.too_steep;
    if (as_json) {
        json::Value v = document("eel");
        v.put("head_m", *head)
            .put("angle_degrees", angle)
            .put("width_m", width)
            .put("substrate", std::string(k->name))
            .put("length_m", p.length)
            .put("rests", p.rests)
            .put("flow_m3_per_s", p.flow)
            .put("climb_s", p.climb_time)
            .put("too_steep", p.too_steep)
            .put("serves", p.serves);
        io.out << v.str();
        return fine ? ok : findings;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"ramp", m(p.length) + " along its slope at " + text::fixed(angle, 0) + " degrees, " +
                     m(width) + " wide"},
        {"substrate", std::string(k->name) + ", for eels of " + m(k->least) + " to " + m(k->most) +
                          ", laid at " + text::fixed(k->steepest, 0) + " degrees at most"},
        {"wetted by", text::fixed(1000 * p.flow, 2) + " L/s"},
        {"resting places",
         std::to_string(p.rests) + ", one every " + text::fixed(eel::between_rests, 0) + " m"},
        {"climb", units::duration(p.climb_time) + " for an eel without a rest"},
    };
    if (p.too_steep) {
        rows.emplace_back("too steep",
                          "lay it at " + text::fixed(k->steepest, 0) + " degrees or less");
    }
    if (!p.serves) {
        rows.emplace_back(
            "eels", m(least) + " to " + m(most) + " are not all served by " + std::string(k->name));
    }
    facts(io.out, rows);
    return fine ? ok : findings;
}

}  // namespace bw::cli

namespace bw::cli {

int lock_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double head = needed_length(args, "head");
    double area = args.quantity("area", Kind::area).value_or(20);
    double depth = args.quantity("depth", Kind::length).value_or(1.5);
    double valve = args.quantity("valve", Kind::area).value_or(0.25);
    double attract = args.quantity("attract", Kind::time).value_or(1800);
    double exit = args.quantity("exit", Kind::time).value_or(900);
    double density = args.number("density").value_or(2);
    auto peak = args.number("peak");
    auto counts_path = args.option("counts");
    args.finish(0, 0);
    if (counts_path) {
        if (peak) {
            throw UsageError("give --peak or --counts, not both");
        }
        auto days = counts::busiest(counts::load(*counts_path), {}, 1);
        if (days.empty()) {
            throw InputError("the counts hold no fish going up");
        }
        peak = days.front().second;
    }
    lock::Chamber c{area, depth, head, valve};
    lock::Cycle cy = lock::cycle(c, attract, exit);
    double lifts = lock::capacity(c, cy, density);
    bool short_of = peak && *peak > lifts;
    if (as_json) {
        json::Value v = document("lock");
        v.put("head_m", head)
            .put("area_m2", area)
            .put("depth_m", depth)
            .put("valve_m2", valve)
            .put("fill_s", cy.fill)
            .put("cycle_s", cy.total())
            .put("cycles_a_day", lock::cycles_a_day(cy))
            .put("fish_a_day", lifts);
        io.out << v.str();
        return short_of ? findings : ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"chamber", units::show(area, Kind::area) + ", " + m(depth) + " of water when empty"},
        {"lifts", m(head) + " through a valve of " + units::show(valve, Kind::area)},
        {"fills in", units::duration(cy.fill) + ", empties in as long"},
        {"cycle", units::duration(cy.total()) + ": " + units::duration(cy.attract) +
                      " drawing fish in, " + units::duration(cy.exit) + " letting them out"},
        {"a day", text::fixed(lock::cycles_a_day(cy), 0) + " cycles, " + text::fixed(lifts, 0) +
                      " fish at " + text::fixed(density, 1) + " to the cubic metre"},
    };
    if (peak) {
        rows.emplace_back("busiest day", text::fixed(*peak, 0) + " fish, " +
                                             (short_of ? "more than it lifts" : "within it"));
    }
    facts(io.out, rows);
    return short_of ? findings : ok;
}

}  // namespace bw::cli
