#include "bafflewright/counts.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <set>
#include <utility>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::counts {
namespace {

int whole(const csv::Table& t, std::size_t row, std::size_t column) {
    double v = t.number(row, column);
    if (!(v >= 0) || v != std::floor(v) || v > 1e9) {
        throw InputError(
            t.heading()[column] + " is a whole number of fish, not " + t.text(row, column),
            t.line(row));
    }
    return static_cast<int>(v);
}

std::size_t place_of(const species::Species* s) {
    auto all = species::all();
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (&all[i] == s) {
            return i;
        }
    }
    return all.size();
}

}  // namespace

std::vector<Count> read(const csv::Table& table) {
    std::size_t when = table.column("date");
    std::size_t fish = table.column("species");
    std::size_t up = table.column("up");
    std::optional<std::size_t> down;
    if (table.has("down")) {
        down = table.column("down");
    }
    std::vector<Count> out;
    std::set<std::pair<long, const species::Species*>> seen;
    for (std::size_t r = 0; r < table.size(); ++r) {
        Count c{};
        try {
            c.date = date::parse(table.text(r, when));
            c.fish = &species::find(table.text(r, fish));
        } catch (const InputError& e) {
            throw InputError(e.detail(), table.line(r));
        }
        c.up = whole(table, r, up);
        c.down = down && !text::trim(table.text(r, *down)).empty() ? whole(table, r, *down) : 0;
        if (!seen.emplace(c.date.serial(), c.fish).second) {
            throw InputError(std::string(c.fish->key) + " is counted twice on " + c.date.str(),
                             table.line(r));
        }
        out.push_back(c);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const Count& a, const Count& b) { return a.date < b.date; });
    return out;
}

