#include "bafflewright/counts.hpp"

#include <algorithm>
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

}  // namespace bw::counts
