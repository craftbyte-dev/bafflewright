#include <algorithm>
#include <cmath>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

using units::Kind;

constexpr std::array<double, 9> quoted{0.05, 0.10, 0.20, 0.30, 0.50, 0.70, 0.80, 0.90, 0.95};

constexpr std::array<const char*, 12> month_names{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

std::string q_name(double share) {
    return "Q" + text::fixed(100 * share, 0);
}

}  // namespace

int flows_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto fish = optional_fish(args);
    auto svg_path = args.option("svg");
    double scale = args.number("scale").value_or(1);
    double low_scale = args.number("low-flows").value_or(1);
    std::vector<std::string> words = args.finish(1, 1, "the flow record");
    if (as_json && as_csv) {
        throw UsageError("give --json or --csv, not both");
    }
    if (!(scale > 0 && scale < 10) || !(low_scale > 0 && low_scale < 10)) {
        throw UsageError("--scale and --low-flows are factors from more than 0 to under 10");
    }
    flows::Record all = flows::load(words[0]).scaled(scale, low_scale);
    flows::Record r = all;
    std::string season = "all year";
    if (fish) {
        unsigned mask = species::months_of(*fish);
        season = species::months(mask);
        r = all.months(mask);
    }
    if (svg_path) {
        svg::Chart chart;
        chart.title = "Flow duration, " + r.name() + (fish ? ", " + season : "");
        chart.x_label = "share of the days the flow is exceeded on, %";
        chart.y_label = "flow m3/s";
        chart.x_min = 0;
        chart.x_max = 100;
        chart.y_min = 0;
        svg::Series curve{"flow", {}, {}, svg::colour(0), false, false};
        for (const auto& [share, q] : flows::duration_curve(r, 101)) {
            curve.x.push_back(100 * share);
            curve.y.push_back(q);
        }
        chart.series.push_back(curve);
        chart.levels.push_back({r.mean(), "mean " + text::fixed(r.mean(), 2) + " m3/s"});
        chart.levels.push_back({r.exceeded(0.95), "Q95"});
        chart.levels.push_back({r.exceeded(0.10), "Q10"});
        save(*svg_path, chart.str());
    }
    if (as_csv) {
        text::Table t({"exceeded share", "flow m3/s"});
        for (const auto& [share, q] : flows::duration_curve(r, 21)) {
            t.row({text::fixed(share, 2), text::fixed(q, 3)});
        }
        io.out << t.csv();
        return ok;
    }
    auto months = all.monthly_means();
    if (as_json) {
        json::Value v = document("flows");
        json::Value qs = json::Value::object();
        for (double s : quoted) {
            qs.put(q_name(s) + "_m3_per_s", r.exceeded(s));
        }
        json::Value monthly = json::Value::array();
        for (double m : months) {
            monthly.add(m);
        }
        v.put("record", r.name())
            .put("days", static_cast<int>(r.size()))
            .put("first", all.days().front().date.str())
            .put("last", all.days().back().date.str())
            .put("missing_days", static_cast<int>(all.span() - static_cast<long>(all.size())))
            .put("season", season)
            .put("mean_m3_per_s", r.mean())
            .put("least_m3_per_s", r.least())
            .put("most_m3_per_s", r.most())
            .put("exceeded", qs)
            .put("monthly_mean_m3_per_s", monthly);
        io.out << v.str();
        return ok;
    }
    long missing = all.span() - static_cast<long>(all.size());
    facts(io.out, {
                      {"record", r.name()},
                      {"days", std::to_string(all.size()) + ", " + all.days().front().date.str() +
                                   " to " + all.days().back().date.str() +
                                   (missing ? ", " + std::to_string(missing) + " missing" : "")},
                      {"season", season + (fish ? ", " + std::to_string(r.size()) + " days" : "")},
                      {"mean", units::show(r.mean(), Kind::flow)},
                      {"least", units::show(r.least(), Kind::flow)},
                      {"most", units::show(r.most(), Kind::flow)},
                  });
    text::Table t({"exceeded", "flow m3/s", "of the mean"});
    for (double s : quoted) {
        double q = r.exceeded(s);
        t.row({q_name(s), text::fixed(q, 3), text::fixed(100 * q / r.mean(), 0) + "%"});
    }
    io.out << "\n" << t.str() << "\n";
    text::Table m({"month", "mean m3/s"});
    for (std::size_t i = 0; i < 12; ++i) {
        m.row({month_names[i], std::isnan(months[i]) ? "" : text::fixed(months[i], 3)});
    }
    io.out << m.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int rating_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto datum = args.quantity("datum", units::Kind::length);
    auto at = args.option("at");
    auto svg_path = args.option("svg");
    bool residuals = args.flag("residuals");
    std::vector<std::string> words = args.finish(1, 1, "the gaugings");
    std::vector<double> flows_at;
    for (const std::string& w : text::split(at.value_or("0.5,1,2,5,10,20"), ',')) {
        try {
            double q = units::parse(w, units::Kind::flow);
            if (!(q > 0)) {
                throw InputError("a flow to rate is more than nothing");
            }
            flows_at.push_back(q);
        } catch (const InputError& e) {
            throw UsageError("--at: " + e.detail());
        }
    }
    std::vector<rating::Gauging> gaugings = rating::load(words[0]);
    rating::Fit f = rating::fit(gaugings, datum);
    if (residuals) {
        // each gauging beside the flow the rating gives at its level, and how far apart
        text::Table t({"level m", "gauged m3/s", "rated m3/s", "departure"});
        json::Value list = json::Value::array();
        double worst = 0;
        for (const rating::Gauging& g : gaugings) {
            double rated = f.rating.flow(g.level);
            double off = (g.flow - rated) / rated;
            worst = std::max(worst, std::abs(off));
            t.row({text::fixed(g.level, 3), text::fixed(g.flow, 3), text::fixed(rated, 3),
                   (off >= 0 ? "+" : "") + text::fixed(100 * off, 1) + "%"});
            json::Value v = json::Value::object();
            v.put("level_m", g.level).put("gauged_m3_per_s", g.flow).put("rated_m3_per_s", rated);
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("rating-residuals");
            v.put("worst_departure", worst).put("gaugings", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str() << "\nThe worst gauging lies " << text::fixed(100 * worst, 1)
               << "% from the rating.\n";
        return ok;
    }
    if (svg_path) {
        svg::Chart chart;
        chart.title = "Rating fitted to " + std::to_string(gaugings.size()) + " gaugings";
        chart.x_label = "flow m3/s";
        chart.y_label = "level m";
        svg::Series measured{"gaugings", {}, {}, svg::colour(1), true, false};
        double most = 0;
        for (const rating::Gauging& g : gaugings) {
            measured.x.push_back(g.flow);
            measured.y.push_back(g.level);
            most = std::max(most, g.flow);
        }
        svg::Series curve{"rating", {}, {}, svg::colour(0), false, false};
        for (int i = 0; i <= 50; ++i) {
            double q = 1.1 * most * i / 50;
            curve.x.push_back(q);
            curve.y.push_back(f.rating.level(q));
        }
        chart.series.push_back(curve);
        chart.series.push_back(measured);
        save(*svg_path, chart.str());
    }
    text::Table t({"flow m3/s", "level m"});
    json::Value levels = json::Value::array();
    for (double q : flows_at) {
        double h = f.rating.level(q);
        t.row({text::fixed(q, 3), text::fixed(h, 3)});
        json::Value r = json::Value::object();
        r.put("flow_m3_per_s", q).put("level_m", h);
        levels.add(r);
    }
    if (as_json) {
        json::Value v = document("rating");
        v.put("gaugings", static_cast<int>(f.gaugings))
            .put("datum_m", f.rating.datum)
            .put("a", f.rating.a)
            .put("b", f.rating.b)
            .put("scatter", f.scatter)
            .put("datum_fitted", !datum.has_value())
            .put("levels", levels);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"gaugings", std::to_string(f.gaugings)},
              {"rating", "Q = " + text::fixed(f.rating.a, 3) + " (h - " +
                             text::fixed(f.rating.datum, 3) + ")^" + text::fixed(f.rating.b, 3)},
              {"datum",
               text::fixed(f.rating.datum, 3) + " m" + (datum ? ", as given" : ", the best fit")},
              {"scatter", text::fixed(100 * f.scatter, 1) + "% of the flow"},
          });
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

