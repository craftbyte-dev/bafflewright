#pragma once

#include <array>
#include <optional>
#include <vector>

#include "bafflewright/flows.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/temperature.hpp"

namespace bw::assess {

/// Why a pass failed a fish on a day: the first of these that holds.
enum class Fault { none, dry, drowned, steep, shallow, rough, fast };

/// The name of a fault, as "too steep".
const char* fault_name(Fault f);

/// Whether a pass, with the water through it as it is, lets a fish through, and if not why: a
/// step larger than it climbs, water shallower than it swims in, or a pool rougher than it rests
/// in, each as needs::of gives them for the fish alone, or a jet faster than four fifths of its
/// burst in water at `temperature`.
Fault judge(const profile::Profile& p, const species::Species& s, double temperature);

/// One fish's season at a pass: the days it runs on, the days the pass lets it through, the days
/// the pass also draws enough of the river for the fish to find its entrance, and the days lost
/// to each fault.
struct Season {
    const species::Species* fish;
    int days;
    int works;
    int found;
    std::array<int, 7> faults;

    double share_working() const { return days ? static_cast<double>(works) / days : 0; }
    double share_found() const { return days ? static_cast<double>(found) / days : 0; }
};

/// Each of a site's fish over the days of the record in the months it runs. The water through the
/// pass is worked out once for each day's flow. A day counts as found when the pass takes at least
/// `attraction` of the river's flow, 0.05 by custom. The water's temperature on a day is the
/// record's, or the site's when it holds none near the day.
std::vector<Season> season(const site::Site& s, const pass::Pass& p, const flows::Record& r,
                           double attraction = 0.05, const temperature::Record& water = {});

/// A month of a pass's year: the fish of the site that run in it, the river's median flow and
/// the flow through the pass at it, the water's mean temperature, and the share of the month's
/// days the pass lets every running fish through; nothing when none runs.
struct Month {
    int month;
    std::vector<const species::Species*> running;
    double median;
    double pass_flow;
    double water;
    std::optional<double> share;
};

/// Each month of the record's year, January first. A month the record holds no day in is left
/// out.
std::vector<Month> by_month(const site::Site& s, const pass::Pass& p, const flows::Record& r,
                            const temperature::Record& water = {});

}  // namespace bw::assess
