#include <array>

#include "commands.hpp"

namespace bw::cli {
namespace {

constexpr std::array<Command, 3> commands{{
    {"convert", "a quantity in every unit of its kind", "QUANTITY [--kind KIND] [--json]",
     "Reads a quantity, as 35cfs or 15cm, and gives it in every unit the program reads for its\n"
     "kind. A bare number needs --kind, one of the kinds bafflewright units lists.",
     convert_command},
    {"species", "the fish a pass is built for, or one of them in full",
     "[FISH] [--group GROUP] [--month MONTH] [--temperature TEMP] [--json]",
     "With no fish, lists every fish the program knows: its design length, the step between\n"
     "pools it climbs and the power a pool may take in for it, and the months it migrates. "
     "--group\n"
     "keeps one guild, as salmonid or rheophilic, and --month the fish that run in a month, 1 to "
     "12.\n"
     "With a fish, gives it in full with its burst and cruising speeds in water at --temperature,\n"
     "10 C unless given.",
     species_command},
    {"units", "the units every kind of quantity may be written in", "[--json]",
     "Lists each kind of quantity the program reads, the unit a bare number is taken in, and\n"
     "every unit it may be written in.",
     units_command},
}};

constexpr std::array<Group, 2> groups{{
    {"the fish", {"species", "", "", "", "", "", "", ""}},
    {"about", {"convert", "units", "", "", "", "", "", ""}},
}};

}  // namespace

std::span<const Command> command_table() {
    return commands;
}

std::span<const Group> group_table() {
    return groups;
}

}  // namespace bw::cli
