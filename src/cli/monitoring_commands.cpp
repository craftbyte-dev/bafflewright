#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <string>

#include "bafflewright/counts.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/telemetry.hpp"
#include "bafflewright/temperature.hpp"
#include "bafflewright/text.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

// the fish a counter counted, in the order the program lists them
std::vector<const species::Species*> counted_fish(const std::vector<counts::Count>& counted) {
    std::vector<const species::Species*> out;
    for (const species::Species& s : species::all()) {
        if (std::any_of(counted.begin(), counted.end(),
                        [&](const counts::Count& c) { return c.fish == &s; })) {
            out.push_back(&s);
        }
    }
    return out;
}

// a date as day and month, the year being the run's
std::string day(const date::Date& d) {
    constexpr std::array<const char*, 12> months{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return std::to_string(d.day) + " " + months[static_cast<std::size_t>(d.month - 1)];
}

// each fish's going up against the bands of the river's flows
int flow_bands(const std::vector<counts::Count>& counted, std::vector<const species::Species*> fish,
               const flows::Record& record, bool as_json, bool as_csv, Streams& io) {
    if (fish.empty()) {
        fish = counted_fish(counted);
    }
    text::Table t({"fish", "band", "flow m3/s", "days", "fish up", "preference"});
    json::Value list = json::Value::array();
    for (const species::Species* f : fish) {
        auto bands = counts::by_flow(counted, *f, record);
        int days = 0;
        int up = 0;
        for (const counts::Band& b : bands) {
            days += b.days;
            up += b.fish;
        }
        json::Value fv = json::Value::array();
        for (const counts::Band& b : bands) {
            std::string name = "Q" + text::fixed(100 * b.from_share, 0) + " to Q" +
                               text::fixed(100 * b.to_share, 0);
            t.row({std::string(f->key), name,
                   text::fixed(b.to_flow, 2) + " to " + text::fixed(b.from_flow, 2),
                   std::to_string(b.days), std::to_string(b.fish),
                   text::fixed(b.preference(days, up), 2)});
            json::Value v = json::Value::object();
            v.put("band", name)
                .put("least_flow_m3_per_s", b.to_flow)
                .put("most_flow_m3_per_s", b.from_flow)
                .put("days", b.days)
                .put("fish_up", b.fish)
                .put("preference", b.preference(days, up));
            fv.add(v);
        }
        json::Value one = json::Value::object();
        one.put("fish", std::string(f->key)).put("bands", fv);
        list.add(one);
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("counts-by-flow");
        v.put("record", record.name()).put("fish", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

int survival_table(const std::vector<telemetry::Step>& steps, bool as_json, bool as_csv,
                   Streams& io) {
    text::Table t({"hours", "watched", "passed", "still below"});
    json::Value list = json::Value::array();
    for (const telemetry::Step& s : steps) {
        t.row({text::fixed(s.hours, 1), std::to_string(s.at_risk), std::to_string(s.passed),
               text::fixed(s.below, 3)});
        json::Value v = json::Value::object();
        v.put("hours", s.hours)
            .put("at_risk", s.at_risk)
            .put("passed", s.passed)
            .put("below", s.below);
        list.add(v);
    }
    auto median = telemetry::median_time(steps);
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("survival");
        if (median) {
            v.put("median_hours", *median);
        }
        v.put("steps", list);
        io.out << v.str();
        return ok;
    }
    io.out << "half through by " << (median ? text::fixed(*median, 1) + " h" : "never") << "\n\n"
           << t.str();
    return ok;
}

// each fish's going up on spates beside the share of the days that were
int spate_shares(const std::vector<counts::Count>& counted,
                 std::vector<const species::Species*> fish, const flows::Record& record,
                 bool as_json, Streams& io) {
    if (fish.empty()) {
        fish = counted_fish(counted);
    }
    text::Table t({"fish", "fish up", "on spates", "days", "spate days", "lift"});
    json::Value list = json::Value::array();
    for (const species::Species* f : fish) {
        counts::OnSpates s = counts::on_spates(counted, *f, record);
        t.row({std::string(f->key), std::to_string(s.fish),
               text::fixed(100.0 * s.fish_on_spates / s.fish, 0) + "%", std::to_string(s.days),
               text::fixed(100.0 * s.spate_days / s.days, 0) + "%", text::fixed(s.lift(), 2)});
        json::Value v = json::Value::object();
        v.put("fish", std::string(f->key))
            .put("fish_up", s.fish)
            .put("fish_on_spates", s.fish_on_spates)
            .put("days", s.days)
            .put("spate_days", s.spate_days)
            .put("lift", s.lift());
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("counts-on-spates");
        v.put("record", record.name()).put("fish", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

// each run as the share of it gone up by each day of its year
std::string runs_svg(const std::vector<counts::Count>& counted,
                     const std::vector<counts::Run>& runs) {
    svg::Chart chart;
    chart.title = "Runs through the counter";
    chart.x_label = "day of the year";
    chart.y_label = "share of the run gone up";
    chart.y_min = 0;
    chart.y_max = 1;
    std::size_t colour = 0;
    for (const counts::Run& r : runs) {
        svg::Series line{std::string(r.fish->key) + " " + std::to_string(r.year),
                         {},
                         {},
                         svg::colour(colour++),
                         false,
                         false};
        long start = date::Date{r.year, 1, 1}.serial();
        int so_far = 0;
        for (const counts::Count& c : counted) {
            if (c.fish == r.fish && c.date.year == r.year && c.up > 0) {
                so_far += c.up;
                line.x.push_back(static_cast<double>(c.date.serial() - start + 1));
                line.y.push_back(static_cast<double>(so_far) / r.up);
            }
        }
        chart.series.push_back(line);
    }
    return chart.str();
}

}  // namespace

int counts_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    auto chosen = optional_fish(args);
    auto record_path = args.option("flows");
    auto spates_path = args.option("spates");
    auto svg_path = args.option("svg");
    auto busy = args.whole("busiest", 1, 365);
    auto temperatures = args.option("temperatures");
    std::vector<std::string> words = args.finish(1, 1, "the counts");
    if (record_path && spates_path) {
        throw UsageError("give --flows or --spates, not both");
    }
    std::vector<const species::Species*> fish =
        chosen.value_or(std::vector<const species::Species*>{});
    std::vector<counts::Count> counted = counts::load(words[0]);
    if (temperatures) {
        temperature::Record water = temperature::load(*temperatures);
        std::vector<const species::Species*> list = fish.empty() ? counted_fish(counted) : fish;
        text::Table t({"fish", "water C", "fish up", ""});
        json::Value out = json::Value::array();
        for (const species::Species* f : list) {
            for (const auto& [from, n] : counts::by_temperature(counted, *f, water)) {
                t.row({std::string(f->key),
                       text::fixed(from, 0) + " to " + text::fixed(from + 2, 0), std::to_string(n),
                       std::string(static_cast<std::size_t>(n / 5), '#')});
                json::Value v = json::Value::object();
                v.put("fish", std::string(f->key)).put("from_c", from).put("up", n);
                out.add(v);
            }
        }
        if (as_json) {
            json::Value v = document("counts-by-temperature");
            v.put("bands", out);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    if (busy) {
        text::Table t({"day", "fish up"});
        json::Value list = json::Value::array();
        for (const auto& [day, n] :
             counts::busiest(counted, fish, static_cast<std::size_t>(*busy))) {
            t.row({day.str(), std::to_string(n)});
            json::Value v = json::Value::object();
            v.put("day", day.str()).put("up", n);
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("busiest");
            v.put("days", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    if (record_path) {
        return flow_bands(counted, fish, flows::load(*record_path), as_json, as_csv, io);
    }
    if (spates_path) {
        return spate_shares(counted, fish, flows::load(*spates_path), as_json, io);
    }
    auto all = counts::runs(counted);
    std::vector<counts::Run> runs;
    for (const counts::Run& r : all) {
        if (fish.empty() || std::find(fish.begin(), fish.end(), r.fish) != fish.end()) {
            runs.push_back(r);
        }
    }
    if (runs.empty()) {
        throw InputError("the counts hold no run of those fish");
    }
    text::Table t(
        {"fish", "year", "up", "down", "first", "5%", "half", "95%", "last", "peak", "days"});
    json::Value list = json::Value::array();
    for (const counts::Run& r : runs) {
        t.row({std::string(r.fish->key), std::to_string(r.year), std::to_string(r.up),
               std::to_string(r.down), day(r.first), day(r.early), day(r.middle), day(r.late),
               day(r.last), day(r.peak) + " (" + std::to_string(r.peak_count) + ")",
               std::to_string(r.spread())});
        json::Value v = json::Value::object();
        v.put("fish", std::string(r.fish->key))
            .put("year", r.year)
            .put("up", r.up)
            .put("down", r.down)
            .put("first", r.first.str())
            .put("five_percent", r.early.str())
            .put("half", r.middle.str())
            .put("ninety_five_percent", r.late.str())
            .put("last", r.last.str())
            .put("peak", r.peak.str())
            .put("peak_count", r.peak_count)
            .put("spread_days", static_cast<int>(r.spread()));
        list.add(v);
    }
    if (svg_path) {
        save(*svg_path, runs_svg(counted, runs));
    }
    if (as_csv) {
        io.out << t.csv();
        return ok;
    }
    if (as_json) {
        json::Value v = document("counts");
        v.put("runs", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

int tags_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    bool survival = args.flag("survival");
    bool antennas = args.flag("antennas");
    bool hours = args.flag("hours");
    auto record_path = args.option("flows");
    auto svg_path = args.option("svg");
    telemetry::Antennas a;
    a.approach = text::lower(args.option("approach").value_or(a.approach));
    a.entrance = text::lower(args.option("entrance").value_or(a.entrance));
    a.exit = text::lower(args.option("exit").value_or(a.exit));
    std::vector<std::string> words = args.finish(1, 1, "the detections");
    if (a.approach == a.entrance || a.entrance == a.exit || a.approach == a.exit) {
        throw UsageError("the approach, entrance and exit are three antennas");
    }
    std::vector<telemetry::Detection> detections = telemetry::load(words[0]);
    auto tracks = telemetry::tracks(detections, a);
    if (record_path) {
        // the flow the river ran at the day each fish entered and left the top
        flows::Record record = flows::load(*record_path);
        std::map<long, double> flow_on;
        for (const flows::Day& d : record.days()) {
            flow_on[d.date.serial()] = d.flow;
        }
        constexpr std::array<double, 5> edges{0.10, 0.30, 0.70, 0.95, 1.0};
        std::array<int, 5> entered{};
        std::array<int, 5> exited{};
        auto band = [&](telemetry::Time t) -> int {
            long day = static_cast<long>(t >= 0 ? t / 86400 : -((-t + 86399) / 86400));
            auto at = flow_on.find(day);
            if (at == flow_on.end()) {
                return -1;
            }
            double share = record.exceedance(at->second);
            for (std::size_t i = 0; i < edges.size(); ++i) {
                if (share < edges[i]) {
                    return static_cast<int>(i);
                }
            }
            return static_cast<int>(edges.size() - 1);
        };
        for (const telemetry::Track& tr : tracks) {
            if (tr.entered && band(*tr.entered) >= 0) {
                ++entered[static_cast<std::size_t>(band(*tr.entered))];
            }
            if (tr.exited && band(*tr.exited) >= 0) {
                ++exited[static_cast<std::size_t>(band(*tr.exited))];
            }
        }
        constexpr std::array<const char*, 5> names{"Q0 to Q10", "Q10 to Q30", "Q30 to Q70",
                                                   "Q70 to Q95", "Q95 to Q100"};
        text::Table t({"flow", "entered", "left the top"});
        json::Value list = json::Value::array();
        for (std::size_t i = 0; i < names.size(); ++i) {
            t.row({names[i], std::to_string(entered[i]), std::to_string(exited[i])});
            json::Value v = json::Value::object();
            v.put("band", names[i]).put("entered", entered[i]).put("exited", exited[i]);
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("tags-by-flow");
            v.put("record", record.name()).put("bands", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    if (hours) {
        telemetry::Hours h = telemetry::by_hour(tracks);
        text::Table t({"hour", "entered", "left the top", ""});
        json::Value list = json::Value::array();
        for (std::size_t k = 0; k < 24; ++k) {
            char name[8];
            std::snprintf(name, sizeof name, "%02d:00", static_cast<int>(k));
            t.row({name, std::to_string(h.entered[k]), std::to_string(h.exited[k]),
                   std::string(static_cast<std::size_t>(h.exited[k]), '#')});
            json::Value v = json::Value::object();
            v.put("hour", static_cast<int>(k))
                .put("entered", h.entered[k])
                .put("exited", h.exited[k]);
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("hours");
            v.put("night_share", h.night_share()).put("hours", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str() << "\n"
               << text::fixed(100 * h.night_share(), 0)
               << "% of the fish left the top between 20:00 and 06:00.\n";
        return ok;
    }
    if (antennas) {
        text::Table t({"antenna", "went by", "seen", "efficiency"});
        json::Value list = json::Value::array();
        for (const telemetry::Seen& s : telemetry::antenna_efficiency(detections, a)) {
            t.row({s.antenna, std::to_string(s.known), std::to_string(s.seen),
                   s.known ? text::fixed(100 * s.share(), 0) + "%" : "-"});
            json::Value v = json::Value::object();
            v.put("antenna", s.antenna).put("went_by", s.known).put("seen", s.seen);
            if (s.known) {
                v.put("efficiency", s.share());
            }
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("antennas");
            v.put("antennas", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str()
               << "\nThe exit's efficiency cannot be known: no antenna lies beyond it.\n";
        return ok;
    }
    if (survival || svg_path) {
        auto steps = telemetry::kaplan_meier(tracks);
        if (svg_path) {
            svg::Chart chart;
            chart.title = "Fish still below the top of the pass";
            chart.x_label = "hours after first coming to the weir";
            chart.y_label = "share still below";
            chart.y_min = 0;
            chart.y_max = 1;
            svg::Series line{"still below", {0}, {1}, svg::colour(0), false, false};
            for (const telemetry::Step& s : steps) {
                // a step: across at the old share, then down to the new
                line.x.push_back(s.hours);
                line.y.push_back(line.y.back());
                line.x.push_back(s.hours);
                line.y.push_back(s.below);
            }
            chart.series.push_back(line);
            chart.levels.push_back({0.5, "half"});
            save(*svg_path, chart.str());
        }
        if (survival) {
            return survival_table(steps, as_json, as_csv, io);
        }
    }
    if (as_csv) {
        text::Table t({"tag", "approached", "entered", "exited", "last seen"});
        auto when = [](const std::optional<telemetry::Time>& x) {
            return x ? telemetry::show_time(*x) : std::string();
        };
        for (const telemetry::Track& tr : tracks) {
            t.row({tr.tag, when(tr.approached), when(tr.entered), when(tr.exited),
                   telemetry::show_time(tr.last)});
        }
        io.out << t.csv();
        return ok;
    }
    telemetry::Efficiency e = telemetry::efficiency(tracks);
    auto spread = [](const std::vector<double>& v, double scale) {
        if (v.empty()) {
            return std::string("-");
        }
        return text::fixed(scale * telemetry::quantile(v, 0.5), 1) + " (" +
               text::fixed(scale * telemetry::quantile(v, 0.25), 1) + " to " +
               text::fixed(scale * telemetry::quantile(v, 0.75), 1) + ")";
    };
    if (as_json) {
        json::Value v = document("tags");
        v.put("tags", static_cast<int>(tracks.size()))
            .put("approached", e.approached)
            .put("entered", e.entered)
            .put("exited", e.exited)
            .put("attraction", e.attraction)
            .put("passage", e.passage)
            .put("overall", e.overall);
        if (!e.to_enter.empty()) {
            v.put("median_hours_to_enter", telemetry::quantile(e.to_enter, 0.5));
        }
        if (!e.to_pass.empty()) {
            v.put("median_hours_to_pass", telemetry::quantile(e.to_pass, 0.5));
        }
        io.out << v.str();
        return ok;
    }
    auto pct = [](double share) { return text::fixed(100 * share, 0) + "%"; };
    facts(io.out, {
                      {"tags", std::to_string(tracks.size()) + " seen"},
                      {"came to the weir", std::to_string(e.approached)},
                      {"entered the pass", std::to_string(e.entered) + ", " + pct(e.attraction) +
                                               " of those that came"},
                      {"left the top",
                       std::to_string(e.exited) + ", " + pct(e.passage) + " of those that entered"},
                      {"got through", pct(e.overall) + " of those that came"},
                      {"", ""},
                      {"hours to enter", spread(e.to_enter, 1) + ", median and middle half"},
                      {"minutes to pass", spread(e.to_pass, 60) + ", median and middle half"},
                  });
    return ok;
}

}  // namespace bw::cli
