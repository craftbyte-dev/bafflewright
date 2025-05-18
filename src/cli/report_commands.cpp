#include <algorithm>
#include <optional>
#include <string>

#include "bafflewright/assess.hpp"
#include "bafflewright/check.hpp"
#include "bafflewright/cost.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "commands.hpp"

namespace bw::cli {

int check_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool list_rules = args.flag("rules");
    std::vector<std::string> words = args.finish(list_rules ? 0 : 1, 1, "the site file");
    if (list_rules) {
        text::Table t({"rule", "says"});
        json::Value list = json::Value::array();
        for (const check::Rule& r : check::rules()) {
            t.row({std::string(r.name), std::string(r.says)});
            json::Value v = json::Value::object();
            v.put("rule", std::string(r.name)).put("says", std::string(r.says));
            list.add(v);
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
    if (f.site.flows_path.empty()) {
        throw InputError("a report needs the site file to name a flow record");
    }
    flows::Record record = flows::load(f.site.flows_path);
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