namespace {

// the levels either side of the weir drawn over the flows from the least to the most given, a
// little wider either way, with the crest across them
std::string levels_svg(const site::Site& s, double least, double most) {
    double from = std::min(least, most) * 0.8;
    double to = std::max(least, most) * 1.25;
    svg::Chart chart;
    chart.title = "Levels at " + s.name;
    chart.x_label = "river flow m3/s";
    chart.y_label = "level m";
    svg::Series above{"above the weir", {}, {}, svg::colour(0), false, false};
    svg::Series below{"below the weir", {}, {}, svg::colour(1), false, false};
    for (int i = 0; i <= 60; ++i) {
        double q = from * std::pow(to / from, i / 60.0);
        above.x.push_back(q);
        above.y.push_back(s.headwater(q));
        below.x.push_back(q);
        below.y.push_back(s.tailwater(q));
    }
    chart.series.push_back(above);
    chart.series.push_back(below);
    chart.levels.push_back({s.weir.crest, "crest"});
    return chart.str();
}

}  // namespace

namespace {

// a site file with every key, each explained, to copy and fill in
constexpr const char* site_template =
    "# A site file for bafflewright: the weir, the river at it and the pass beside it.\n"
    "# Levels are metres above one datum; a quantity may be written with its unit, as 18 m.\n"
    "\n"
    "[site]\n"
    "name = the weir\n"
    "# the record of the river's daily flows, a date and a flow column, found beside this file\n"
    "flows = flows.csv\n"
    "# the record of the water's daily temperatures, if there is one\n"
    "# temperatures = temperatures.csv\n"
    "# the weir: its crest, its width and Poleni's discharge coefficient\n"
    "crest = 12.90\n"
    "weir_width = 18 m\n"
    "weir_coefficient = 0.62\n"
    "# the water below the weir rises as Q = tail_a (h - tail_datum)^tail_b; bafflewright\n"
    "# rating fits these to gaugings\n"
    "tail_datum = 10.10\n"
    "tail_a = 6.5\n"
    "tail_b = 1.6\n"
    "# the fish the pass is for, by the keys bafflewright species lists\n"
    "fish = salmon, sea-trout, brown-trout\n"
    "# the water's temperature the fish are judged at when there is no record\n"
    "temperature = 10\n"
    "\n"
    "# The pass: bafflewright vslot, weirs or denil --site write one of these to paste in.\n"
    "[pass]\n"
    "# vertical-slot, pool-weir, bypass or denil\n"
    "type = vertical-slot\n"
    "slots = 20\n"
    "slot = 0.30\n"
    "pool_length = 3.00\n"
    "pool_width = 2.40\n"
    "# a pool and weir pass's pools lie this far under the crests: pool_depth = 1.0\n"
    "# a bypass gives bed, sides, slope and stones; a Denil slope, opening and flights\n"
    "# the water an attraction channel lets out beside the entrance, if there is one\n"
    "# attraction = 0.2 m3/s\n"
    "exit_floor = 12.495\n"
    "entrance_floor = 10.033\n";

}  // namespace

