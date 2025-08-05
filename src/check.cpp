#include "bafflewright/check.hpp"

#include <array>

#include "bafflewright/design.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/text.hpp"

namespace bw::check {
namespace {

constexpr std::array<Rule, 11> table{{
    {"step", "no step between pools is larger than the weakest fish climbs"},
    {"slot", "the slots or notches are as wide as the largest fish needs"},
    {"pools", "the pools are as long and wide as the largest fish needs"},
    {"exit", "the exit's sill lies under the water above the weir at the season's low flow"},
    {"entrance", "the last sill lies under the water below the weir at the season's low flow"},
    {"crest", "the weir's crest stands above the water below it at the season's low flow"},
    {"record", "the flow record holds a whole year of days"},
    {"season", "the flow record holds days in every month the fish run"},
    {"head", "the pass climbs the head the weir holds at the season's low flow"},
    {"attraction", "the pass takes a hundredth of the river or more at the season's median flow"},
    {"power", "the pools are calm enough for every fish at the season's high flow"},
}};

std::string m(double v) {
    return text::fixed(v, 3) + " m";
}

}  // namespace

std::span<const Rule> rules() {
    return table;
}

std::vector<Finding> run(const site::Site& s, const pass::Pass& p,
                         const std::optional<flows::Record>& record) {
    std::vector<Finding> out;
    needs::Needs n = needs::of(s.fish);
    // a bypass has no steps, slots or pools to check
    if (!p.open() && p.step() > n.drop + 1e-3) {
        out.push_back({"step", "the pass steps " + m(p.step()) + " at each slot; " + n.drop_by +
                                   " climbs " + m(n.drop)});
    }
    if (!p.open() && p.slot < n.slot - 1e-3) {
        out.push_back(
            {"slot", "the slots are " + m(p.slot) + " wide; " + n.slot_by + " needs " + m(n.slot)});
    }
    if (!p.open() && (p.pool_length < n.pool_length - 1e-3 || p.pool_width < n.pool_width - 1e-3)) {
        out.push_back({"pools", "the pools are " + m(p.pool_length) + " by " + m(p.pool_width) +
                                    "; " + n.pool_by + " needs " + m(n.pool_length) + " by " +
                                    m(n.pool_width)});
    }
    if (!record) {
        return out;
    }
    if (record->span() < 365) {
        out.push_back({"record", "the flow record spans " + std::to_string(record->span()) +
                                     " days, less than a year"});
    }
    unsigned mask = species::months_of(s.fish);
    unsigned held = 0;
    for (const flows::Day& d : record->days()) {
        held |= 1u << (d.date.month - 1);
    }
    if ((mask & ~held) != 0) {
        out.push_back({"season", "the flow record has no day in " + species::months(mask & ~held) +
                                     ", when fish run"});
    }
    if ((mask & held) == 0) {
        return out;
    }
    double low = record->months(mask & held).exceeded(0.95);
    double above = s.headwater(low);
    double below = s.tailwater(low);
    if (p.sill(0) >= above) {
        out.push_back({"exit", "the exit's sill, " + m(p.sill(0)) +
                                   ", is above the water over the weir at the low flow, " +
                                   m(above)});
    }
    if (p.sill(p.slots - 1) >= below) {
        out.push_back({"entrance", "the last sill, " + m(p.sill(p.slots - 1)) +
                                       ", is above the water below the weir at the low flow, " +
                                       m(below) + ": fish must leap into the pass"});
    }
    if (s.weir.crest <= below) {
        out.push_back({"crest", "the water below, " + m(below) + ", stands over the crest, " +
                                    m(s.weir.crest) + ", even at the low flow"});
    }
    flows::Record season = record->months(mask & held);
    double median = season.exceeded(0.5);
    profile::Profile at_median = profile::at(s, p, median);
    if (!at_median.drowned && at_median.flow + p.attraction < 0.01 * median) {
        out.push_back({"attraction", "the pass takes " + text::fixed(at_median.flow, 3) +
                                         " m3/s of the river's " + text::fixed(median, 3) +
                                         " m3/s at the median flow"});
    }
    profile::Profile at_high = profile::at(s, p, season.exceeded(0.10));
    if (!at_high.baffled && at_high.most_dissipation() > n.dissipation) {
        out.push_back({"power", "the roughest pool takes in " +
                                    text::fixed(at_high.most_dissipation(), 0) +
                                    " W/m3 at the high flow; " + n.dissipation_by + " rests in " +
                                    text::fixed(n.dissipation, 0)});
    }
    double climbs = p.climbs();
    if (climbs + 1e-3 < above - below) {
        out.push_back({"head", "the pass climbs " + m(climbs) + " but the weir holds " +
                                   m(above - below) + " at the low flow"});
    }
    return out;
}

}  // namespace bw::check
