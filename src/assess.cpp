#include "bafflewright/assess.hpp"

#include <algorithm>
#include <array>
#include <map>

#include "bafflewright/error.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/swim.hpp"

namespace bw::assess {

const char* fault_name(Fault f) {
    constexpr std::array<const char*, 7> names{"works",       "dry",       "drowned", "too steep",
                                               "too shallow", "too rough", "too fast"};
    return names[static_cast<std::size_t>(f)];
}

Fault judge(const profile::Profile& p, const species::Species& s, double temperature) {
    if (p.dry) {
        return Fault::dry;
    }
    if (p.drowned) {
        return Fault::drowned;
    }
    needs::Needs n = needs::of({&s});
    // a millimetre's grace, so a pass built to a figure is not failed by rounding
    if (p.most_drop() > n.drop + 1e-3) {
        return Fault::steep;
    }
    if (p.least_depth() < (p.baffled ? n.notch : n.depth) - 1e-3) {
        return Fault::shallow;
    }
    if (p.notches && p.least_notch() < n.notch - 1e-3) {
        return Fault::shallow;
    }
    if (!p.baffled && p.most_dissipation() > n.dissipation) {
        return Fault::rough;
    }
    double jet = 0;
    for (const profile::Slot& slot : p.slots) {
        jet = std::max(jet, slot.jet);
    }
    if (p.run > 0) {
        // a channel is swum without rest from one resting place to the next
        swim::Ascent a = swim::best_ascent(s, jet, temperature);
        if (a.stopped || (!a.unlimited && a.distance < p.run)) {
            return Fault::fast;
        }
    }
    if (jet > 0.8 * swim::burst_speed(s, temperature)) {
        return Fault::fast;
    }
    return Fault::none;
}

std::vector<Season> season(const site::Site& s, const pass::Pass& p, const flows::Record& r,
                           double attraction, const temperature::Record& water) {
    if (!(attraction >= 0 && attraction < 1)) {
        throw InputError("the share of the river a pass must take is from 0 up to 1");
    }
    std::vector<Season> out;
    for (const species::Species* f : s.fish) {
        out.push_back({f, 0, 0, 0, {}});
    }
    // the same flow on two days gives the same water through the pass
    std::map<double, profile::Profile> worked;
    for (const flows::Day& d : r.days()) {
        const profile::Profile* pr = nullptr;
        for (Season& fish : out) {
            if (!species::migrates(*fish.fish, d.date.month)) {
                continue;
            }
            if (!pr) {
                auto at = worked.find(d.flow);
                if (at == worked.end()) {
                    at = worked.emplace(d.flow, profile::at(s, p, d.flow)).first;
                }
                pr = &at->second;
            }
            ++fish.days;
            Fault fault = judge(*pr, *fish.fish, water.on(d.date, s.temperature));
            ++fish.faults[static_cast<std::size_t>(fault)];
            if (fault == Fault::none) {
                ++fish.works;
                if (d.flow > 0 && pr->flow + p.attraction >= attraction * d.flow) {
                    ++fish.found;
                }
            }
        }
    }
    return out;
}

std::vector<Month> by_month(const site::Site& s, const pass::Pass& p, const flows::Record& r,
                            const temperature::Record& water) {
    std::vector<Month> out;
    std::map<double, profile::Profile> worked;
    for (int m = 1; m <= 12; ++m) {
        flows::Record month;
        try {
            month = r.months(1u << (m - 1));
        } catch (const InputError&) {
            continue;
        }
        Month x{m, {}, month.exceeded(0.5), 0, water.monthly_mean(m, s.temperature), std::nullopt};
        for (const species::Species* f : s.fish) {
            if (species::migrates(*f, m)) {
                x.running.push_back(f);
            }
        }
        x.pass_flow = profile::at(s, p, x.median).flow;
        if (!x.running.empty()) {
            int good = 0;
            for (const flows::Day& d : month.days()) {
                auto at = worked.find(d.flow);
                if (at == worked.end()) {
                    at = worked.emplace(d.flow, profile::at(s, p, d.flow)).first;
                }
                bool all = true;
                for (const species::Species* f : x.running) {
                    all = all &&
                          judge(at->second, *f, water.on(d.date, s.temperature)) == Fault::none;
                }
                good += all ? 1 : 0;
            }
            x.share = static_cast<double>(good) / static_cast<double>(month.size());
        }
        out.push_back(x);
    }
    return out;
}

}  // namespace bw::assess