std::vector<Count> load(const std::string& path) {
    try {
        return read(csv::load(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

date::Date by_share(const std::vector<Count>& run, double share) {
    long total = 0;
    for (const Count& c : run) {
        total += c.up;
    }
    if (total == 0) {
        throw InputError("a run of no fish has no days by which a share went up");
    }
    double wanted = share * static_cast<double>(total);
    long so_far = 0;
    for (const Count& c : run) {
        so_far += c.up;
        if (static_cast<double>(so_far) >= wanted - 1e-9 && c.up > 0) {
            return c.date;
        }
    }
    return run.back().date;
}

std::vector<Run> runs(const std::vector<Count>& counts) {
    // each fish's counts by year, in date order
    std::map<std::pair<std::size_t, int>, std::vector<Count>> by;
    for (const Count& c : counts) {
        by[{place_of(c.fish), c.date.year}].push_back(c);
    }
    std::vector<Run> out;
    for (const auto& [key, list] : by) {
        Run r{};
        r.fish = list.front().fish;
        r.year = key.second;
        bool any = false;
        for (const Count& c : list) {
            r.up += c.up;
            r.down += c.down;
            if (c.up > 0) {
                if (!any) {
                    r.first = c.date;
                }
                r.last = c.date;
                any = true;
            }
            if (c.up > r.peak_count) {
                r.peak_count = c.up;
                r.peak = c.date;
            }
        }
        if (!any) {
            continue;
        }
        r.early = by_share(list, 0.05);
        r.middle = by_share(list, 0.5);
        r.late = by_share(list, 0.95);
        out.push_back(r);
    }
    return out;
}

double Band::preference(int all_days, int all_fish) const {
    if (days == 0 || all_days == 0 || all_fish == 0) {
        return 0;
    }
    return (static_cast<double>(fish) / all_fish) / (static_cast<double>(days) / all_days);
}

std::vector<Band> by_flow(const std::vector<Count>& counts, const species::Species& fish,
                          const flows::Record& record) {
    constexpr std::array<double, 7> edges{0, 0.10, 0.30, 0.50, 0.70, 0.95, 1.0};
    std::vector<Band> out;
    for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
        out.push_back({edges[i], edges[i + 1], record.exceeded(edges[i]),
                       record.exceeded(edges[i + 1]), 0, 0});
    }
    // the band a day's flow falls in, by the share of days it is exceeded on
    auto band_of = [&](double q) {
        double share = record.exceedance(q);
        for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
            if (share < edges[i + 1]) {
                return i;
            }
        }
        return edges.size() - 2;
    };
    std::map<long, int> up;
    std::map<int, std::pair<long, long>> season;
    for (const Count& c : counts) {
        if (c.fish != &fish || c.up == 0) {
            continue;
        }
        up[c.date.serial()] += c.up;
        auto [it, fresh] =
            season.emplace(c.date.year, std::make_pair(c.date.serial(), c.date.serial()));
        if (!fresh) {
            it->second.first = std::min(it->second.first, c.date.serial());
            it->second.second = std::max(it->second.second, c.date.serial());
        }
    }
    int counted = 0;
    for (const flows::Day& d : record.days()) {
        auto s = season.find(d.date.year);
        long serial = d.date.serial();
        if (s == season.end() || serial < s->second.first || serial > s->second.second) {
            continue;
        }
        Band& b = out[band_of(d.flow)];
        ++b.days;
        auto u = up.find(serial);
        if (u != up.end()) {
            b.fish += u->second;
            counted += u->second;
        }
    }
    if (counted == 0) {
        throw InputError("no " + std::string(fish.key) + " went up on a day of the flow record");
    }
    return out;
}

std::vector<std::pair<date::Date, int>> busiest(const std::vector<Count>& counts,
                                                const std::vector<const species::Species*>& fish,
                                                std::size_t most) {
    std::map<long, int> by_day;
    for (const Count& c : counts) {
        if (fish.empty() || std::find(fish.begin(), fish.end(), c.fish) != fish.end()) {
            by_day[c.date.serial()] += c.up;
        }
    }
    std::vector<std::pair<date::Date, int>> out;
    for (const auto& [serial, n] : by_day) {
        if (n > 0) {
            out.emplace_back(date::from_serial(serial), n);
        }
    }
    // most fish first, and of days alike the earlier
    std::stable_sort(out.begin(), out.end(),
                     [](const auto& a, const auto& b) { return a.second > b.second; });
    if (out.size() > most) {
        out.resize(most);
    }
    return out;
}

std::vector<std::pair<double, int>> by_temperature(const std::vector<Count>& counts,
                                                   const species::Species& fish,
                                                   const temperature::Record& water) {
    if (water.size() == 0) {
        throw InputError("a temperature record holds at least one day");
    }
    std::map<int, int> bands;
    for (const Count& c : counts) {
        if (c.fish != &fish || c.up == 0) {
            continue;
        }
        double t = water.on(c.date, std::nan(""));
        if (std::isnan(t)) {
            continue;
        }
        bands[static_cast<int>(std::floor(t / 2))] += c.up;
    }
    if (bands.empty()) {
        throw InputError("no " + std::string(fish.key) + " went up on a day the record holds");
    }
    std::vector<std::pair<double, int>> out;
    for (const auto& [band, n] : bands) {
        out.emplace_back(2.0 * band, n);
    }
    return out;
}

double OnSpates::lift() const {
    if (fish == 0 || days == 0 || spate_days == 0) {
        return 0;
    }
    return (static_cast<double>(fish_on_spates) / fish) / (static_cast<double>(spate_days) / days);
}

OnSpates on_spates(const std::vector<Count>& counts, const species::Species& fish,
                   const flows::Record& record, double rise) {
    std::set<long> in_spate;
    for (const flows::Spate& s : flows::spates(record, rise)) {
        for (long d = s.start.serial(); d <= s.end.serial(); ++d) {
            in_spate.insert(d);
        }
    }
    std::map<long, int> up;
    std::map<int, std::pair<long, long>> season;
    for (const Count& c : counts) {
        if (c.fish != &fish || c.up == 0) {
            continue;
        }
        long d = c.date.serial();
        up[d] += c.up;
        auto [it, fresh] = season.emplace(c.date.year, std::make_pair(d, d));
        it->second.first = std::min(it->second.first, d);
        it->second.second = std::max(it->second.second, d);
    }
    OnSpates out{0, 0, 0, 0};
    for (const flows::Day& day : record.days()) {
        long d = day.date.serial();
        auto s = season.find(day.date.year);
        if (s == season.end() || d < s->second.first || d > s->second.second) {
            continue;
        }
        bool spate = in_spate.count(d) > 0;
        ++out.days;
        out.spate_days += spate ? 1 : 0;
        auto u = up.find(d);
        if (u != up.end()) {
            out.fish += u->second;
            out.fish_on_spates += spate ? u->second : 0;
        }
    }
    if (out.fish == 0) {
        throw InputError("no " + std::string(fish.key) + " went up on a day of the flow record");
    }
    return out;
}

}  // namespace bw::counts
