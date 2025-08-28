#include <algorithm>
#include <cmath>
#include <optional>
#include <string>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/screen.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

using units::Kind;

double coefficient_option(Args& args, double fallback) {
    double c = args.number("coefficient").value_or(fallback);
    if (!(c > 0.2 && c <= 1)) {
        throw UsageError("--coefficient is a discharge coefficient from 0.2 to 1");
    }
    return c;
}

// each fish against a jet: whether its burst beats it at the temperature
json::Value fish_against(const std::vector<const species::Species*>& fish, double jet,
                         double temperature, text::Table& t, int& beaten) {
    json::Value list = json::Value::array();
    for (const species::Species* s : fish) {
        double burst = swim::burst_speed(*s, temperature);
        bool gets = burst > jet;
        beaten += gets ? 0 : 1;
        t.row({std::string(s->key), text::fixed(burst, 2), gets ? "gets through" : "held back"});
        json::Value r = json::Value::object();
        r.put("fish", std::string(s->key)).put("burst_m_per_s", burst).put("passes", gets);
        list.add(r);
    }
    return list;
}

}  // namespace

int weir_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double width = args.required("width", Kind::length);
    auto head = args.quantity("head", Kind::length);
    auto flow = args.quantity("flow", Kind::flow);
    auto below = args.quantity("below", Kind::length);
    double c = coefficient_option(args, 0.62);
    auto heads = args.option("heads");
    args.finish(0, 0);
    if (heads) {
        // a table of the flow over the weir at each of a list of heads
        if (head || flow || below) {
            throw UsageError("--heads gives a table of its own: no --head, --flow or --below");
        }
        text::Table t({"head m", "flow m3/s", "L/s a metre", "over the crest m/s"});
        json::Value list = json::Value::array();
        for (const std::string& w : text::split(*heads, ',')) {
            double h = 0;
            try {
                h = units::parse(w, Kind::length);
            } catch (const InputError& e) {
                throw UsageError("--heads: " + e.detail());
            }
            if (!(h > 0)) {
                throw UsageError("--heads are more than nothing");
            }
            double q = hydraulics::weir_flow(width, h, c);
            t.row({text::fixed(h, 3), text::fixed(q, 3), text::fixed(1000 * q / width, 0),
                   text::fixed(q / (width * h), 2)});
            json::Value v = json::Value::object();
            v.put("head_m", h).put("flow_m3_per_s", q);
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("weir");
            v.put("width_m", width).put("coefficient", c).put("heads", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    if (head.has_value() == flow.has_value()) {
        throw UsageError("give --head, to find the flow, or --flow, to find the head");
    }
    double h = head ? *head : hydraulics::weir_head(width, *flow, c);
    double free = hydraulics::weir_flow(width, h, c);
    double share = 1;
    if (below) {
        if (flow) {
            throw UsageError(
                "--below drowns a weir of known --head; it cannot be given with --flow");
        }
        share = hydraulics::submergence(h, *below);
    }
    double q = free * share;
    double speed = q / (width * h);
    if (as_json) {
        json::Value v = document("weir");
        v.put("width_m", width)
            .put("head_m", h)
            .put("coefficient", c)
            .put("free_flow_m3_per_s", free)
            .put("submergence", share)
            .put("flow_m3_per_s", q)
            .put("flow_per_metre_m2_per_s", q / width);
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"width", units::show(width, Kind::length)},
        {"head", units::show(h, Kind::length)},
        {"flow",
         units::show(q, Kind::flow) + " (" + text::fixed(1000 * q / width, 0) + " L/s a metre)"},
    };
    if (below) {
        rows.emplace_back("drowned to", text::fixed(100 * share, 1) + "% of its free flow");
    }
    rows.emplace_back("over the crest", units::show(speed, Kind::speed));
    facts(io.out, rows);
    return ok;
}

int slot_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double width = args.required("width", Kind::length);
    double depth = args.required("depth", Kind::length);
    double drop = args.required("drop", Kind::length);
    double c = coefficient_option(args, 0.75);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,brown-trout,grayling,chub,roach");
    args.finish(0, 0);
    double q = hydraulics::slot_flow(width, depth, drop, c);
    double jet = hydraulics::jet_speed(drop);
    text::Table t({"fish", "burst m/s", "the slot"});
    int held = 0;
    json::Value list = fish_against(fish, jet, temperature, t, held);
    if (as_json) {
        json::Value v = document("slot");
        v.put("width_m", width)
            .put("depth_m", depth)
            .put("drop_m", drop)
            .put("coefficient", c)
            .put("flow_m3_per_s", q)
            .put("jet_m_per_s", jet)
            .put("fish", list);
        io.out << v.str();
        return held ? findings : ok;
    }
    facts(io.out, {
                      {"slot", units::show(width, Kind::length) + " wide, " +
                                   units::show(depth, Kind::length) + " deep"},
                      {"drop", units::show(drop, Kind::length)},
                      {"flow", units::show(q, Kind::flow)},
                      {"jet", units::show(jet, Kind::speed)},
                  });
    io.out << "\n" << t.str();
    return held ? findings : ok;
}

