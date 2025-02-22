#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace bw::species {

/// How a fish swims: by its tail and the back of its body, as a trout does, or by waves down its
/// whole length, as an eel or a lamprey does. The second swims slower for its length and does
/// not leap.
enum class Mode { subcarangiform, anguilliform };

/// The guild a fish belongs to for passage: what a pass is designed around when more than one
/// kind of fish must use it.
enum class Group { salmonid, rheophilic, limnophilic, eel, lamprey, shad, small };

/// A fish as a pass is designed for it. Lengths are of a large adult on its migration, the one a
/// pass must still let through; heights and widths are shares of that length.
struct Species {
    std::string_view key;
    std::string_view name;
    std::string_view latin;
    Group group;
    /// The design length, m.
    double length;
    /// The body's depth and its thickness, as shares of its length.
    double height;
    double width;
    Mode mode;
    /// Whether it jumps a fall, as a salmon does, rather than swimming through.
    bool leaps;
    /// The largest step in water level between pools it passes without trouble, m.
    double drop;
    /// The most power a pool's water may take in for it to rest and find its way, W/m3.
    double dissipation;
    /// Its sprint endurance: the time it holds a speed U is exp(a + b U / L) seconds, U / L in
    /// body lengths a second.
    double endurance_a;
    double endurance_b;
    /// The months it migrates in, bit 0 for January.
    unsigned months;
};

/// Every fish the program knows, in the order it lists them.
std::span<const Species> all();

/// The fish with a key, as "salmon"; an InputError naming the nearest key when it is not one.
const Species& find(std::string_view key);

/// The fish named by a list of keys separated by commas, each once.
std::vector<const Species*> list(std::string_view keys);

/// The name of a group, as "salmonid".
const char* group_name(Group group);

/// The name of a swimming mode.
const char* mode_name(Mode mode);

/// Whether a fish migrates in a month, 1 for January.
bool migrates(const Species& s, int month);

/// The months of a mask as runs, as "Apr to Jun, Oct to Dec"; "all year" for all twelve.
std::string months(unsigned mask);

/// The mask of months a fish of any of these migrates in.
unsigned months_of(const std::vector<const Species*>& fish);

}  // namespace bw::species
