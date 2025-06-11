#include <algorithm>
#include <cmath>
#include <map>
#include <string>

#include "bafflewright/assess.hpp"
#include "bafflewright/bypass.hpp"
#include "bafflewright/cost.hpp"
#include "bafflewright/culvert.hpp"
#include "bafflewright/denil.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/eel.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/lock.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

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

std::string level(double v) {
    return text::fixed(v, 3) + " m";
}

// the pass drawn along its length: the floor stepping down at each slot, the water over it, and
// the levels above and below the weir
std::string section_svg(const std::string& name, const pass::Pass& p, const profile::Profile& pr,
                        const std::string& at) {
    svg::Chart chart;
    chart.title = "Through the pass at " + at + ", " + name;
    chart.x_label = "distance from the exit, m";
    chart.y_label = "level m";
    svg::Series floor{"floor", {}, {}, svg::colour(1), false, false};
    svg::Series water{"water", {}, {}, svg::colour(0), false, false};
    double bay = p.pool_length + design::wall;
    for (int k = 0; k < p.slots; ++k) {
        double x = k * bay;
        floor.x.push_back(x);
        floor.y.push_back(p.sill(k));
        floor.x.push_back(x + bay);
        floor.y.push_back(p.sill(k));
        if (static_cast<std::size_t>(k) < pr.slots.size()) {
            const profile::Slot& s = pr.slots[static_cast<std::size_t>(k)];
            water.x.push_back(x);
            water.y.push_back(s.above);
            water.x.push_back(x);
            water.y.push_back(s.below);
            water.x.push_back(x + bay);
            water.y.push_back(s.below);
        }
    }
    chart.series.push_back(floor);
    if (!water.x.empty()) {
        chart.series.push_back(water);
    }
    chart.levels.push_back({pr.headwater, "above the weir"});
    chart.levels.push_back({pr.tailwater, "below the weir"});
    return chart.str();
}

}  // namespace

temperature::Record site_water(const site::File& f) {
    return f.site.temperatures_path.empty() ? temperature::Record()
                                            : temperature::load(f.site.temperatures_path);
}

