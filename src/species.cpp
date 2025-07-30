#include "bafflewright/species.hpp"

#include <array>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"

namespace bw::species {
namespace {

// months as bits, January first
constexpr unsigned jan = 1u << 0;
constexpr unsigned feb = 1u << 1;
constexpr unsigned mar = 1u << 2;
constexpr unsigned apr = 1u << 3;
constexpr unsigned may = 1u << 4;
constexpr unsigned jun = 1u << 5;
constexpr unsigned jul = 1u << 6;
constexpr unsigned aug = 1u << 7;
constexpr unsigned sep = 1u << 8;
constexpr unsigned oct = 1u << 9;
constexpr unsigned nov = 1u << 10;
constexpr unsigned dec = 1u << 11;

using enum Group;
using enum Mode;

// Design lengths are large migrating adults. Steps and pool powers follow the usual European
// guidance for the river zone each fish leads: 0.20 m and 200 W/m3 in the trout and salmon
// reaches, 0.13 m to 0.15 m and 150 W/m3 among the barbel, 0.10 m and 100 W/m3 for the still
// water fish, the shads and the small fish of the bed. Endurance is the sprint mode of fatigue
// curves, fitted for each guild through two points: the cruising speed it holds for 200 minutes
// and the speed it holds for ten seconds, eels and lampreys the weakest for their length.
constexpr std::array<Species, 21> table{{
    {"salmon", "Atlantic salmon", "Salmo salar", salmonid, 0.90, 0.22, 0.11, subcarangiform, true,
     0.20, 200, 11.75, -1.18, apr | may | jun | jul | aug | sep | oct | nov | dec},
    {"sea-trout", "sea trout", "Salmo trutta", salmonid, 0.65, 0.22, 0.11, subcarangiform, true,
     0.20, 200, 11.75, -1.18, jun | jul | aug | sep | oct | nov | dec},
    {"brown-trout", "brown trout", "Salmo trutta fario", salmonid, 0.40, 0.22, 0.11, subcarangiform,
     true, 0.20, 200, 11.75, -1.18, sep | oct | nov | dec},
    {"grayling", "grayling", "Thymallus thymallus", rheophilic, 0.45, 0.20, 0.10, subcarangiform,
     false, 0.15, 150, 11.84, -1.36, mar | apr | may},
    {"barbel", "barbel", "Barbus barbus", rheophilic, 0.60, 0.18, 0.12, subcarangiform, false, 0.13,
     150, 11.84, -1.36, apr | may | jun},
    {"chub", "chub", "Squalius cephalus", rheophilic, 0.50, 0.22, 0.12, subcarangiform, false, 0.13,
     150, 11.84, -1.36, apr | may | jun},
    {"dace", "dace", "Leuciscus leuciscus", rheophilic, 0.25, 0.22, 0.10, subcarangiform, false,
     0.13, 150, 11.84, -1.36, feb | mar | apr},
    {"nase", "nase", "Chondrostoma nasus", rheophilic, 0.50, 0.22, 0.11, subcarangiform, false,
     0.13, 150, 11.84, -1.36, mar | apr | may},
    {"roach", "roach", "Rutilus rutilus", limnophilic, 0.30, 0.30, 0.11, subcarangiform, false,
     0.10, 100, 11.75, -1.58, mar | apr | may},
    {"bream", "common bream", "Abramis brama", limnophilic, 0.60, 0.35, 0.10, subcarangiform, false,
     0.10, 100, 11.75, -1.58, apr | may | jun},
    {"pike", "pike", "Esox lucius", limnophilic, 0.90, 0.16, 0.12, subcarangiform, false, 0.10, 100,
     11.75, -1.58, feb | mar | apr},
    {"perch", "perch", "Perca fluviatilis", limnophilic, 0.30, 0.30, 0.13, subcarangiform, false,
     0.10, 100, 11.75, -1.58, mar | apr | may},
    {"eel", "European eel", "Anguilla anguilla", eel, 0.15, 0.06, 0.06, anguilliform, false, 0.05,
     100, 12.43, -2.03, apr | may | jun | jul | aug | sep},
    {"river-lamprey", "river lamprey", "Lampetra fluviatilis", lamprey, 0.35, 0.08, 0.08,
     anguilliform, false, 0.10, 100, 11.97, -2.15, oct | nov | dec | jan | feb | mar},
    {"sea-lamprey", "sea lamprey", "Petromyzon marinus", lamprey, 0.80, 0.09, 0.09, anguilliform,
     false, 0.15, 150, 11.97, -2.15, apr | may | jun},
    {"twaite-shad", "twaite shad", "Alosa fallax", shad, 0.40, 0.26, 0.10, subcarangiform, false,
     0.10, 100, 12.23, -1.42, apr | may | jun},
    {"allis-shad", "allis shad", "Alosa alosa", shad, 0.60, 0.25, 0.10, subcarangiform, false, 0.10,
     100, 12.23, -1.42, apr | may | jun},
    {"smelt", "smelt", "Osmerus eperlanus", small, 0.20, 0.15, 0.08, subcarangiform, false, 0.08,
     100, 11.75, -2.36, feb | mar | apr},
    {"flounder", "flounder", "Platichthys flesus", small, 0.30, 0.40, 0.08, subcarangiform, false,
     0.08, 100, 11.75, -2.36, mar | apr | may | jun | jul},
    {"brook-lamprey", "brook lamprey", "Lampetra planeri", lamprey, 0.18, 0.08, 0.08, anguilliform,
     false, 0.08, 100, 11.97, -2.15, mar | apr | may},
    {"bullhead", "bullhead", "Cottus gobio", small, 0.10, 0.18, 0.16, subcarangiform, false, 0.05,
     100, 11.75, -2.36, mar | apr | may},
}};

constexpr std::array<const char*, 12> month_names{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

}  // namespace

std::span<const Species> all() {
    return table;
}

const Species& find(std::string_view key) {
    std::string k = text::lower(text::trim(key));
    std::vector<std::string> keys;
    for (const Species& s : table) {
        if (s.key == k) {
            return s;
        }
        keys.emplace_back(s.key);
    }
    auto near = text::nearest(k, keys);
    throw InputError("no fish " + std::string(text::trim(key)) +
                     (near ? "; did you mean " + *near + "?" : "; see bafflewright species"));
}

std::vector<const Species*> list(std::string_view keys) {
    std::vector<const Species*> out;
    for (const std::string& k : text::split(keys, ',')) {
        const Species* s = &find(k);
        for (const Species* seen : out) {
            if (seen == s) {
                throw InputError(std::string(s->key) + " is named twice");
            }
        }
        out.push_back(s);
    }
    if (out.empty()) {
        throw InputError("name at least one fish");
    }
    return out;
}

const char* group_name(Group group) {
    constexpr std::array<const char*, 7> names{"salmonid", "rheophilic", "limnophilic", "eel",
                                               "lamprey",  "shad",       "small"};
    return names[static_cast<std::size_t>(group)];
}

const char* mode_name(Mode mode) {
    return mode == Mode::anguilliform ? "anguilliform" : "subcarangiform";
}

bool migrates(const Species& s, int month) {
    if (month < 1 || month > 12) {
        throw InputError("a month is from 1 to 12, not " + std::to_string(month));
    }
    return (s.months >> (month - 1)) & 1u;
}

std::string months(unsigned mask) {
    mask &= 0xFFFu;
    if (mask == 0xFFFu) {
        return "all year";
    }
    if (mask == 0) {
        return "no month";
    }
    // runs read in calendar order, but one over the new year is read from where it starts
    int start = 11;
    if ((mask >> 11) & 1u) {
        start = 0;
        while ((mask >> start) & 1u) {
            ++start;
        }
    }
    std::string out;
    int run_from = -1;
    for (int i = 1; i <= 12; ++i) {
        int m = (start + i) % 12;
        bool in = (mask >> m) & 1u;
        if (in && run_from < 0) {
            run_from = m;
        }
        int next = (m + 1) % 12;
        if (in && !((mask >> next) & 1u)) {
            out += out.empty() ? "" : ", ";
            out += month_names[static_cast<std::size_t>(run_from)];
            if (run_from != m) {
                out += std::string(" to ") + month_names[static_cast<std::size_t>(m)];
            }
            run_from = -1;
        }
    }
    return out;
}

unsigned months_of(const std::vector<const Species*>& fish) {
    unsigned mask = 0;
    for (const Species* s : fish) {
        mask |= s->months;
    }
    return mask;
}

}  // namespace bw::species
