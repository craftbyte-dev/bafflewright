#include "bafflewright/telemetry.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "bafflewright/date.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::telemetry {
namespace {

// a field of a clock reading, two digits within a range
int clock_part(std::string_view s, int most) {
    if (s.size() != 2 || s.find_first_not_of("0123456789") != std::string_view::npos) {
        return -1;
    }
    int v = (s[0] - '0') * 10 + (s[1] - '0');
    return v <= most ? v : -1;
}

}  // namespace

Time parse_time(std::string_view input) {
    std::string_view t = text::trim(input);
    std::size_t gap = t.find_first_of(" T");
    std::string bad = "a time is written as 2023-09-14 06:30:00, not " + std::string(t);
    date::Date d{};
    try {
        d = date::parse(t.substr(0, gap));
    } catch (const InputError&) {
        throw InputError(bad);
    }
    Time out = static_cast<Time>(d.serial()) * 86400;
    if (gap == std::string_view::npos) {
        return out;
    }
    std::string_view clock = text::trim(t.substr(gap + 1));
    auto parts = text::split(clock, ':');
    if (parts.size() < 2 || parts.size() > 3) {
        throw InputError(bad);
    }
    int h = clock_part(parts[0], 23);
    int m = clock_part(parts[1], 59);
    int s = parts.size() == 3 ? clock_part(parts[2], 59) : 0;
    if (h < 0 || m < 0 || s < 0) {
        throw InputError(bad);
    }
    return out + h * 3600 + m * 60 + s;
}

std::string show_time(Time t) {
    long long day = t >= 0 ? t / 86400 : -((-t + 86399) / 86400);
    long long rest = t - day * 86400;
    date::Date d = date::from_serial(static_cast<long>(day));
    char buf[16];
    std::snprintf(buf, sizeof buf, " %02d:%02d:%02d", static_cast<int>(rest / 3600),
                  static_cast<int>(rest / 60 % 60), static_cast<int>(rest % 60));
    return d.str() + buf;
}

std::vector<Detection> read(const csv::Table& table) {
    std::size_t tag = table.column("tag");
    std::size_t antenna = table.column("antenna");
    std::size_t time = table.column("time");
    std::vector<Detection> out;
    for (std::size_t r = 0; r < table.size(); ++r) {
        Detection d;
        d.tag = std::string(text::trim(table.text(r, tag)));
        d.antenna = text::lower(text::trim(table.text(r, antenna)));
        if (d.tag.empty() || d.antenna.empty()) {
            throw InputError("a detection names its tag and antenna", table.line(r));
        }
        try {
            d.time = parse_time(table.text(r, time));
        } catch (const InputError& e) {
            throw InputError(e.detail(), table.line(r));
        }
        out.push_back(d);
    }
    return out;
}

