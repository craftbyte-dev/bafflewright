#include <string>

#include "bafflewright/design.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

using units::Kind;

std::string m(double v) {
    return units::show(v, Kind::length);
}

std::string level(double v) {
    return text::fixed(v, 3) + " m";
}

}  // namespace

design::Range site_range(const site::File& f, const std::vector<const species::Species*>& fish,
                         double low, double high) {
    if (f.site.flows_path.empty()) {
        throw InputError(
            "the site file names no flow record, so the flows a pass must work over "
            "are not known");
    }
    flows::Record record = flows::load(f.site.flows_path);
    return design::operating_range(f.site, record, species::months_of(fish), low, high);
}

int vslot_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_ini = args.flag("ini");
    auto fish_word = args.option("fish");
    double low = 1 - percent(args, "low", 0.05);
    double high = percent(args, "high", 0.10);
    std::vector<std::string> words = args.finish(1, 1, "the site file");
    site::File f = site::load(words[0]);
    std::vector<const species::Species*> fish = f.site.fish;
    if (fish_word) {
        try {
            fish = species::list(*fish_word);
        } catch (const InputError& e) {
            throw UsageError("--fish: " + e.detail());
        }
    }
    if (!(low > high)) {
        throw UsageError("--low is the share of days under the low flow, --high over the high");
    }
    design::Range r = site_range(f, fish, low, high);
    needs::Needs n = needs::of(fish);
    double headwater = f.site.headwater(r.head_most_at);
    design::SlotPass p = design::vertical_slot(n, r.head_most, headwater);
    if (as_ini) {
        io.out << "[pass]\n"
               << "type = vertical-slot\n"
               << "slots = " << p.slots << "\n"
               << "slot = " << text::fixed(p.slot, 2) << "\n"
               << "pool_length = " << text::fixed(p.pool_length, 2) << "\n"
               << "pool_width = " << text::fixed(p.pool_width, 2) << "\n"
               << "exit_floor = " << text::fixed(p.exit_floor, 3) << "\n"
               << "entrance_floor = " << text::fixed(p.entrance_floor, 3) << "\n";
        return ok;
    }
    if (as_json) {
        json::Value v = document("vertical-slot");
        v.put("site", f.site.name)
            .put("low_flow_m3_per_s", r.low_flow)
            .put("high_flow_m3_per_s", r.high_flow)
            .put("head_m", r.head_most)
            .put("slots", p.slots)
            .put("pools", p.pools)
            .put("drop_m", p.drop)
            .put("slot_m", p.slot)
            .put("depth_m", p.depth)
            .put("flow_m3_per_s", p.flow)
            .put("jet_m_per_s", p.jet)
            .put("pool_length_m", p.pool_length)
            .put("pool_width_m", p.pool_width)
            .put("dissipation_w_per_m3", p.dissipation)
            .put("exit_floor_m", p.exit_floor)
            .put("entrance_floor_m", p.entrance_floor)
            .put("length_m", p.length)
            .put("slope", p.slope);
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"site", f.site.name},
                      {"fish run", species::months(r.months)},
                      {"flows", units::show(r.low_flow, Kind::flow) + " to " +
                                    units::show(r.high_flow, Kind::flow)},
                      {"head", m(r.head_least) + " to " + m(r.head_most)},
                      {"", ""},
                      {"slots", std::to_string(p.slots) + ", each dropping " + m(p.drop)},
                      {"pools", std::to_string(p.pools) + ", " + m(p.pool_length) + " long and " +
                                    m(p.pool_width) + " wide"},
                      {"slot", m(p.slot) + " wide, " + m(p.depth) + " of water at the design flow"},
                      {"flow", units::show(p.flow, Kind::flow)},
                      {"jet", units::show(p.jet, Kind::speed)},
                      {"power", units::show(p.dissipation, Kind::dissipation) + ", " +
                                    units::show(n.dissipation, Kind::dissipation) +
                                    " at most for " + n.dissipation_by},
                      {"exit floor", level(p.exit_floor)},
                      {"entrance floor", level(p.entrance_floor)},
                      {"length", m(p.length) + " at " + hydraulics::show_slope(p.slope)},
                  });
    return ok;
}

}  // namespace bw::cli