int opening_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double area = args.required("area", Kind::area);
    double drop = args.required("drop", Kind::length);
    double c = coefficient_option(args, 0.65);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,brown-trout,grayling,chub,roach");
    args.finish(0, 0);
    double q = hydraulics::orifice_flow(area, drop, c);
    double jet = hydraulics::jet_speed(drop);
    text::Table t({"fish", "burst m/s", "the opening"});
    int held = 0;
    json::Value list = fish_against(fish, jet, temperature, t, held);
    // a fish needs room to swim through: three times its height across
    double side = std::sqrt(area);
    if (as_json) {
        json::Value v = document("opening");
        v.put("area_m2", area)
            .put("drop_m", drop)
            .put("coefficient", c)
            .put("flow_m3_per_s", q)
            .put("jet_m_per_s", jet)
            .put("fish", list);
        io.out << v.str();
        return held ? findings : ok;
    }
    facts(io.out, {
                      {"opening", units::show(area, Kind::area) + ", " + text::fixed(side, 2) +
                                      " m a side if square"},
                      {"drop", units::show(drop, Kind::length)},
                      {"flow", units::show(q, Kind::flow)},
                      {"jet", units::show(jet, Kind::speed)},
                  });
    io.out << "\n" << t.str();
    return held ? findings : ok;
}

namespace {

// the least pool, four long for every three wide, that is as long and wide as the fish need and
// takes in no more power than the calmest of them rests in
int pool_size(double depth, double flow, double drop,
              const std::vector<const species::Species*>& fish, bool as_json, Streams& io) {
    needs::Needs n = needs::of(fish);
    double volume = units::water * units::gravity * flow * drop / n.dissipation;
    double area = volume / depth;
    double length = std::max(std::sqrt(area * 4 / 3), n.pool_length);
    double width = std::max(length * 3 / 4, n.pool_width);
    length = std::max(length, area / width);
    // to the next five centimetres
    length = std::ceil(length * 20 - 1e-9) / 20;
    width = std::ceil(width * 20 - 1e-9) / 20;
    double power = hydraulics::dissipation(flow, drop, length * width * depth);
    if (as_json) {
        json::Value v = document("pool-size");
        v.put("length_m", length)
            .put("width_m", width)
            .put("depth_m", depth)
            .put("dissipation_w_per_m3", power)
            .put("limit_w_per_m3", n.dissipation);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"pool", units::show(length, Kind::length) + " long, " +
                           units::show(width, Kind::length) + " wide, " +
                           units::show(depth, Kind::length) + " deep"},
              {"takes in", units::show(power, Kind::dissipation) + ", " +
                               units::show(n.dissipation, Kind::dissipation) + " at most for " +
                               n.dissipation_by},
              {"at least", units::show(n.pool_length, Kind::length) + " by " +
                               units::show(n.pool_width, Kind::length) + " for " + n.pool_by},
          });
    return ok;
}

}  // namespace

