#include <string>

#include "bafflewright/barrier.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

// a face's slope: a share, a percentage, one in so many, or upright
double face_slope(const std::optional<std::string>& word) {
    if (!word || text::lower(*word) == "upright") {
        return 2;
    }
    try {
        return hydraulics::parse_slope(*word);
    } catch (const InputError& e) {
        throw UsageError("--slope: " + e.detail() + ", or upright");
    }
}

}  // namespace

int barrier_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto drop = args.quantity("drop", units::Kind::length);
    double depth = args.quantity("depth", units::Kind::length).value_or(0.3);
    double slope = face_slope(args.option("slope"));
    double pool = args.quantity("pool", units::Kind::length).value_or(0);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,sea-trout,brown-trout,grayling,chub,dace,eel");
    auto name = args.option("name");
    args.finish(0, 0);
    if (!drop) {
        throw UsageError("give --drop, the fall over the structure");
    }
    barrier::Structure s{name.value_or("the structure"), *drop, depth, slope, pool};
    text::Table t({"fish", "passes", "band", "why"});
    json::Value list = json::Value::array();
    int blocked = 0;
    for (const species::Species* f : fish) {
        barrier::Score sc = barrier::score(s, *f, temperature);
        blocked += sc.passability == barrier::impassable ? 1 : 0;
        t.row({std::string(f->key), text::fixed(sc.passability, 1), barrier::band(sc.passability),
               sc.reason});
        json::Value r = json::Value::object();
        r.put("fish", std::string(f->key))
            .put("passability", sc.passability)
            .put("band", barrier::band(sc.passability))
            .put("reason", sc.reason);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("barrier");
        v.put("name", s.name)
            .put("drop_m", s.drop)
            .put("depth_m", s.depth)
            .put("upright", slope >= 1)
            .put("pool_m", s.pool)
            .put("temperature_c", temperature)
            .put("fish", list);
        io.out << v.str();
        return blocked ? findings : ok;
    }
    facts(io.out, {
                      {"structure", s.name},
                      {"fall", units::show(s.drop, units::Kind::length) + ", " +
                                   (slope >= 1 ? std::string("upright")
                                               : "a face at " + hydraulics::show_slope(slope))},
                      {"over the crest", units::show(s.depth, units::Kind::length)},
                      {"pool below", units::show(s.pool, units::Kind::length)},
                  });
    io.out << "\n" << t.str();
    return blocked ? findings : ok;
}

}  // namespace bw::cli
