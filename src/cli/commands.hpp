#pragma once

#include <array>
#include <istream>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "args.hpp"
#include "bafflewright/cli.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/json.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/temperature.hpp"

namespace bw::cli {

/// The streams a command reads from and writes to.
struct Streams {
    std::istream& in;
    std::ostream& out;
};

/// A command of the bafflewright program.
struct Command {
    std::string_view name;
    std::string_view summary;
    std::string_view usage;
    /// What it prints and what its options do, shown by --help.
    std::string_view details;
    int (*run)(Args&, Streams&);
};

/// Commands under a title, as the overview lists them; an empty name leaves a gap.
struct Group {
    std::string_view title;
    std::array<std::string_view, 8> names;
};

/// Every command the program has, in name order, and the groups the overview lists them in.
std::span<const Command> command_table();
std::span<const Group> group_table();

/// Labels and values printed one to a line, the values lined up after the longest label.
void facts(std::ostream& out, const std::vector<std::pair<std::string, std::string>>& rows);

/// A JSON object that says what wrote it, for every document a command prints. Quantities in
/// documents are SI with temperatures in degrees Celsius, and each key names its unit.
json::Value document(const std::string& kind);

/// Writes a file as given, an InputError naming it if it cannot be written.
void save(const std::string& path, const std::string& text);

/// A percentage option from 0 up to 100, as a share.
double percent(Args& args, std::string_view name, double fallback);

/// The fish a command is asked about: --fish, a list of keys, or `fallback` when not given.
std::vector<const species::Species*> fish_option(Args& args, std::string_view fallback);

/// The fish --fish names, or nothing when it is not given.
std::optional<std::vector<const species::Species*>> optional_fish(Args& args);

/// A slope from --slope, written as a share, a percentage or one in so many; `fallback` unless
/// given.
double slope_option(Args& args, double fallback);

/// The flows a site's pass must work over for its fish, from the flow record its file names: an
/// InputError when it names none.
design::Range site_range(const site::File& f, const std::vector<const species::Species*>& fish,
                         double low, double high);

/// The flow record a site file names; an InputError when it names none, as a command that works
/// over the river's days cannot work without one.
flows::Record site_record(const site::File& f);

/// The daily water temperatures a site file names, or none.
temperature::Record site_water(const site::File& f);

/// The water's temperature from --temperature, 10 C unless given.
double temperature_option(Args& args);

int assess_command(Args& args, Streams& io);
int attraction_command(Args& args, Streams& io);
int barrier_command(Args& args, Streams& io);
int bypass_command(Args& args, Streams& io);
int check_command(Args& args, Streams& io);
int choose_command(Args& args, Streams& io);
int compare_command(Args& args, Streams& io);
int completion_command(Args& args, Streams& io);
int convert_command(Args& args, Streams& io);
int cost_command(Args& args, Streams& io);
int counts_command(Args& args, Streams& io);
int culvert_command(Args& args, Streams& io);
int denil_command(Args& args, Streams& io);
int eel_command(Args& args, Streams& io);
int explain_command(Args& args, Streams& io);
int flows_command(Args& args, Streams& io);
int leap_command(Args& args, Streams& io);
int lock_command(Args& args, Streams& io);
int lowflow_command(Args& args, Streams& io);
int months_command(Args& args, Streams& io);
int needs_command(Args& args, Streams& io);
int network_command(Args& args, Streams& io);
int opening_command(Args& args, Streams& io);
int pool_command(Args& args, Streams& io);
int priority_command(Args& args, Streams& io);
int profile_command(Args& args, Streams& io);
int rating_command(Args& args, Streams& io);
int reach_command(Args& args, Streams& io);
int report_command(Args& args, Streams& io);
int screen_command(Args& args, Streams& io);
int sensitivity_command(Args& args, Streams& io);
int site_command(Args& args, Streams& io);
int slot_command(Args& args, Streams& io);
int spates_command(Args& args, Streams& io);
int species_command(Args& args, Streams& io);
int swim_command(Args& args, Streams& io);
int tags_command(Args& args, Streams& io);
int units_command(Args& args, Streams& io);
int vslot_command(Args& args, Streams& io);
int water_command(Args& args, Streams& io);
int weir_command(Args& args, Streams& io);
int weirs_command(Args& args, Streams& io);

}  // namespace bw::cli