int pool_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    if (args.flag("size")) {
        double depth = args.required("depth", Kind::length);
        double flow = args.required("flow", Kind::flow);
        double drop = args.required("drop", Kind::length);
        auto fish = fish_option(args, "salmon,grayling,barbel,roach");
        args.finish(0, 0);
        return pool_size(depth, flow, drop, fish, as_json, io);
    }
    double length = args.required("length", Kind::length);
    double width = args.required("width", Kind::length);
    double depth = args.required("depth", Kind::length);
    double flow = args.required("flow", Kind::flow);
    double drop = args.required("drop", Kind::length);
    auto fish = fish_option(args, "salmon,grayling,barbel,roach");
    args.finish(0, 0);
    double volume = length * width * depth;
    double power = hydraulics::dissipation(flow, drop, volume);
    text::Table t({"fish", "limit W/m3", "the pool"});
    json::Value list = json::Value::array();
    int over = 0;
    for (const species::Species* s : fish) {
        bool calm = power <= s->dissipation;
        over += calm ? 0 : 1;
        t.row({std::string(s->key), text::fixed(s->dissipation, 0),
               calm ? "calm enough" : "too rough"});
        json::Value r = json::Value::object();
        r.put("fish", std::string(s->key))
            .put("limit_w_per_m3", s->dissipation)
            .put("calm_enough", calm);
        list.add(r);
    }
    // the smallest pool every fish named can rest in
    double strictest = 1e9;
    for (const species::Species* s : fish) {
        strictest = std::min(strictest, s->dissipation);
    }
    double least_volume = units::water * units::gravity * flow * drop / strictest;
    if (as_json) {
        json::Value v = document("pool");
        v.put("volume_m3", volume)
            .put("flow_m3_per_s", flow)
            .put("drop_m", drop)
            .put("dissipation_w_per_m3", power)
            .put("least_volume_m3", least_volume)
            .put("fish", list);
        io.out << v.str();
        return over ? findings : ok;
    }
    facts(io.out, {
                      {"pool", units::show(volume, Kind::volume) + " of water"},
                      {"takes in", units::show(power, Kind::dissipation)},
                      {"least for all", units::show(least_volume, Kind::volume)},
                  });
    io.out << "\n" << t.str();
    return over ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {
namespace {

// young fish written as key:length, as salmon:12cm
std::vector<screen::Limit> young_fish(const std::string& words) {
    std::vector<screen::Limit> out;
    for (const std::string& w : text::split(words, ',')) {
        auto colon = w.find(':');
        if (colon == std::string::npos) {
            throw UsageError("--fish names young fish as key:length, as salmon:12cm, not " + w);
        }
        try {
            const species::Species& s = species::find(w.substr(0, colon));
            out.push_back(screen::limit(s, units::parse(w.substr(colon + 1), Kind::length)));
        } catch (const InputError& e) {
            throw UsageError("--fish: " + e.detail());
        }
    }
    if (out.empty()) {
        throw UsageError("--fish names one young fish or more");
    }
    return out;
}

}  // namespace

int screen_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    double flow = args.required("flow", Kind::flow);
    double depth = args.required("depth", Kind::length);
    auto limits = young_fish(args.option("fish").value_or("salmon:12cm,brown-trout:6cm,eel:7cm"));
    auto thickness = args.quantity("bars", Kind::length);
    double angle = args.number("angle").value_or(90);
    std::string shape_word = args.option("shape").value_or("rectangular");
    args.finish(0, 0);
    screen::Governing g = screen::strictest(limits);
    screen::Size size = screen::size_for(flow, g.approach, depth);
    std::optional<screen::Bars> bars;
    if (thickness) {
        try {
            // the gap rounded down to a whole half millimetre, as racks are made
            double gap = std::floor(g.gap * 2000) / 2000;
            bars = screen::Bars{gap, *thickness, screen::shape_named(shape_word), angle};
            screen::open_share(*bars);
        } catch (const InputError& e) {
            throw UsageError(e.detail());
        }
    }
    text::Table t({"fish", "length m", "approach m/s", "gap mm"});
    json::Value list = json::Value::array();
    for (const screen::Limit& l : limits) {
        t.row({std::string(l.fish->key), text::fixed(l.length, 3), text::fixed(l.approach, 3),
               text::fixed(1000 * l.gap, 1)});
        json::Value v = json::Value::object();
        v.put("fish", std::string(l.fish->key))
            .put("length_m", l.length)
            .put("approach_m_per_s", l.approach)
            .put("gap_m", l.gap);
        list.add(v);
    }
    // a leaning rack faces the flow with more of its area, the approach square to it the same
    double lean = bars ? 1 / std::sin(bars->angle * units::pi / 180) : 1;
    if (as_json) {
        json::Value v = document("screen");
        v.put("flow_m3_per_s", flow)
            .put("depth_m", depth)
            .put("approach_m_per_s", g.approach)
            .put("gap_m", g.gap)
            .put("area_m2", size.area * lean)
            .put("width_m", size.width * lean)
            .put("fish", list);
        if (bars) {
            v.put("bar_gap_m", bars->gap)
                .put("bar_thickness_m", bars->thickness)
                .put("bar_shape", screen::shape_name(bars->shape))
                .put("angle_degrees", bars->angle)
                .put("open_share", screen::open_share(*bars))
                .put("through_gaps_m_per_s", screen::through_gaps(*bars, g.approach))
                .put("head_loss_m", screen::head_loss(*bars, g.approach))
                .put("sweeping_m_per_s",
                     screen::sweeping(*bars, g.approach / std::sin(bars->angle * units::pi / 180)));
        }
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"intake", units::show(flow, Kind::flow) + ", " +
                                     units::show(depth, Kind::length) + " deep at the screen"},
                      {"approach", "at most " + units::show(g.approach, Kind::speed) + ", for " +
                                       std::string(g.approach_by->key)},
                      {"gaps", "at most " + text::fixed(1000 * g.gap, 1) + " mm, for " +
                                   std::string(g.gap_by->key)},
                      {"screen", units::show(size.area * lean, Kind::area) + " wetted, " +
                                     units::show(size.width * lean, Kind::length) + " wide"},
                  });
    if (bars) {
        double along = g.approach / std::sin(bars->angle * units::pi / 180);
        std::vector<std::pair<std::string, std::string>> rows{
            {"bars", text::fixed(1000 * bars->thickness, 1) + " mm " +
                         screen::shape_name(bars->shape) + " with " +
                         text::fixed(1000 * bars->gap, 1) + " mm gaps"},
            {"open", text::fixed(100 * screen::open_share(*bars), 0) + "% of the rack"},
            {"through the gaps", units::show(screen::through_gaps(*bars, g.approach), Kind::speed)},
            {"head lost", text::fixed(1000 * screen::head_loss(*bars, g.approach), 1) + " mm"},
        };
        if (bars->angle < 90) {
            rows.emplace_back("sweeping", units::show(screen::sweeping(*bars, along), Kind::speed) +
                                              " along the rack at " + text::fixed(bars->angle, 0) +
                                              " degrees");
        }
        io.out << "\n";
        facts(io.out, rows);
    }
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli
