#include "bafflewright/temperature.hpp"

#include <algorithm>
#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::temperature {

double Record::on(const date::Date& d, double fallback) const {
    if (days_.empty()) {
        return fallback;
    }
    long serial = d.serial();
    auto after = days_.lower_bound(serial);
    if (after != days_.end() && after->first == serial) {
        return after->second;
    }
    // the nearest day held either side, if it lies within a week
    long best = 8;
    double value = fallback;
    if (after != days_.end() && after->first - serial < best) {
        best = after->first - serial;
        value = after->second;
    }
    if (after != days_.begin()) {
        auto before = std::prev(after);
        if (serial - before->first < best) {
            value = before->second;
        }
    }
    return value;
}

double Record::monthly_mean(int month, double fallback) const {
    double sum = 0;
    int n = 0;
    for (const auto& [serial, t] : days_) {
        if (date::from_serial(serial).month == month) {
            sum += t;
            ++n;
        }
    }
    return n ? sum / n : fallback;
}

std::pair<double, double> Record::range(unsigned months, double fallback) const {
    double least = 1e9;
    double most = -1e9;
    for (const auto& [serial, t] : days_) {
        if ((months >> (date::from_serial(serial).month - 1)) & 1u) {
            least = std::min(least, t);
            most = std::max(most, t);
        }
    }
    return least > most ? std::make_pair(fallback, fallback) : std::make_pair(least, most);
}

date::Date Record::first() const {
    if (days_.empty()) {
        throw InputError("an empty temperature record has no first day");
    }
    return date::from_serial(days_.begin()->first);
}

date::Date Record::last() const {
    if (days_.empty()) {
        throw InputError("an empty temperature record has no last day");
    }
    return date::from_serial(days_.rbegin()->first);
}

Record read(const csv::Table& table) {
    std::size_t when = table.column("date");
    std::size_t value = table.column("temperature");
    std::map<long, double> days;
    for (std::size_t r = 0; r < table.size(); ++r) {
        date::Date d{};
        try {
            d = date::parse(table.text(r, when));
        } catch (const InputError& e) {
            throw InputError(e.detail(), table.line(r));
        }
        double t = table.number(r, value);
        if (!(t >= 0 && t <= 35)) {
            throw InputError("a river's water is from 0 C to 35 C, not " + text::fixed(t, 1),
                             table.line(r));
        }
        if (!days.emplace(d.serial(), t).second) {
            throw InputError(d.str() + " is given twice", table.line(r));
        }
    }
    if (days.empty()) {
        throw InputError("a temperature record holds at least one day");
    }
    return Record(std::move(days));
}

Record load(const std::string& path) {
    try {
        return read(csv::load(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

}  // namespace bw::temperature