std::vector<Detection> load(const std::string& path) {
    try {
        return read(csv::load(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

std::vector<Track> tracks(const std::vector<Detection>& detections, const Antennas& a) {
    std::vector<Detection> d = detections;
    std::stable_sort(d.begin(), d.end(),
                     [](const Detection& x, const Detection& y) { return x.time < y.time; });
    std::map<std::string, std::size_t> place;
    std::vector<Track> out;
    for (const Detection& x : d) {
        bool known = x.antenna == a.approach || x.antenna == a.entrance || x.antenna == a.exit;
        if (!known) {
            continue;
        }
        auto [it, fresh] = place.emplace(x.tag, out.size());
        if (fresh) {
            out.push_back({x.tag, std::nullopt, std::nullopt, std::nullopt, x.time});
        }
        Track& t = out[it->second];
        t.last = x.time;
        // a fish first seen in the pass came to the weir unseen, at that moment at the latest
        if (x.antenna == a.approach && !t.approached) {
            t.approached = x.time;
        } else if (x.antenna == a.entrance && !t.entered) {
            t.approached = t.approached.value_or(x.time);
            t.entered = x.time;
        } else if (x.antenna == a.exit && !t.exited) {
            t.approached = t.approached.value_or(x.time);
            t.entered = t.entered.value_or(x.time);
            t.exited = x.time;
        }
    }
    return out;
}

Efficiency efficiency(const std::vector<Track>& tracks) {
    Efficiency e{};
    for (const Track& t : tracks) {
        e.approached += t.approached ? 1 : 0;
        if (t.entered) {
            ++e.entered;
            e.to_enter.push_back(static_cast<double>(*t.entered - *t.approached) / 3600);
        }
        if (t.exited) {
            ++e.exited;
            e.to_pass.push_back(static_cast<double>(*t.exited - *t.entered) / 3600);
        }
    }
    if (e.approached == 0) {
        throw InputError("no tagged fish came to the weir");
    }
    e.attraction = static_cast<double>(e.entered) / e.approached;
    e.passage = e.entered ? static_cast<double>(e.exited) / e.entered : 0;
    e.overall = static_cast<double>(e.exited) / e.approached;
    return e;
}

std::vector<Seen> antenna_efficiency(const std::vector<Detection>& detections, const Antennas& a) {
    // the antennas each tag was seen at
    std::map<std::string, std::set<std::string>> at;
    for (const Detection& d : detections) {
        at[d.tag].insert(d.antenna);
    }
    Seen approach{a.approach, 0, 0};
    Seen entrance{a.entrance, 0, 0};
    for (const auto& [tag, seen] : at) {
        bool by_approach = seen.count(a.approach) > 0;
        bool by_entrance = seen.count(a.entrance) > 0;
        bool by_exit = seen.count(a.exit) > 0;
        if (by_entrance || by_exit) {
            ++approach.known;
            approach.seen += by_approach ? 1 : 0;
        }
        if (by_exit) {
            ++entrance.known;
            entrance.seen += by_entrance ? 1 : 0;
        }
    }
    return {approach, entrance};
}

std::vector<Step> kaplan_meier(const std::vector<Track>& tracks) {
    // each fish's time watched, and whether it ended in getting through
    std::vector<std::pair<double, bool>> times;
    for (const Track& t : tracks) {
        if (!t.approached) {
            continue;
        }
        Time end = t.exited ? *t.exited : t.last;
        times.emplace_back(static_cast<double>(end - *t.approached) / 3600, t.exited.has_value());
    }
    if (times.empty()) {
        throw InputError("no tagged fish came to the weir");
    }
    // by time, and at one time the fish that passed before those that went unseen after it
    std::sort(times.begin(), times.end(), [](const auto& a, const auto& b) {
        return a.first < b.first || (a.first == b.first && a.second && !b.second);
    });
    std::vector<Step> out;
    double below = 1;
    std::size_t i = 0;
    while (i < times.size()) {
        double h = times[i].first;
        int at_risk = static_cast<int>(times.size() - i);
        int passed = 0;
        std::size_t j = i;
        for (; j < times.size() && times[j].first == h; ++j) {
            passed += times[j].second ? 1 : 0;
        }
        if (passed > 0) {
            below *= 1 - static_cast<double>(passed) / at_risk;
            out.push_back({h, at_risk, passed, below});
        }
        i = j;
    }
    return out;
}

std::optional<double> median_time(const std::vector<Step>& steps) {
    for (const Step& s : steps) {
        if (s.below <= 0.5) {
            return s.hours;
        }
    }
    return std::nullopt;
}

int hour_of(Time t) {
    long long in_day = ((t % 86400) + 86400) % 86400;
    return static_cast<int>(in_day / 3600);
}

double Hours::night_share() const {
    int night = 0;
    int all = 0;
    for (int h = 0; h < 24; ++h) {
        int n = exited[static_cast<std::size_t>(h)];
        all += n;
        night += (h >= 20 || h < 6) ? n : 0;
    }
    return all ? static_cast<double>(night) / all : 0;
}

Hours by_hour(const std::vector<Track>& tracks) {
    Hours out;
    for (const Track& t : tracks) {
        if (t.entered) {
            ++out.entered[static_cast<std::size_t>(hour_of(*t.entered))];
        }
        if (t.exited) {
            ++out.exited[static_cast<std::size_t>(hour_of(*t.exited))];
        }
    }
    return out;
}

double quantile(std::vector<double> values, double share) {
    if (values.empty()) {
        throw InputError("no figures to take a share of");
    }
    if (!(share >= 0 && share <= 1)) {
        throw InputError("a share is from 0 to 1");
    }
    std::sort(values.begin(), values.end());
    double at = share * static_cast<double>(values.size() - 1);
    auto below = static_cast<std::size_t>(std::floor(at));
    if (below + 1 >= values.size()) {
        return values.back();
    }
    return values[below] + (at - static_cast<double>(below)) * (values[below + 1] - values[below]);
}

}  // namespace bw::telemetry
