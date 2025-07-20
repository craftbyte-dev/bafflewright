#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>

#include "bafflewright/assess.hpp"
#include "bafflewright/cost.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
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

namespace {

// the pass's figures at the flows the river is above on 95 to 5 per cent of its days
int profile_range(const site::File& f, bool as_json, bool as_csv, Streams& io) {
    pass::Pass p = pass::of(f);
    if (f.site.flows_path.empty()) {
        throw InputError("the site file names no flow record, so its range is not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    needs::Needs n = needs::of(f.site.fish);
    constexpr std::array<double, 9> shares{0.95, 0.90, 0.80, 0.70, 0.50, 0.30, 0.20, 0.10, 0.05};
    text::Table t(
        {"flow", "river m3/s", "pass m3/s", "largest step", "shallowest", "W/m3", "within"});
    json::Value list = json::Value::array();
    int outside = 0;
    for (double share : shares) {
        double q = record.exceeded(share);
        profile::Profile pr = profile::at(f.site, p, q);
        bool within = !pr.dry && !pr.drowned && pr.most_drop() <= n.drop + 1e-3 &&
                      pr.least_depth() >= n.depth - 1e-3 && pr.most_dissipation() <= n.dissipation;
        outside += within ? 0 : 1;
        std::string name = "Q" + text::fixed(100 * share, 0);
        std::string state = pr.dry ? "dry" : pr.drowned ? "drowned" : within ? "yes" : "no";
        t.row({name, text::fixed(q, 3), text::fixed(pr.flow, 3), text::fixed(pr.most_drop(), 3),
               text::fixed(pr.least_depth(), 3), text::fixed(pr.most_dissipation(), 0), state});
        json::Value v = json::Value::object();
        v.put("exceeded", name)
            .put("river_m3_per_s", q)
            .put("pass_m3_per_s", pr.flow)
            .put("most_drop_m", pr.most_drop())
            .put("least_depth_m", pr.least_depth())
            .put("most_dissipation_w_per_m3", pr.most_dissipation())
            .put("within_needs", within);
        list.add(v);
    }
    if (as_csv) {
        io.out << t.csv();
        return outside ? findings : ok;
    }
    if (as_json) {
        json::Value v = document("profile-range");
        v.put("site", f.site.name).put("flows", list);
        io.out << v.str();
        return outside ? findings : ok;
    }
    io.out << f.site.name << ", across the river's flows\n\n" << t.str();
    return outside ? findings : ok;
}

}  // namespace

int profile_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto flow = args.quantity("flow", Kind::flow);
    auto exceeded = args.number("exceeded");
    auto svg_path = args.option("svg");
    bool range = args.flag("range");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    if (flow && exceeded) {
        throw UsageError("give --flow or --exceeded, not both");
    }
    if (range) {
        if (flow || exceeded || svg_path) {
            throw UsageError("--range takes no --flow, --exceeded or --svg");
        }
        return profile_range(site::load(words[0]), as_json, as_csv, io);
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
        facts(io.out, {
                          {"channel", m(p.length()) + " at " + hydraulics::show_slope(p.slope())},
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
    auto svg_path = args.option("svg");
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
    if (svg_path) {
        // for each fish, the share of its days the pass works and draws it, side by side
        svg::Chart chart;
        chart.title = "Each fish's days at " + f.site.name;
        chart.y_label = "share of its days %";
        chart.y_min = 0;
        chart.y_max = 100;
        svg::Series works{"works", {}, {}, svg::colour(0), false, true};
        svg::Series found{"draws it in", {}, {}, svg::colour(1), false, true};
        for (std::size_t i = 0; i < seasons.size(); ++i) {
            chart.x_names.emplace_back(seasons[i].fish->key);
            works.x.push_back(static_cast<double>(i + 1));
            works.y.push_back(100 * seasons[i].share_working());
            found.x.push_back(static_cast<double>(i + 1));
            found.y.push_back(100 * seasons[i].share_found());
        }
        chart.series.push_back(works);
        chart.series.push_back(found);
        chart.levels.push_back({100 * target, "target"});
        save(*svg_path, chart.str());
    }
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

int attraction_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double share = percent(args, "share", 0.05);
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    if (f.site.flows_path.empty()) {
        throw InputError("the site file names no flow record, so the river's flows are not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    flows::Record season = record.months(species::months_of(f.site.fish));
    if (svg_path) {
        // the pass's share of the river from the season's least flow to its most
        svg::Chart chart;
        chart.title = "The pass's share of the river, " + f.site.name;
        chart.x_label = "river flow m3/s";
        chart.y_label = "share through the pass %";
        chart.y_min = 0;
        svg::Series line{"through the pass", {}, {}, svg::colour(0), false, false};
        double from = season.least();
        double to = season.exceeded(0.05);
        for (int i = 0; i <= 40; ++i) {
            double q = from * std::pow(to / from, i / 40.0);
            line.x.push_back(q);
            line.y.push_back(100 * profile::at(f.site, p, q).flow / q);
        }
        chart.series.push_back(line);
        chart.levels.push_back({100 * share, "wanted"});
        save(*svg_path, chart.str());
    }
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
    bool as_csv = args.flag("csv");
    cost::Rates rates;
    rates.concrete = args.number("concrete").value_or(rates.concrete);
    rates.dig = args.number("dig").value_or(rates.dig);
    rates.shutters = args.number("shutters").value_or(rates.shutters);
    rates.stone = args.number("stone").value_or(rates.stone);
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
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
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
    for (const assess::Month& x : assess::by_month(f.site, p, record, water)) {
        std::string running;
        for (const species::Species* s : x.running) {
            running += (running.empty() ? "" : ",") + std::string(s->key);
        }
        t.row({names[static_cast<std::size_t>(x.month - 1)], running.empty() ? "-" : running,
               text::fixed(x.median, 3), text::fixed(x.pass_flow, 3), text::fixed(x.water, 1),
               x.share ? text::fixed(100 * *x.share, 0) + "%" : "-"});
        json::Value v = json::Value::object();
        v.put("month", x.month)
            .put("median_flow_m3_per_s", x.median)
            .put("pass_flow_m3_per_s", x.pass_flow)
            .put("water_c", x.water);
        if (x.share) {
            v.put("share_working", *x.share);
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

namespace bw::cli {
namespace {

// the mean over the fish of the share of their days a pass works
double mean_working(const site::Site& s, const pass::Pass& p, const flows::Record& r,
                    const temperature::Record& water) {
    auto seasons = assess::season(s, p, r, 0.05, water);
    double sum = 0;
    for (const assess::Season& x : seasons) {
        sum += x.share_working();
    }
    return sum / static_cast<double>(seasons.size());
}

}  // namespace

int sensitivity_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double by = percent(args, "by", 0.10);
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    if (!(by > 0)) {
        throw UsageError("--by is a percentage more than 0");
    }
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    if (f.site.flows_path.empty()) {
        throw InputError("the site file names no flow record, so its days are not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    temperature::Record water = site_water(f);
    double base = mean_working(f.site, p, record, water);
    // each input a site file gives on a guess, taken down and up by the share
    struct Trial {
        std::string name;
        double down;
        double up;
    };
    std::vector<Trial> trials;
    auto both = [&](const std::string& name, auto&& with) {
        trials.push_back({name, with(1 - by), with(1 + by)});
    };
    both("weir coefficient", [&](double k) {
        site::Site s = f.site;
        s.weir.coefficient *= k;
        return mean_working(s, p, record, water);
    });
    both("tailwater rating", [&](double k) {
        site::Site s = f.site;
        s.tail.a *= k;
        return mean_working(s, p, record, water);
    });
    both("river flows", [&](double k) { return mean_working(f.site, p, record.scaled(k), water); });
    both("pass coefficient", [&](double k) {
        pass::Pass q = p;
        q.coefficient = std::min(1.0, q.coefficient * k);
        return mean_working(f.site, q, record, water);
    });
    both("water temperature", [&](double k) {
        site::Site s = f.site;
        s.temperature = std::clamp(s.temperature * k, 0.0, 30.0);
        return mean_working(s, p, record, temperature::Record());
    });
    text::Table t({"input", "down", "up", "swing"});
    json::Value list = json::Value::array();
    for (const Trial& x : trials) {
        t.row({x.name, text::fixed(100 * x.down, 1) + "%", text::fixed(100 * x.up, 1) + "%",
               text::fixed(100 * std::abs(x.up - x.down), 1)});
        json::Value v = json::Value::object();
        v.put("input", x.name).put("down", x.down).put("up", x.up);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("sensitivity");
        v.put("site", f.site.name).put("by", by).put("base", base).put("inputs", list);
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"site", f.site.name},
                      {"works",
                       text::fixed(100 * base, 1) + "% of the fish's days, the mean over its fish"},
                      {"each input", "taken down and up by " + text::fixed(100 * by, 0) + "%"},
                  });
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli
