#include <array>

#include "commands.hpp"

namespace bw::cli {
namespace {

constexpr std::array<Command, 5> commands{{
    {"convert", "a quantity in every unit of its kind", "QUANTITY [--kind KIND] [--json]",
     "Reads a quantity, as 35cfs or 15cm, and gives it in every unit the program reads for its\n"
     "kind. A bare number needs --kind, one of the kinds bafflewright units lists.",
     convert_command},
    {"reach", "how far a fish gets up running water, or the fastest water it gets up a run",
     "FISH (--water SPEED | --distance LENGTH) [--length LENGTH] [--temperature TEMP] [--json]",
     "With --water, gives the speed the fish best swims at against water running that fast, how\n"
     "long it holds it and how far it gets before it tires; a fish swims faster and tires sooner, "
     "so\n"
     "the farthest is where the two balance. Exits 3 when even its burst does not beat the water.\n"
     "With --distance, gives the fastest water it gets that far up, as through a culvert or a "
     "slot.",
     reach_command},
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
    {"swim", "a fish's burst, its cruising speed and how long it holds each speed between",
     "FISH [--length LENGTH] [--temperature TEMP] [--steps N] [--json]",
     "Gives how fast the fish's muscle contracts in water at --temperature, 10 C unless given,\n"
     "and so its burst; the speed it cruises at without tiring; and for --steps speeds from the "
     "one\n"
     "to the other, 8 unless given, how long it holds each and how far that takes it in still "
     "water.\n"
     "--length is the fish's own length, its kind's design length unless given.",
     swim_command},
    {"units", "the units every kind of quantity may be written in", "[--json]",
     "Lists each kind of quantity the program reads, the unit a bare number is taken in, and\n"
     "every unit it may be written in.",
     units_command},
}};

constexpr std::array<Group, 2> groups{{
    {"the fish", {"species", "swim", "reach", "", "", "", "", ""}},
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
