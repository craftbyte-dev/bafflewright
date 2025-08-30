#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>

#include "bafflewright/assess.hpp"
#include "bafflewright/check.hpp"
#include "bafflewright/cost.hpp"
#include "bafflewright/denil.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "commands.hpp"

namespace bw::cli {

namespace {

// several sites' passes checked, each with the rules it breaks
int check_register(const std::vector<std::string>& paths, bool as_json, bool as_csv, Streams& io) {
    text::Table t({"site", "pass", "rules kept", "broken"});
    json::Value list = json::Value::array();
    int breaking = 0;
    for (const std::string& path : paths) {
        site::File f = site::load(path);
        pass::Pass p = pass::of(f);
        std::optional<flows::Record> record;
        if (!f.site.flows_path.empty()) {
            record = flows::load(f.site.flows_path);
        }
        auto found = check::run(f.site, p, record);
        std::string broken;
        json::Value rules = json::Value::array();
        for (const check::Finding& x : found) {
            broken += (broken.empty() ? "" : ", ") + std::string(x.rule);
            rules.add(std::string(x.rule));
        }
        breaking += found.empty() ? 0 : 1;
        t.row({f.site.name, pass::type_name(p.type),
               std::to_string(check::rules().size() - found.size()) + " of " +
                   std::to_string(check::rules().size()),
               broken.empty() ? "-" : broken});
        json::Value v = json::Value::object();
        v.put("site", f.site.name).put("pass", pass::type_name(p.type)).put("broken", rules);
        list.add(v);
    }
    if (as_csv) {
        io.out << t.csv();
    } else if (as_json) {
        json::Value v = document("check-register");
        v.put("sites", list);
        io.out << v.str();
    } else {
        io.out << t.str();
    }
    return breaking ? findings : ok;
}

}  // namespace

int check_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    bool list_rules = args.flag("rules");
    std::vector<std::string> words = args.finish(list_rules ? 0 : 1, 12, "the site file");
    if (words.size() > 1) {
        if (list_rules) {
            throw UsageError("--rules takes no site file");
        }
        return check_register(words, as_json, as_csv, io);
    }
    if (list_rules) {
        text::Table t({"rule", "says"});
        json::Value list = json::Value::array();
        for (const check::Rule& r : check::rules()) {
            t.row({std::string(r.name), std::string(r.says)});
            json::Value v = json::Value::object();
            v.put("rule", std::string(r.name)).put("says", std::string(r.says));
            list.add(v);
        }
        if (as_csv) {
            io.out << t.csv();
            return ok;
        }
        if (as_json) {
            json::Value v = document("rules");
            v.put("rules", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    std::optional<flows::Record> record;
    if (!f.site.flows_path.empty()) {
        record = flows::load(f.site.flows_path);
    }
    auto found = check::run(f.site, p, record);
    if (as_csv) {
        // every rule and whether the pass keeps it, for a register of a river's passes
        text::Table t({"rule", "kept", "finding"});
        for (const check::Rule& r : check::rules()) {
            std::string finding;
            for (const check::Finding& x : found) {
                if (x.rule == r.name) {
                    finding = x.message;
                }
            }
            t.row({std::string(r.name), finding.empty() ? "yes" : "no", finding});
        }
        io.out << t.csv();
        return found.empty() ? ok : findings;
    }
    if (as_json) {
        json::Value v = document("check");
        json::Value list = json::Value::array();
        for (const check::Finding& x : found) {
            json::Value r = json::Value::object();
            r.put("rule", std::string(x.rule)).put("message", x.message);
            list.add(r);
        }
        v.put("site", f.site.name)
            .put("rules", static_cast<int>(check::rules().size()))
            .put("flows_checked", record.has_value())
            .put("findings", list);
        io.out << v.str();
        return found.empty() ? ok : findings;
    }
    if (found.empty()) {
        io.out << f.site.name << ": the pass keeps all " << check::rules().size() << " rules"
               << (record ? "" : ", those needing flows passed over for want of a record") << ".\n";
        return ok;
    }
    text::Table t({"rule", "finding"});
    for (const check::Finding& x : found) {
        t.row({std::string(x.rule), x.message});
    }
    io.out << f.site.name << ": " << found.size() << (found.size() == 1 ? " finding" : " findings")
           << "\n\n"
           << t.str();
    return findings;
}

}  // namespace bw::cli

namespace bw::cli {
namespace {

// a kind of pass sized for a site, and how it would do there
struct Option {
    std::string name;
    pass::Pass pass;
    double works;
    double found;
    std::size_t broken;
    double cost;
};

// a vertical slot pass, a pool and weir pass and, where every fish swims its water, a Denil
// channel, each sized for a site's weir and fish and judged over its record
std::vector<Option> kinds_for(const site::File& f) {
    flows::Record record = site_record(f);
    design::Range r = design::operating_range(f.site, record, species::months_of(f.site.fish));
    needs::Needs n = needs::of(f.site.fish);
    double headwater = f.site.headwater(r.head_most_at);
    std::vector<std::pair<std::string, pass::Pass>> passes{
        {"vertical slot", design::as_pass(design::vertical_slot(n, r.head_most, headwater))},
        {"pool and weir", design::as_pass(design::pool_weir(n, r.head_most, headwater))},
    };
    double opening = std::max(0.4, std::ceil(n.slot * 20) / 20 * 1.5);
    try {
        denil::Layout l =
            denil::lay_out({0.15, opening, opening}, r.head_most, f.site.fish, f.site.temperature);
        passes.emplace_back("Denil", design::as_pass(l, {0.15, opening, opening}, r.head_most,
                                                     headwater - opening));
    } catch (const InputError&) {
        // some fish does not get up its water at all
    }
    temperature::Record water = site_water(f);
    std::vector<Option> out;
    for (const auto& [name, p] : passes) {
        Option o{name, p, 0, 0, check::run(f.site, p, record).size(), 0};
        auto seasons = assess::season(f.site, p, record, 0.05, water);
        for (const assess::Season& s : seasons) {
            o.works += s.share_working() / static_cast<double>(seasons.size());
            o.found += s.share_found() / static_cast<double>(seasons.size());
        }
        double deepest = 0.5;
        for (const profile::Slot& s : profile::at(f.site, p, r.high_flow).slots) {
            deepest = std::max(deepest, s.depth);
        }
        o.cost = cost::price(cost::of(p, deepest), cost::Rates{}).total;
        out.push_back(o);
    }
    return out;
}

// a table as Markdown, numbers set to the right
std::string markdown(const std::vector<std::string>& heading,
                     const std::vector<std::vector<std::string>>& rows) {
    std::string out = "|";
    std::string rule = "|";
    for (const std::string& h : heading) {
        out += " " + h + " |";
        rule += " --- |";
    }
    out += "\n" + rule + "\n";
    for (const auto& row : rows) {
        out += "|";
        for (const std::string& cell : row) {
            out += " " + cell + " |";
        }
        out += "\n";
    }
    return out;
}

std::string metres(double v) {
    return text::fixed(v, 2) + " m";
}

}  // namespace

int report_command(Args& args, Streams& io) {
    auto out_path = args.option("out");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    flows::Record record = site_record(f);
    const site::Site& s = f.site;
    needs::Needs n = needs::of(s.fish);
    design::Range r = design::operating_range(s, record, species::months_of(s.fish));
    std::string md = "# " + s.name + "\n\n";
    md += "A " + std::string(pass::type_name(p.type)) + " pass of " + std::to_string(p.slots) +
          " slots and " + std::to_string(p.pools()) + " pools, " + metres(p.length()) +
          " long, beside a weir " + metres(s.weir.width) + " wide with its crest at " +
          text::fixed(s.weir.crest, 2) + " m.\n\n";

    md += "## The fish\n\n";
    std::vector<std::vector<std::string>> fish;
    for (const species::Species* f2 : s.fish) {
        fish.push_back({std::string(f2->name), species::months(f2->months), metres(f2->length),
                        metres(f2->drop),
                        text::fixed(swim::burst_speed(*f2, s.temperature), 2) + " m/s"});
    }
    md += markdown({"fish", "runs", "length", "step", "burst"}, fish) + "\n";
    md += "The pass must step no more than " + metres(n.drop) + " (" + n.drop_by +
          "), take in no more than " + text::fixed(n.dissipation, 0) + " W/m3 in a pool (" +
          n.dissipation_by + "), and have slots of " + metres(n.slot) + " and water " +
          metres(n.depth) + " deep at the least.\n\n";

    md += "## The river\n\n";
    md += "Over the months the fish run, the river is above " + text::fixed(r.low_flow, 3) +
          " m3/s on 95 per cent of the days and above " + text::fixed(r.high_flow, 3) +
          " m3/s on 10 per cent; between them the weir holds " + metres(r.head_least) + " to " +
          metres(r.head_most) + " of head.\n\n";

    md += "## The water through the pass\n\n";
    std::vector<std::vector<std::string>> levels;
    for (double share : {0.95, 0.50, 0.10}) {
        double q = record.months(r.months).exceeded(share);
        profile::Profile pr = profile::at(s, p, q);
        levels.push_back({"Q" + text::fixed(100 * share, 0), text::fixed(q, 3),
                          text::fixed(pr.flow, 3), metres(pr.most_drop()), metres(pr.least_depth()),
                          text::fixed(pr.most_dissipation(), 0)});
    }
    md += markdown({"flow", "river m3/s", "pass m3/s", "largest step", "shallowest", "W/m3"},
                   levels) +
          "\n";

    md += "## The season\n\n";
    std::vector<std::vector<std::string>> seasons;
    for (const assess::Season& x : assess::season(s, p, record, 0.05, site_water(f))) {
        seasons.push_back({std::string(x.fish->key), std::to_string(x.days),
                           text::fixed(100 * x.share_working(), 0) + "%",
                           text::fixed(100 * x.share_found(), 0) + "%"});
    }
    md += markdown({"fish", "days", "works", "found"}, seasons) + "\n";

    md += "## The year\n\n";
    constexpr std::array<const char*, 12> months{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    std::vector<std::vector<std::string>> year;
    for (const assess::Month& x : assess::by_month(s, p, record, site_water(f))) {
        year.push_back({months[static_cast<std::size_t>(x.month - 1)],
                        std::to_string(x.running.size()), text::fixed(x.median, 3),
                        text::fixed(x.pass_flow, 3),
                        x.share ? text::fixed(100 * *x.share, 0) + "%" : "-"});
    }
    md += markdown({"month", "fish running", "river m3/s", "pass m3/s", "works"}, year) + "\n";
    auto rises = flows::spates(record);
    auto minima = flows::annual_minima(record);
    double driest = minima.empty() ? record.least() : minima.front().second;
    for (const auto& y : minima) {
        driest = std::min(driest, y.second);
    }
    md += "The record holds " + std::to_string(rises.size()) +
          " spates, and its driest week ran at " + text::fixed(driest, 3) + " m3/s; " +
          text::fixed(100 * flows::base_flow_index(record), 0) +
          " per cent of the river's flow comes from the ground.\n\n";

    md += "## Checks\n\n";
    auto found = check::run(s, p, record);
    if (found.empty()) {
        md += "The pass keeps every rule.\n\n";
    } else {
        for (const check::Finding& x : found) {
            md += "- **" + std::string(x.rule) + "**: " + x.message + "\n";
        }
        md += "\n";
    }

    md += "## Other kinds of pass\n\n";
    std::vector<std::vector<std::string>> kinds;
    for (const Option& o : kinds_for(f)) {
        kinds.push_back({o.name, metres(o.pass.length()), text::fixed(100 * o.works, 0) + "%",
                         text::fixed(o.cost, 0)});
    }
    md += markdown({"pass", "length", "works", "cost"}, kinds) + "\n";

    md += "## Cost\n\n";
    double water = 0;
    for (const profile::Slot& sl : profile::at(s, p, r.high_flow).slots) {
        water = std::max(water, sl.depth);
    }
    cost::Price price = cost::price(cost::of(p, std::max(water, 0.5)), cost::Rates{});
    md += "About " + text::fixed(price.total, 0) + " with a contingency of 30 per cent, at the " +
          "program's standing rates.\n";

    if (out_path) {
        save(*out_path, md);
        io.out << "wrote " << *out_path << "\n";
        return ok;
    }
    io.out << md;
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int compare_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(2, 12, "two site files");
    svg::Chart chart;
    chart.title = "Passes side by side";
    chart.y_label = "share of their fish's days it works %";
    chart.y_min = 0;
    chart.y_max = 100;
    svg::Series bars{"works", {}, {}, svg::colour(0), false, true};
    text::Table t({"site", "pass", "length m", "climbs m", "Q50 m3/s", "pass m3/s", "works",
                   "rules broken", "cost"});
    json::Value list = json::Value::array();
    for (const std::string& path : words) {
        site::File f = site::load(path);
        pass::Pass p = pass::of(f);
        flows::Record record = site_record(f);
        double median = record.exceeded(0.5);
        profile::Profile pr = profile::at(f.site, p, median);
        // the mean over the fish of the share of their days the pass works
        double works = 0;
        auto seasons = assess::season(f.site, p, record, 0.05, site_water(f));
        for (const assess::Season& s : seasons) {
            works += s.share_working();
        }
        works /= static_cast<double>(seasons.size());
        std::size_t broken = check::run(f.site, p, record).size();
        double water = 0.5;
        for (const profile::Slot& sl : pr.slots) {
            water = std::max(water, sl.depth);
        }
        double price = cost::price(cost::of(p, water), cost::Rates{}).total;
        chart.x_names.push_back(f.site.name);
        bars.x.push_back(static_cast<double>(chart.x_names.size()));
        bars.y.push_back(100 * works);
        t.row({f.site.name, pass::type_name(p.type), text::fixed(p.length(), 1),
               text::fixed(p.climbs(), 2), text::fixed(median, 3), text::fixed(pr.flow, 3),
               text::fixed(100 * works, 0) + "%", std::to_string(broken), text::fixed(price, 0)});
        json::Value v = json::Value::object();
        v.put("site", f.site.name)
            .put("pass", pass::type_name(p.type))
            .put("length_m", p.length())
            .put("climbs_m", p.climbs())
            .put("median_flow_m3_per_s", median)
            .put("pass_flow_m3_per_s", pr.flow)
            .put("share_working", works)
            .put("rules_broken", static_cast<int>(broken))
            .put("cost", price);
        list.add(v);
    }
    if (svg_path) {
        chart.series.push_back(bars);
        save(*svg_path, chart.str());
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("compare");
        v.put("sites", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int choose_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    design::Range r = site_range(f, f.site.fish, 0.95, 0.10);
    std::vector<Option> options = kinds_for(f);
    text::Table t({"pass", "length m", "works", "found", "rules broken", "cost"});
    json::Value list = json::Value::array();
    for (const Option& o : options) {
        t.row({o.name, text::fixed(o.pass.length(), 1), text::fixed(100 * o.works, 0) + "%",
               text::fixed(100 * o.found, 0) + "%", std::to_string(o.broken),
               text::fixed(o.cost, 0)});
        json::Value v = json::Value::object();
        v.put("pass", o.name)
            .put("length_m", o.pass.length())
            .put("share_working", o.works)
            .put("share_found", o.found)
            .put("rules_broken", static_cast<int>(o.broken))
            .put("cost", o.cost);
        list.add(v);
    }
    if (svg_path) {
        // what each kind of pass would cost
        svg::Chart chart;
        chart.title = "Each kind of pass for " + f.site.name;
        chart.y_label = "cost, thousands";
        chart.y_min = 0;
        svg::Series bars{"cost", {}, {}, svg::colour(1), false, true};
        for (const Option& o : options) {
            chart.x_names.push_back(o.name);
            bars.x.push_back(static_cast<double>(chart.x_names.size()));
            bars.y.push_back(o.cost / 1000);
        }
        chart.series.push_back(bars);
        save(*svg_path, chart.str());
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("choose");
        v.put("site", f.site.name).put("head_m", r.head_most).put("passes", list);
        io.out << v.str();
        return ok;
    }
    io.out << f.site.name << ": each kind of pass sized for its fish over a head of "
           << text::fixed(r.head_most, 2) << " m\n\n"
           << t.str();
    return ok;
}

}  // namespace bw::cli
