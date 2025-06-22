#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "bafflewright/csv.hpp"

namespace bw::telemetry {

/// A moment, in seconds from the start of 1970.
using Time = long long;

/// Reads a moment written as 2023-09-14 06:30:00, 2023-09-14T06:30 or a date alone, which is its
/// midnight. Throws InputError for anything else.
Time parse_time(std::string_view text);

/// A moment written back as 2023-09-14 06:30:00.
std::string show_time(Time t);

/// A tagged fish seen at an antenna.
struct Detection {
    std::string tag;
    std::string antenna;
    Time time;
};

/// Reads detections from a table with a tag, an antenna and a time column, in any order.
std::vector<Detection> read(const csv::Table& table);

/// Reads detections from a file.
std::vector<Detection> load(const std::string& path);

/// The antennas of a pass: one below the weir where fish first come to it, one in the entrance
/// and one at the exit.
struct Antennas {
    std::string approach = "approach";
    std::string entrance = "entrance";
    std::string exit = "exit";
};

/// One fish's way through the pass: when it first came to the weir, when it first entered the
/// pass after that, when it first left the top after entering, and when it was last seen.
struct Track {
    std::string tag;
    std::optional<Time> approached;
    std::optional<Time> entered;
    std::optional<Time> exited;
    Time last;
};

/// Each tag's track, in the order the tags were first seen. A tag seen only at antennas that are
/// none of the three is left out.
std::vector<Track> tracks(const std::vector<Detection>& d, const Antennas& a);

/// What the tracks say of a pass: the share of the fish that came to the weir and found the
/// entrance, the share of those that got through, and the share of all that came that got
/// through, with the times each step took.
struct Efficiency {
    int approached;
    int entered;
    int exited;
    double attraction;
    double passage;
    double overall;
    /// The hours from first coming to the weir to entering, and from entering to leaving the top.
    std::vector<double> to_enter;
    std::vector<double> to_pass;
};

Efficiency efficiency(const std::vector<Track>& t);

/// How well an antenna sees the fish that pass it: of the tags known to have gone by it, because
/// an antenna further up saw them, the share it saw itself. The exit's cannot be known, as no
/// antenna lies beyond it.
struct Seen {
    std::string antenna;
    int known;
    int seen;
    double share() const { return known ? static_cast<double>(seen) / known : 0; }
};

/// The approach antenna's and the entrance antenna's efficiency, in that order.
std::vector<Seen> antenna_efficiency(const std::vector<Detection>& d, const Antennas& a);

/// A step of Kaplan and Meier's estimate of the share of fish still below the top of the pass,
/// hours after first coming to the weir: at each time a fish got through, the fish still being
/// watched and the share left. A fish never seen to get through is watched until last seen, and
/// counts after that neither way.
struct Step {
    double hours;
    int at_risk;
    int passed;
    double below;
};

/// The estimate over the tracks of fish that came to the weir, a step for each time one passed.
std::vector<Step> kaplan_meier(const std::vector<Track>& tracks);

/// The hours by which half the fish had got through by the estimate; nothing when it never falls
/// to a half.
std::optional<double> median_time(const std::vector<Step>& steps);

/// The hour of the day of a moment, 0 to 23.
int hour_of(Time t);

/// The fish that entered the pass and that left its top in each hour of the day, midnight first:
/// whether they move by day or by night.
struct Hours {
    std::array<int, 24> entered{};
    std::array<int, 24> exited{};
    /// The share of the fish that left the top between dusk and dawn, taken as 20:00 to 06:00.
    double night_share() const;
};

Hours by_hour(const std::vector<Track>& tracks);

/// The value at a share of a set of figures, read between the two nearest once sorted.
double quantile(std::vector<double> values, double share);

}  // namespace bw::telemetry
