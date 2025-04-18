#pragma once

#include <optional>
#include <string>
#include <vector>

#include "bafflewright/csv.hpp"
#include "bafflewright/date.hpp"
#include "bafflewright/species.hpp"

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

}  // namespace bw::counts