design::Range site_range(const site::File& f, const std::vector<const species::Species*>& fish,
                         double low, double high) {
    if (f.site.flows_path.empty()) {
        throw InputError(
            "the site file names no flow record, so the flows a pass must work over "
            "are not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    return design::operating_range(f.site, record, species::months_of(fish), low, high);
}

namespace {

// what sizing a pass for a site starts from: the site, the fish, the flows it must work over and
// what the fish need of it
struct Brief {
    site::File file;
    std::vector<const species::Species*> fish;
    design::Range range;
    needs::Needs needs;
};

Brief brief(Args& args) {
    auto fish = optional_fish(args);
    double low = 1 - percent(args, "low", 0.05);
    double high = percent(args, "high", 0.10);
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    if (!(low > high)) {
        throw UsageError("--low is the share of days under the low flow, --high over the high");
    }
    Brief b{site::load(words[0]), {}, {}, {}};
    b.fish = fish ? *fish : b.file.site.fish;
    b.range = site_range(b.file, b.fish, low, high);
    b.needs = needs::of(b.fish);
    return b;
}

}  // namespace

int vslot_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_ini = args.flag("ini");
    Brief b = brief(args);
    const site::File& f = b.file;
    const design::Range& r = b.range;
    const needs::Needs& n = b.needs;
    double headwater = f.site.headwater(r.head_most_at);
    design::SlotPass p = design::vertical_slot(n, r.head_most, headwater);
    if (as_ini) {
        io.out << "[pass]\n"
               << "type = vertical-slot\n"
               << "slots = " << p.slots << "\n"
               << "slot = " << text::fixed(p.slot, 2) << "\n"
               << "pool_length = " << text::fixed(p.pool_length, 2) << "\n"
               << "pool_width = " << text::fixed(p.pool_width, 2) << "\n"
               << "exit_floor = " << text::fixed(p.exit_floor, 3) << "\n"
               << "entrance_floor = " << text::fixed(p.entrance_floor, 3) << "\n";
        return ok;
    }
    if (as_json) {
        json::Value v = document("vertical-slot");
        v.put("site", f.site.name)
            .put("low_flow_m3_per_s", r.low_flow)
            .put("high_flow_m3_per_s", r.high_flow)
            .put("head_m", r.head_most)
            .put("slots", p.slots)
            .put("pools", p.pools)
            .put("drop_m", p.drop)
            .put("slot_m", p.slot)
            .put("depth_m", p.depth)
            .put("flow_m3_per_s", p.flow)
            .put("jet_m_per_s", p.jet)
            .put("pool_length_m", p.pool_length)
            .put("pool_width_m", p.pool_width)
            .put("dissipation_w_per_m3", p.dissipation)
            .put("exit_floor_m", p.exit_floor)
            .put("entrance_floor_m", p.entrance_floor)
            .put("length_m", p.length)
            .put("slope", p.slope);
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"site", f.site.name},
                      {"fish run", species::months(r.months)},
                      {"flows", units::show(r.low_flow, Kind::flow) + " to " +
                                    units::show(r.high_flow, Kind::flow)},
                      {"head", m(r.head_least) + " to " + m(r.head_most)},
                      {"", ""},
                      {"slots", std::to_string(p.slots) + ", each dropping " + m(p.drop)},
                      {"pools", std::to_string(p.pools) + ", " + m(p.pool_length) + " long and " +
                                    m(p.pool_width) + " wide"},
                      {"slot", m(p.slot) + " wide, " + m(p.depth) + " of water at the design flow"},
                      {"flow", units::show(p.flow, Kind::flow)},
                      {"jet", units::show(p.jet, Kind::speed)},
                      {"power", units::show(p.dissipation, Kind::dissipation) + ", " +
                                    units::show(n.dissipation, Kind::dissipation) +
                                    " at most for " + n.dissipation_by},
                      {"exit floor", level(p.exit_floor)},
                      {"entrance floor", level(p.entrance_floor)},
                      {"length", m(p.length) + " at " + hydraulics::show_slope(p.slope)},
                  });
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int profile_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto flow = args.quantity("flow", Kind::flow);
    auto exceeded = args.number("exceeded");
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    if (flow && exceeded) {
        throw UsageError("give --flow or --exceeded, not both");
    }
    if (exceeded && !(*exceeded > 0 && *exceeded < 100)) {
        throw UsageError("--exceeded is a percentage of the days, more than 0 and under 100");
    }
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    double river = 0;
    std::string label;
    if (flow) {
        river = *flow;
    } else {
        if (f.site.flows_path.empty()) {
            throw UsageError("the site file names no flow record: give --flow");
        }
        double share = exceeded.value_or(50) / 100;
        river = flows::load(f.site.flows_path).exceeded(share);
        label = "Q" + text::fixed(100 * share, 0) + ", ";
    }
    profile::Profile pr = profile::at(f.site, p, river);
    needs::Needs n = needs::of(f.site.fish);
    std::vector<std::string> heading{"slot",   "sill m",  "above m",  "depth m",
                                     "step m", "jet m/s", "pool W/m3"};
    if (pr.notches) {
        heading.emplace_back("over the notch");
    }
    text::Table t(heading);
    json::Value slots = json::Value::array();
    for (std::size_t k = 0; k < pr.slots.size(); ++k) {
        const profile::Slot& s = pr.slots[k];
        std::string power = k < pr.pools.size() ? text::fixed(pr.pools[k].dissipation, 0) : "";
        std::vector<std::string> row{std::to_string(k + 1),
                                     text::fixed(s.sill, 3),
                                     text::fixed(s.above, 3),
                                     text::fixed(s.depth, 3),
                                     text::fixed(s.drop, 3),
                                     text::fixed(s.jet, 2),
                                     power};
        if (pr.notches) {
            // the water below over the crest drowns the notch, and fish swim through
            row.emplace_back(s.below > s.sill ? "streams" : "plunges");
        }
        t.row(row);
        json::Value r = json::Value::object();
        r.put("sill_m", s.sill)
            .put("above_m", s.above)
            .put("depth_m", s.depth)
            .put("drop_m", s.drop)
            .put("jet_m_per_s", s.jet);
        if (pr.notches) {
            r.put("streaming", s.below > s.sill);
        }
        if (k < pr.pools.size()) {
            r.put("pool_dissipation_w_per_m3", pr.pools[k].dissipation);
        }
        slots.add(r);
    }
    if (svg_path) {
        save(*svg_path, section_svg(f.site.name, p, pr, label + units::show(river, Kind::flow)));
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    bool fails = pr.dry || pr.drowned || pr.most_drop() > n.drop + 1e-9 ||
                 pr.least_depth() < n.depth - 1e-9 || pr.most_dissipation() > n.dissipation;
    if (as_json) {
        json::Value v = document("profile");
        v.put("river_flow_m3_per_s", river)
            .put("headwater_m", pr.headwater)
            .put("tailwater_m", pr.tailwater)
            .put("flow_m3_per_s", pr.flow)
            .put("dry", pr.dry)
            .put("drowned", pr.drowned)
            .put("most_drop_m", pr.most_drop())
            .put("least_depth_m", pr.least_depth())
            .put("most_dissipation_w_per_m3", pr.most_dissipation())
            .put("within_needs", !fails)
            .put("slots", slots);
        io.out << v.str();
        return fails ? findings : ok;
    }
    facts(io.out,
          {
              {"river", label + units::show(river, Kind::flow)},
              {"above the weir", level(pr.headwater)},
              {"below the weir", level(pr.tailwater)},
              {"through the pass", units::show(pr.flow, Kind::flow) + ", " +
                                       text::fixed(100 * pr.flow / river, 1) + "% of the river"},
          });
    if (pr.dry) {
        io.out << "\nThe water above stands below the exit's sill: the pass is dry.\n";
        return findings;
    }
    if (pr.drowned) {
        io.out << "\nThe water below stands as high as above: the weir and the pass are drowned.\n";
        return findings;
    }
    if (pr.channel) {
        // a bypass has no slots to list: its water is alike all the way down
        const profile::Slot& s = pr.slots.front();
        io.out << "\n";
        facts(io.out,
              {
                  {"channel", m(p.length()) + " at " + hydraulics::show_slope(p.channel->slope)},
                  {"depth", m(s.depth) + ", " + m(n.depth) + " at least"},
                  {"speed", units::show(s.jet, Kind::speed)},
                  {"power", units::show(pr.most_dissipation(), Kind::dissipation) + ", " +
                                units::show(n.dissipation, Kind::dissipation) + " at most"},
              });
        return fails ? findings : ok;
    }
    io.out << "\n" << t.str() << "\n";
    facts(io.out,
          {
              {"largest step", m(pr.most_drop()) + ", " + m(n.drop) + " at most"},
              {"shallowest", m(pr.least_depth()) + ", " + m(n.depth) + " at least"},
              {"roughest pool", units::show(pr.most_dissipation(), Kind::dissipation) + ", " +
                                    units::show(n.dissipation, Kind::dissipation) + " at most"},
          });
    return fails ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {

int assess_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    double attraction = percent(args, "attraction", 0.05);
    double target = percent(args, "target", 0.90);
    double scale = args.number("scale").value_or(1);
    double low_scale = args.number("low-flows").value_or(1);
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    if (!(scale > 0 && scale < 10) || !(low_scale > 0 && low_scale < 10)) {
        throw UsageError("--scale and --low-flows are factors from more than 0 to under 10");
    }
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    if (f.site.flows_path.empty()) {
        throw InputError("the site file names no flow record, so the days are not known");
    }
    flows::Record record = flows::load(f.site.flows_path).scaled(scale, low_scale);
    auto seasons = assess::season(f.site, p, record, attraction, site_water(f));
    text::Table t({"fish", "runs", "days", "works", "found", "lost to"});
    json::Value list = json::Value::array();
    int short_of = 0;
    for (const assess::Season& s : seasons) {
        std::string lost;
        json::Value faults = json::Value::object();
        for (std::size_t i = 1; i < s.faults.size(); ++i) {
            if (s.faults[i]) {
                lost += (lost.empty() ? "" : ", ") +
                        std::string(assess::fault_name(static_cast<assess::Fault>(i))) + " " +
                        std::to_string(s.faults[i]);
            }
            faults.put(assess::fault_name(static_cast<assess::Fault>(i)), s.faults[i]);
        }
        bool enough = s.share_found() >= target;
        short_of += enough ? 0 : 1;
        t.row({std::string(s.fish->key), species::months(s.fish->months), std::to_string(s.days),
               text::fixed(100 * s.share_working(), 0) + "%",
               text::fixed(100 * s.share_found(), 0) + "%", lost.empty() ? "-" : lost});
        json::Value r = json::Value::object();
        r.put("fish", std::string(s.fish->key))
            .put("days", s.days)
            .put("works_days", s.works)
            .put("found_days", s.found)
            .put("share_working", s.share_working())
            .put("share_found", s.share_found())
            .put("meets_target", enough)
            .put("lost", faults);
        list.add(r);
    }
    if (as_csv) {
        text::Table c({"fish", "days", "works", "found", "dry", "drowned", "too steep",
                       "too shallow", "too rough", "too fast"});
        for (const assess::Season& s : seasons) {
            std::vector<std::string> row{std::string(s.fish->key), std::to_string(s.days),
                                         std::to_string(s.works), std::to_string(s.found)};
            for (std::size_t i = 1; i < s.faults.size(); ++i) {
                row.push_back(std::to_string(s.faults[i]));
            }
            c.row(row);
        }
        io.out << c.csv();
        return short_of ? findings : ok;
    }
    if (as_json) {
        json::Value v = document("assess");
        v.put("site", f.site.name)
            .put("record", record.name())
            .put("attraction_share", attraction)
            .put("target_share", target)
            .put("fish", list);
        io.out << v.str();
        return short_of ? findings : ok;
    }
    facts(io.out, {
                      {"site", f.site.name},
                      {"pass", std::string(pass::type_name(p.type)) + ", " +
                                   std::to_string(p.slots) + " slots"},
                      {"record", record.name() + ", " + std::to_string(record.size()) + " days"},
                      {"found", "on days it takes " + text::fixed(100 * attraction, 1) +
                                    "% of the river or more"},
                  });
    io.out << "\n" << t.str();
    if (short_of) {
        io.out << "\n"
               << short_of << (short_of == 1 ? " fish finds" : " fish find")
               << " the pass working on fewer than " << text::fixed(100 * target, 0)
               << "% of the days it runs.\n";
    }
    return short_of ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {

int weirs_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_ini = args.flag("ini");
    Brief b = brief(args);
    const site::File& f = b.file;
    const design::Range& r = b.range;
    const needs::Needs& n = b.needs;
    design::WeirPass p = design::pool_weir(n, r.head_most, f.site.headwater(r.head_most_at));
    if (as_ini) {
        io.out << "[pass]\n"
               << "type = pool-weir\n"
               << "slots = " << p.weirs << "\n"
               << "slot = " << text::fixed(p.notch, 2) << "\n"
               << "pool_length = " << text::fixed(p.pool_length, 2) << "\n"
               << "pool_width = " << text::fixed(p.pool_width, 2) << "\n"
               << "pool_depth = " << text::fixed(p.pool_depth, 2) << "\n"
               << "exit_floor = " << text::fixed(p.exit_crest, 3) << "\n"
               << "entrance_floor = " << text::fixed(p.entrance_crest, 3) << "\n";
        return ok;
    }
    if (as_json) {
        json::Value v = document("pool-weir");
        v.put("site", f.site.name)
            .put("low_flow_m3_per_s", r.low_flow)
            .put("high_flow_m3_per_s", r.high_flow)
            .put("head_m", r.head_most)
            .put("weirs", p.weirs)
            .put("pools", p.pools)
            .put("drop_m", p.drop)
            .put("notch_m", p.notch)
            .put("notch_head_m", p.head)
            .put("pool_depth_m", p.pool_depth)
            .put("flow_m3_per_s", p.flow)
            .put("streaming", p.streaming)
            .put("pool_length_m", p.pool_length)
            .put("pool_width_m", p.pool_width)
            .put("dissipation_w_per_m3", p.dissipation)
            .put("exit_crest_m", p.exit_crest)
            .put("entrance_crest_m", p.entrance_crest)
            .put("length_m", p.length)
            .put("slope", p.slope);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"site", f.site.name},
              {"fish run", species::months(r.months)},
              {"flows",
               units::show(r.low_flow, Kind::flow) + " to " + units::show(r.high_flow, Kind::flow)},
              {"head", m(r.head_least) + " to " + m(r.head_most)},
              {"", ""},
              {"weirs", std::to_string(p.weirs) + ", each dropping " + m(p.drop)},
              {"pools", std::to_string(p.pools) + ", " + m(p.pool_length) + " long, " +
                            m(p.pool_width) + " wide and " + m(p.pool_depth) + " under the crests"},
              {"notch", m(p.notch) + " wide, " + m(p.head) + " of water over it"},
              {"water", p.streaming ? "streams through the notches"
                                    : "plunges over the notches: fish must leap or burst"},
              {"flow", units::show(p.flow, Kind::flow)},
              {"power", units::show(p.dissipation, Kind::dissipation) + ", " +
                            units::show(n.dissipation, Kind::dissipation) + " at most for " +
                            n.dissipation_by},
              {"exit crest", level(p.exit_crest)},
              {"entrance crest", level(p.entrance_crest)},
              {"length", m(p.length) + " at " + hydraulics::show_slope(p.slope)},
          });
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int denil_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto head = args.quantity("head", Kind::length);
    double slope = slope_option(args, 0.15);
    auto opening = args.quantity("opening", Kind::length);
    auto depth = args.quantity("depth", Kind::length);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,sea-trout,brown-trout");
    args.finish(0, 0);
    if (!head || !(*head > 0)) {
        throw UsageError("give --head, the head the pass climbs, more than nothing");
    }
    denil::Channel c{slope, opening.value_or(0.6), depth.value_or(0.6)};
    if (!(c.opening > 0) || !(c.depth > 0)) {
        throw UsageError("--opening and --depth are more than nothing");
    }
    denil::Layout l = denil::lay_out(c, *head, fish, temperature);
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
    args.finish(0, 0);
    if (!length || !span || !flow) {
        throw UsageError("give --length, --span and --flow");
    }
    culvert::Box b{*length, *span, slope, roughness, perch, pool};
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

int attraction_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double share = percent(args, "share", 0.05);
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    if (f.site.flows_path.empty()) {
        throw InputError("the site file names no flow record, so the river's flows are not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    flows::Record season = record.months(species::months_of(f.site.fish));
    // the jet at the entrance must be one the fish notice and can swim into
    double sensed = 0;
    double strongest = 1e9;
    for (const species::Species* s : f.site.fish) {
        sensed = std::max(sensed, 0.5 * swim::cruising_speed(*s));
        strongest = std::min(strongest, 0.8 * swim::burst_speed(*s, f.site.temperature));
    }
    text::Table t({"flow", "river m3/s", "pass m3/s", "share", "more needed", "jet m/s", "jet"});
    json::Value list = json::Value::array();
    int short_days = 0;
    constexpr std::array<double, 7> at{0.95, 0.80, 0.70, 0.50, 0.30, 0.20, 0.10};
    for (double q_share : at) {
        double river = season.exceeded(q_share);
        profile::Profile pr = profile::at(f.site, p, river);
        double extra = std::max(0.0, share * river - pr.flow);
        double jet = pr.slots.empty() ? 0 : pr.slots.back().jet;
        std::string verdict = pr.slots.empty()  ? "none"
                              : jet < sensed    ? "too weak to notice"
                              : jet > strongest ? "too strong to enter"
                                                : "good";
        short_days += extra > 0 ? 1 : 0;
        std::string name = "Q" + text::fixed(100 * q_share, 0);
        t.row({name, text::fixed(river, 3), text::fixed(pr.flow, 3),
               text::fixed(100 * pr.flow / river, 1) + "%", text::fixed(extra, 3),
               text::fixed(jet, 2), verdict});
        json::Value v = json::Value::object();
        v.put("exceeded", name)
            .put("river_m3_per_s", river)
            .put("pass_m3_per_s", pr.flow)
            .put("share", pr.flow / river)
            .put("extra_m3_per_s", extra)
            .put("entrance_jet_m_per_s", jet)
            .put("jet", verdict);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("attraction");
        v.put("site", f.site.name)
            .put("share_wanted", share)
            .put("jet_least_m_per_s", sensed)
            .put("jet_most_m_per_s", strongest)
            .put("flows", list);
        io.out << v.str();
        return short_days ? findings : ok;
    }
    facts(io.out, {
                      {"site", f.site.name},
                      {"wanted", text::fixed(100 * share, 1) + "% of the river through the pass"},
                      {"entrance jet", units::show(sensed, Kind::speed) + " to " +
                                           units::show(strongest, Kind::speed) +
                                           ", noticed by every fish and entered by the weakest"},
                  });
    io.out << "\n" << t.str();
    if (short_days) {
        io.out << "\nThe pass needs more water to draw fish at " << short_days
               << (short_days == 1 ? " flow" : " flows")
               << " of the seven: an attraction channel beside its entrance.\n";
    }
    return short_days ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {

int cost_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    cost::Rates rates;
    rates.concrete = args.number("concrete").value_or(rates.concrete);
    rates.dig = args.number("dig").value_or(rates.dig);
    rates.shutters = args.number("shutters").value_or(rates.shutters);
    rates.contingency = percent(args, "contingency", rates.contingency);
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    // the deepest the water stands over a sill across the flows the pass must work over
    double water = 0;
    design::Range r = site_range(f, f.site.fish, 0.95, 0.10);
    for (int i = 0; i <= 20; ++i) {
        double q = r.low_flow * std::pow(r.high_flow / r.low_flow, i / 20.0);
        for (const profile::Slot& s : profile::at(f.site, p, q).slots) {
            water = std::max(water, s.depth);
        }
    }
    if (!(water > 0)) {
        throw InputError("the pass is dry over all its flows, so its walls have no height");
    }
    cost::Quantities quantities = cost::of(p, water);
    cost::Price price = cost::price(quantities, rates);
    double head = p.exit_floor - p.entrance_floor + p.step();
    if (as_json) {
        json::Value v = document("cost");
        v.put("site", f.site.name)
            .put("length_m", quantities.length)
            .put("height_m", quantities.height)
            .put("dig_m3", quantities.dig)
            .put("concrete_m3", quantities.concrete())
            .put("shutters_m2", quantities.shutters)
            .put("dig", price.dig)
            .put("concrete", price.concrete)
            .put("shutters", price.shutters)
            .put("works", price.works)
            .put("total", price.total)
            .put("per_metre_of_head", price.total / head);
        io.out << v.str();
        return ok;
    }
    text::Table t({"item", "quantity", "rate", "cost"});
    t.row({"digging", text::fixed(quantities.dig, 0) + " m3", text::fixed(rates.dig, 0),
           text::fixed(price.dig, 0)});
    t.row({"concrete", text::fixed(quantities.concrete(), 1) + " m3",
           text::fixed(rates.concrete, 0), text::fixed(price.concrete, 0)});
    t.row({"shuttering", text::fixed(quantities.shutters, 0) + " m2",
           text::fixed(rates.shutters, 0), text::fixed(price.shutters, 0)});
    if (quantities.stone > 0) {
        t.row({"stone", text::fixed(quantities.stone, 0) + " m3", text::fixed(rates.stone, 0),
               text::fixed(price.stone, 0)});
    }
    t.row({"the works", "", "", text::fixed(price.works, 0)});
    t.row({"contingency", text::fixed(100 * rates.contingency, 0) + "%", "",
           text::fixed(price.total - price.works, 0)});
    t.row({"total", "", "", text::fixed(price.total, 0)});
    facts(io.out, {
                      {"site", f.site.name},
                      {"pass", std::string(pass::type_name(p.type)) + ", " + m(quantities.length) +
                                   " long, walls " + m(quantities.height) + " high"},
                      {"concrete", text::fixed(quantities.floor, 1) + " m3 floor, " +
                                       text::fixed(quantities.sides, 1) + " m3 side walls, " +
                                       text::fixed(quantities.cross, 1) + " m3 cross walls"},
                  });
    io.out << "\n" << t.str() << "\n";
    facts(io.out, {{"per metre of head", text::fixed(price.total / head, 0)}});
    return ok;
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
    args.finish(0, 0);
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

namespace bw::cli {

int months_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    if (f.site.flows_path.empty()) {
        throw InputError("the site file names no flow record, so its months are not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    temperature::Record water = site_water(f);
    constexpr std::array<const char*, 12> names{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    text::Table t({"month", "running", "river m3/s", "pass m3/s", "water C", "works"});
    json::Value list = json::Value::array();
    std::map<double, profile::Profile> worked;
    for (int m = 1; m <= 12; ++m) {
        std::string running;
        for (const species::Species* s : f.site.fish) {
            if (species::migrates(*s, m)) {
                running += (running.empty() ? "" : ",") + std::string(s->key);
            }
        }
        flows::Record month = record.months(1u << (m - 1));
        double median = month.exceeded(0.5);
        profile::Profile mid = profile::at(f.site, p, median);
        // the share of the month's days the pass lets every running fish through
        int days = 0;
        int good = 0;
        for (const flows::Day& d : month.days()) {
            auto at = worked.find(d.flow);
            if (at == worked.end()) {
                at = worked.emplace(d.flow, profile::at(f.site, p, d.flow)).first;
            }
            bool all = true;
            for (const species::Species* s : f.site.fish) {
                if (species::migrates(*s, m) &&
                    assess::judge(at->second, *s, water.on(d.date, f.site.temperature)) !=
                        assess::Fault::none) {
                    all = false;
                }
            }
            ++days;
            good += all ? 1 : 0;
        }
        double t_mean = water.monthly_mean(m, f.site.temperature);
        std::string share = running.empty() ? "-" : text::fixed(100.0 * good / days, 0) + "%";
        t.row({names[static_cast<std::size_t>(m - 1)], running.empty() ? "-" : running,
               text::fixed(median, 3), text::fixed(mid.flow, 3), text::fixed(t_mean, 1), share});
        json::Value v = json::Value::object();
        v.put("month", m)
            .put("median_flow_m3_per_s", median)
            .put("pass_flow_m3_per_s", mid.flow)
            .put("water_c", t_mean);
        if (!running.empty()) {
            v.put("share_working", static_cast<double>(good) / days);
        }
        list.add(v);
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("months");
        v.put("site", f.site.name).put("months", list);
        io.out << v.str();
        return ok;
    }
    io.out << f.site.name << ", " << pass::type_name(p.type) << " pass, month by month\n\n"
           << t.str();
    return ok;
}

}  // namespace bw::cli