namespace {

// the site file's rating of the water below the weir against gaugings: the level it gives at
// each gauged flow beside the level gauged
int against_gaugings(const site::Site& s, const std::vector<rating::Gauging>& gaugings,
                     bool as_json, bool as_csv, Streams& io) {
    text::Table t({"flow m3/s", "gauged m", "rated m", "off m"});
    json::Value list = json::Value::array();
    double worst = 0;
    for (const rating::Gauging& g : gaugings) {
        double rated = s.tailwater(g.flow);
        double off = rated - g.level;
        worst = std::max(worst, std::abs(off));
        t.row({text::fixed(g.flow, 3), text::fixed(g.level, 3), text::fixed(rated, 3),
               (off >= 0 ? "+" : "") + text::fixed(off, 3)});
        json::Value v = json::Value::object();
        v.put("flow_m3_per_s", g.flow).put("gauged_m", g.level).put("rated_m", rated);
        list.add(v);
    }
    // a rating off by more than a step between pools would set a pass's entrance wrong
    bool off = worst > 0.05;
    if (as_csv) {
        io.out << t.csv();
        return off ? findings : ok;
    }
    if (as_json) {
        json::Value v = document("site-rating");
        v.put("worst_m", worst).put("gaugings", list);
        io.out << v.str();
        return off ? findings : ok;
    }
    io.out << t.str() << "\nThe rating lies within " << text::fixed(100 * worst, 1)
           << " cm of every gauging" << (off ? ": refit it with bafflewright rating.\n" : ".\n");
    return off ? findings : ok;
}

}  // namespace

