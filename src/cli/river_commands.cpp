#include <algorithm>
#include <cmath>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/temperature.hpp"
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

int site_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto svg_path = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    const site::Site& s = f.site;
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

namespace bw::cli {

int spates_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    double rise = args.number("rise").value_or(2);
    auto fish = optional_fish(args);
    std::vector<std::string> words = args.finish(1, 1, "the flow record");
    if (!(rise > 1 && rise < 100)) {
        throw UsageError("--rise is the factor a spate rises by, more than 1");
    }
    flows::Record r = flows::load(words[0]);
    unsigned mask = fish ? species::months_of(*fish) : 0xFFFu;
    std::vector<flows::Spate> kept;
    for (const flows::Spate& s : flows::spates(r, rise)) {
        if ((mask >> (s.start.month - 1)) & 1u) {
            kept.push_back(s);
        }
    }
    text::Table t({"rose", "peak", "fell", "days", "from m3/s", "to m3/s"});
    json::Value list = json::Value::array();
    std::array<int, 12> by_month{};
    for (const flows::Spate& s : kept) {
        t.row({s.start.str(), s.peak.str(), s.end.str(), std::to_string(s.days()),
               text::fixed(s.base, 2), text::fixed(s.most, 2)});
        ++by_month[static_cast<std::size_t>(s.start.month - 1)];
        json::Value v = json::Value::object();
        v.put("start", s.start.str())
            .put("peak", s.peak.str())
            .put("end", s.end.str())
            .put("days", static_cast<int>(s.days()))
            .put("base_m3_per_s", s.base)
            .put("peak_m3_per_s", s.most);
        list.add(v);
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    double years = static_cast<double>(r.span()) / 365.25;
    if (as_json) {
        json::Value v = document("spates");
        v.put("record", r.name())
            .put("rise", rise)
            .put("season", species::months(mask))
            .put("spates_a_year", static_cast<double>(kept.size()) / years)
            .put("spates", list);
        io.out << v.str();
        return ok;
    }
    std::string months;
    for (std::size_t m = 0; m < 12; ++m) {
        if (by_month[m]) {
            months += (months.empty() ? "" : ", ") + std::string(month_names[m]) + " " +
                      std::to_string(by_month[m]);
        }
    }
    facts(io.out, {
                      {"record", r.name()},
                      {"season", species::months(mask)},
                      {"spates", std::to_string(kept.size()) + ", " +
                                     text::fixed(static_cast<double>(kept.size()) / years, 1) +
                                     " a year, rising " + text::fixed(rise, 1) + " times or more"},
                      {"by month", months.empty() ? "-" : months},
                  });
    if (!kept.empty()) {
        io.out << "\n" << t.str();
    }
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int lowflow_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto days = args.whole("days", 1, 365).value_or(7);
    std::vector<std::string> words = args.finish(1, 1, "the flow record");
    flows::Record r = flows::load(words[0]);
    auto minima = flows::annual_minima(r, days);
    double bfi = flows::base_flow_index(r);
    double sum = 0;
    for (const auto& m : minima) {
        sum += m.second;
    }
    double mean = minima.empty() ? 0 : sum / static_cast<double>(minima.size());
    std::string spell = std::to_string(days) + "-day";
    if (as_json) {
        json::Value v = document("lowflow");
        json::Value list = json::Value::array();
        for (const auto& [year, q] : minima) {
            json::Value y = json::Value::object();
            y.put("year", year).put("least_mean_m3_per_s", q);
            list.add(y);
        }
        v.put("record", r.name())
            .put("days", days)
            .put("q95_m3_per_s", r.exceeded(0.95))
            .put("q99_m3_per_s", r.exceeded(0.99))
            .put("mean_annual_minimum_m3_per_s", mean)
            .put("base_flow_index", bfi)
            .put("years", list);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"record", r.name()},
              {"Q95", units::show(r.exceeded(0.95), units::Kind::flow)},
              {"Q99", units::show(r.exceeded(0.99), units::Kind::flow)},
              {"mean " + spell + " least", units::show(mean, units::Kind::flow)},
              {"base flow index", text::fixed(bfi, 2) + ", the share of the flow from the ground"},
          });
    text::Table t({"year", "least " + spell + " mean m3/s"});
    for (const auto& [year, q] : minima) {
        t.row({std::to_string(year), text::fixed(q, 3)});
    }
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int water_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto fish = fish_option(args, "salmon,brown-trout,grayling,chub,dace");
    std::vector<std::string> words = args.finish(1, 1, "the temperature record");
    temperature::Record r = temperature::load(words[0]);
    auto year = r.range(0xFFFu, 10);
    text::Table months({"month", "mean C"});
    json::Value monthly = json::Value::array();
    for (int m = 1; m <= 12; ++m) {
        double mean = r.monthly_mean(m, std::nan(""));
        months.row({month_names[static_cast<std::size_t>(m - 1)],
                    std::isnan(mean) ? "" : text::fixed(mean, 1)});
        monthly.add(mean);
    }
    text::Table t({"fish", "runs", "coldest C", "burst then m/s", "at 15 C m/s"});
    json::Value list = json::Value::array();
    for (const species::Species* f : fish) {
        double coldest = r.range(f->months, 10).first;
        double cold = swim::burst_speed(*f, coldest);
        double warm = swim::burst_speed(*f, 15);
        t.row({std::string(f->key), species::months(f->months), text::fixed(coldest, 1),
               text::fixed(cold, 2), text::fixed(warm, 2)});
        json::Value v = json::Value::object();
        v.put("fish", std::string(f->key))
            .put("coldest_c", coldest)
            .put("burst_then_m_per_s", cold)
            .put("burst_at_15_c_m_per_s", warm);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("water");
        v.put("days", static_cast<int>(r.size()))
            .put("first", r.first().str())
            .put("last", r.last().str())
            .put("coldest_c", year.first)
            .put("warmest_c", year.second)
            .put("monthly_mean_c", monthly)
            .put("fish", list);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"days", std::to_string(r.size()) + ", " + r.first().str() + " to " + r.last().str()},
              {"coldest", text::fixed(year.first, 1) + " C"},
              {"warmest", text::fixed(year.second, 1) + " C"},
          });
    io.out << "\n" << months.str() << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli
