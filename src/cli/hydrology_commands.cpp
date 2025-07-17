#include <array>
#include <cmath>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/temperature.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

// What a river's records say of the conditions its fish run in: the spates they wait for, its
// low flows and the temperature of its water.

namespace bw::cli {
namespace {

constexpr std::array<const char*, 12> month_names{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

}  // namespace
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