int site_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto svg_path = args.option("svg");
    bool template_only = args.flag("template");
    auto gaugings_path = args.option("gaugings");
    std::vector<std::string> words = args.finish(template_only ? 0 : 1, 1, "the site file");
    if (template_only) {
        if (!words.empty()) {
            throw UsageError("--template takes no site file");
        }
        io.out << site_template;
        return ok;
    }
    site::File f = site::load(words[0]);
    const site::Site& s = f.site;
    if (gaugings_path) {
        return against_gaugings(s, rating::load(*gaugings_path), as_json, as_csv, io);
    }
    // the flows the levels are given at: the record's, or a spread of the river's when none
    std::vector<std::pair<std::string, double>> at;
    if (!s.flows_path.empty()) {
        flows::Record r = flows::load(s.flows_path);
        for (double share : quoted) {
            at.emplace_back(q_name(share), r.exceeded(share));
        }
    } else {
        for (double q : {0.5, 1.0, 2.0, 5.0, 10.0, 20.0}) {
            at.emplace_back("", q);
        }
    }
    text::Table t({"flow", "m3/s", "above m", "below m", "head m"});
    json::Value rows = json::Value::array();
    for (const auto& [label, q] : at) {
        t.row({label, text::fixed(q, 3), text::fixed(s.headwater(q), 3),
               text::fixed(s.tailwater(q), 3), text::fixed(s.head(q), 3)});
        json::Value r = json::Value::object();
        if (!label.empty()) {
            r.put("exceeded", label);
        }
        r.put("flow_m3_per_s", q)
            .put("headwater_m", s.headwater(q))
            .put("tailwater_m", s.tailwater(q))
            .put("head_m", s.head(q));
        rows.add(r);
    }
    std::string fish;
    json::Value fish_list = json::Value::array();
    for (const species::Species* sp : s.fish) {
        fish += (fish.empty() ? "" : ", ") + std::string(sp->key);
        fish_list.add(std::string(sp->key));
    }
    if (svg_path) {
        save(*svg_path, levels_svg(s, at.front().second, at.back().second));
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("site");
        v.put("name", s.name)
            .put("crest_m", s.weir.crest)
            .put("weir_width_m", s.weir.width)
            .put("fish", fish_list)
            .put("temperature_c", s.temperature)
            .put("levels", rows);
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"site", s.name},
                      {"weir", "crest " + text::fixed(s.weir.crest, 2) + " m, " +
                                   units::show(s.weir.width, units::Kind::length) + " wide"},
                      {"below", "Q = " + text::fixed(s.tail.a, 3) + " (h - " +
                                    text::fixed(s.tail.datum, 3) + ")^" + text::fixed(s.tail.b, 3)},
                      {"fish", fish},
                      {"water", text::fixed(s.temperature, 1) + " C"},
                  });
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli
