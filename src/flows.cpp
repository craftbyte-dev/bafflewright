#include "bafflewright/flows.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::flows {

Record::Record(std::vector<Day> days, std::string name)
    : days_(std::move(days)), name_(std::move(name)) {
    if (days_.empty()) {
        throw InputError("a flow record holds at least one day");
    }
    for (std::size_t i = 0; i < days_.size(); ++i) {
        if (!(days_[i].flow >= 0) || !std::isfinite(days_[i].flow)) {
            throw InputError("a flow is nothing or more, not " + text::fixed(days_[i].flow, 3) +
                             " on " + days_[i].date.str());
        }
        if (i > 0 && !(days_[i - 1].date < days_[i].date)) {
            throw InputError("the days of a flow record run in order, each once: " +
                             days_[i].date.str() + " follows " + days_[i - 1].date.str());
        }
        sorted_.push_back(days_[i].flow);
    }
    // highest first, so rank i is exceeded on i / (n + 1) of the days
    std::sort(sorted_.begin(), sorted_.end(), std::greater<>());
}

long Record::span() const {
    return date::between(days_.front().date, days_.back().date) + 1;
}

double Record::exceeded(double share) const {
    if (!(share >= 0 && share <= 1)) {
        throw InputError("a share of the days is from 0 to 1");
    }
    double n = static_cast<double>(sorted_.size());
    // the rank whose plotting position is the share, counting from 1
    double rank = share * (n + 1);
    if (rank <= 1) {
        return sorted_.front();
    }
    if (rank >= n) {
        return sorted_.back();
    }
    auto below = static_cast<std::size_t>(std::floor(rank));
    double part = rank - static_cast<double>(below);
    return sorted_[below - 1] + part * (sorted_[below] - sorted_[below - 1]);
}

double Record::exceedance(double flow) const {
    auto above = std::count_if(sorted_.begin(), sorted_.end(), [&](double q) { return q > flow; });
    return static_cast<double>(above) / static_cast<double>(sorted_.size());
}

double Record::mean() const {
    return std::accumulate(sorted_.begin(), sorted_.end(), 0.0) /
           static_cast<double>(sorted_.size());
}

double Record::least() const {
    return sorted_.back();
}

double Record::most() const {
    return sorted_.front();
}

std::array<double, 12> Record::monthly_means() const {
    std::array<double, 12> sum{};
    std::array<int, 12> count{};
    for (const Day& d : days_) {
        auto m = static_cast<std::size_t>(d.date.month - 1);
        sum[m] += d.flow;
        ++count[m];
    }
    std::array<double, 12> out{};
    for (std::size_t m = 0; m < 12; ++m) {
        out[m] = count[m] ? sum[m] / count[m] : std::numeric_limits<double>::quiet_NaN();
    }
    return out;
}

Record Record::months(unsigned mask) const {
    std::vector<Day> kept;
    for (const Day& d : days_) {
        if ((mask >> (d.date.month - 1)) & 1u) {
            kept.push_back(d);
        }
    }
    if (kept.empty()) {
        throw InputError("the flow record has no day in those months");
    }
    return Record(std::move(kept), name_);
}

std::pair<std::size_t, std::string> flow_column(const csv::Table& table) {
    std::size_t flow_col = table.heading().size();
    for (std::size_t c = 0; c < table.heading().size(); ++c) {
        if (table.heading()[c].rfind("flow", 0) == 0) {
            flow_col = c;
            break;
        }
    }
    if (flow_col == table.heading().size()) {
        throw InputError("the table has a column named flow, as flow m3/s");
    }
    std::string unit(text::trim(table.heading()[flow_col].substr(4)));
    if (unit.empty()) {
        unit = "m3/s";
    }
    if (!units::knows(unit, units::Kind::flow)) {
        throw InputError("the flow column's unit, " + unit + ", is not a unit of flow");
    }
    return {flow_col, unit};
}

Record Record::scaled(double factor, double low) const {
    if (!(factor > 0 && factor < 10) || !(low > 0 && low < 10)) {
        throw InputError("a flow is scaled by more than nothing and less than ten times");
    }
    double median = exceeded(0.5);
    std::vector<Day> out;
    for (const Day& d : days_) {
        double q = d.flow * factor;
        if (d.flow < median && median > 0) {
            // the lower the flow, the more of the low flow factor it takes
            double depth = 1 - d.flow / median;
            q *= 1 + (low - 1) * depth;
        }
        out.push_back({d.date, q});
    }
    return Record(std::move(out), name_);
}

Record read(const csv::Table& table, const std::string& name) {
    std::size_t date_col = table.column("date");
    auto [flow_col, unit] = flow_column(table);
    std::vector<Day> days;
    for (std::size_t r = 0; r < table.size(); ++r) {
        try {
            date::Date d = date::parse(table.text(r, date_col));
            double q = units::held(table.number(r, flow_col), unit, units::Kind::flow);
            days.push_back({d, q});
        } catch (const InputError& e) {
            throw InputError(e.detail(), table.line(r));
        }
    }
    try {
        return Record(std::move(days), name);
    } catch (const InputError& e) {
        throw InputError(e.detail());
    }
}

Record load(const std::string& path) {
    try {
        std::string name = path.substr(path.find_last_of("/\\") + 1);
        return read(csv::load(path), name);
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

std::vector<Spate> spates(const Record& r, double rise) {
    if (!(rise > 1) || !std::isfinite(rise)) {
        throw InputError("a spate rises more than once the flow before it");
    }
    const std::vector<Day>& d = r.days();
    double median = r.exceeded(0.5);
    std::vector<Spate> out;
    std::size_t i = 1;
    while (i < d.size()) {
        // the least flow of the week before, on days the record holds
        double base = d[i - 1].flow;
        for (std::size_t k = i; k-- > 0;) {
            if (date::between(d[k].date, d[i].date) > 7) {
                break;
            }
            base = std::min(base, d[k].flow);
        }
        // a spate rises: the falling limb of the last one, though still high, starts none
        bool rising = d[i].flow > d[i - 1].flow;
        if (!(rising && d[i].flow >= rise * base && d[i].flow > median && base > 0)) {
            ++i;
            continue;
        }
        Spate s{d[i].date, d[i].date, d[i].date, base, d[i].flow};
        std::size_t j = i + 1;
        for (; j < d.size(); ++j) {
            if (date::between(d[j - 1].date, d[j].date) != 1 || d[j].flow <= (base + s.most) / 2) {
                break;
            }
            if (d[j].flow > s.most) {
                s.most = d[j].flow;
                s.peak = d[j].date;
            }
            s.end = d[j].date;
        }
        out.push_back(s);
        i = j;
    }
    return out;
}

std::vector<std::pair<double, double>> duration_curve(const Record& r, int points) {
    if (points < 2) {
        throw InputError("a curve has two points or more");
    }
    std::vector<std::pair<double, double>> out;
    for (int i = 0; i < points; ++i) {
        double share = static_cast<double>(i) / (points - 1);
        out.emplace_back(share, r.exceeded(share));
    }
    return out;
}

}  // namespace bw::flows
