#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bafflewright/csv.hpp"
#include "bafflewright/date.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/temperature.hpp"

namespace bw::counts {

/// A day's count of one fish at a counter: the fish that went up through the pass and the fish
/// that came back down.
struct Count {
    date::Date date;
    const species::Species* fish;
    int up;
    int down;
};

/// A fish's run in a year: how many went up and came down, when the first and last went up, the
/// day most did, and the days by which a twentieth, half and nineteen twentieths of the run had
/// gone up, which say when it ran better than the first and last fish do.
struct Run {
    const species::Species* fish;
    int year;
    int up;
    int down;
    date::Date first;
    date::Date last;
    date::Date peak;
    int peak_count;
    date::Date early;
    date::Date middle;
    date::Date late;

    /// The days from the twentieth to the nineteen twentieths: how long the run lasts.
    long spread() const { return date::between(early, late) + 1; }
};

/// Reads counts from a table: a date column, a species column naming fish by their keys, an up
/// column and perhaps a down column. A fish may be counted once a day.
std::vector<Count> read(const csv::Table& table);

/// Reads counts from a file.
std::vector<Count> load(const std::string& path);

/// Each fish's run in each year, fish in the order the program lists them and years in order.
/// A year in which a fish has counts but none going up is left out.
std::vector<Run> runs(const std::vector<Count>& counts);

/// The day by which a share of a run had gone up, of the run's counts in date order.
date::Date by_share(const std::vector<Count>& run, double share);

/// The fish that went up on the days the river ran in a band of its flows: the band's flows as the
/// shares of days they are exceeded on, the days of the counts' seasons the river was in it, and
/// the fish. Fish that move on spates go up on few days of high flow.
struct Band {
    double from_share;
    double to_share;
    double from_flow;
    double to_flow;
    int days;
    int fish;

    /// The band's share of the fish over its share of the days: over 1 where fish go up more
    /// readily than the days alone would bring.
    double preference(int all_days, int all_fish) const;
};

/// The bands of the flow record, Q0 to Q10, Q10 to Q30, Q30 to Q50, Q50 to Q70, Q70 to Q95 and
/// Q95 to Q100, with a fish's counts on days the record holds, between its first and last count
/// of each year. Throws InputError when no count falls on a day of the record.
std::vector<Band> by_flow(const std::vector<Count>& counts, const species::Species& fish,
                          const flows::Record& record);

/// The busiest days at a counter, all fish together or those named, most first: a day and its
/// fish up. At most `most` of them.
std::vector<std::pair<date::Date, int>> busiest(const std::vector<Count>& counts,
                                                const std::vector<const species::Species*>& fish,
                                                std::size_t most);

/// The fish that went up in each band of the water's temperature, two degrees wide from 0 C:
/// the band's lower edge and its fish. Bands with none are left out.
std::vector<std::pair<double, int>> by_temperature(const std::vector<Count>& counts,
                                                   const species::Species& fish,
                                                   const temperature::Record& water);

/// How much of a fish's runs went up on spates: the fish and the days of the runs' seasons, each
/// year from its first fish to its last, and those of them in a spate of the flow record.
struct OnSpates {
    int fish;
    int fish_on_spates;
    int days;
    int spate_days;
    /// The share of the fish over the share of the days: over 1 where fish wait for spates.
    double lift() const;
};

/// A fish's runs against the spates of a flow record. Throws InputError when the fish has no
/// count on a day the record holds.
OnSpates on_spates(const std::vector<Count>& counts, const species::Species& fish,
                   const flows::Record& record, double rise = 2);

}  // namespace bw::counts
