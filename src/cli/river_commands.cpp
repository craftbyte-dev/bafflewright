#include <cmath>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/species.hpp"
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
    auto fish = args.option("fish");
    std::vector<std::string> words = args.finish(1, 1, "the flow record");
    if (as_json && as_csv) {
        throw UsageError("give --json or --csv, not both");
    }
    flows::Record all = flows::load(words[0]);
    flows::Record r = all;
    std::string season = "all year";
    if (fish) {
        std::vector<const species::Species*> list;
        try {
            list = species::list(*fish);
        } catch (const InputError& e) {
            throw UsageError("--fish: " + e.detail());
        }
        unsigned mask = species::months_of(list);
        season = species::months(mask);
        r = all.months(mask);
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
    rating::Fit f = rating::fit(rating::load(words[0]), datum);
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
