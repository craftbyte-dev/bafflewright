// Properties the models must keep whatever they are given, checked over random inputs: a weir's
// head and flow are each other's inverse, more water above a pass sends more through it, a fish
// gets less far up faster water, an eased barrier never makes a river less connected, and the
// exact choice of barriers is never worse than the greedy one.
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/barrier.hpp"
#include "bafflewright/culvert.hpp"
#include "bafflewright/design.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/ini.hpp"
#include "bafflewright/lock.hpp"
#include "bafflewright/needs.hpp"
#include "bafflewright/network.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/screen.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/telemetry.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

using Catch::Matchers::WithinRel;
namespace sp = bw::species;

namespace {

std::mt19937 engine(50613);

double uniform(double lo, double hi) {
    return std::uniform_real_distribution<double>(lo, hi)(engine);
}

}  // namespace

TEST_CASE("a weir's head and flow undo each other") {
    for (int i = 0; i < 200; ++i) {
        double width = uniform(0.2, 40);
        double head = uniform(0.001, 2);
        double c = uniform(0.3, 0.9);
        double q = bw::hydraulics::weir_flow(width, head, c);
        CHECK_THAT(bw::hydraulics::weir_head(width, q, c), WithinRel(head, 1e-9));
    }
}

TEST_CASE("more water above a pass sends more through it, and the levels fall slot by slot") {
    for (int i = 0; i < 60; ++i) {
        int slots = std::uniform_int_distribution<int>(2, 30)(engine);
        double step = uniform(0.05, 0.25);
        bool weirs = i % 2 == 1;
        bw::pass::Pass p{weirs ? bw::pass::Type::pool_weir : bw::pass::Type::vertical_slot,
                         slots,
                         uniform(0.15, 0.5),
                         uniform(1.5, 4),
                         uniform(1.2, 3),
                         20,
                         20 - (slots - 1) * step,
                         weirs ? 0.62 : 0.75,
                         weirs ? 1.0 : 0.0,
                         std::nullopt,
                         std::nullopt,
                         1,
                         0};
        double tail = p.sill(slots - 1) + uniform(-0.5, 0.4);
        double low = 20 + uniform(0.05, 0.4);
        double high = low + uniform(0.05, 0.4);
        bw::profile::Profile a = bw::profile::through(p, low, tail);
        bw::profile::Profile b = bw::profile::through(p, high, tail);
        INFO("slots " << slots << " step " << step << (weirs ? " weirs" : " slots"));
        CHECK(b.flow >= a.flow);
        for (const bw::profile::Profile* f : {&a, &b}) {
            double level = f->headwater;
            for (const bw::profile::Slot& s : f->slots) {
                CHECK(s.above <= level + 1e-6);
                CHECK(s.below <= s.above + 1e-9);
                level = s.below;
            }
        }
    }
}

TEST_CASE("a fish gets less far up faster water, and the fastest water it gets up agrees") {
    for (const sp::Species& s : sp::all()) {
        double t = uniform(2, 25);
        double previous = std::numeric_limits<double>::infinity();
        double burst = bw::swim::burst_speed(s, t);
        for (int k = 1; k <= 10; ++k) {
            bw::swim::Ascent a = bw::swim::best_ascent(s, burst * k / 10.5, t);
            double d = a.unlimited ? std::numeric_limits<double>::infinity() : a.distance;
            INFO(s.key << " at " << t << " C");
            CHECK(d <= previous);
            previous = d;
        }
        double v = bw::swim::fastest_water(s, 5, t);
        CHECK(v <= burst);
        bw::swim::Ascent at = bw::swim::best_ascent(s, v, t);
        CHECK((at.unlimited || at.distance >= 5 * (1 - 1e-6)));
    }
}

TEST_CASE("a rating fitted to gaugings off a rating finds it again") {
    for (int i = 0; i < 30; ++i) {
        bw::rating::Power truth{uniform(5, 50), uniform(1, 20), uniform(1.2, 2.5)};
        std::vector<bw::rating::Gauging> g;
        for (double q : {0.3, 0.8, 1.5, 3.0, 6.0, 12.0, 25.0}) {
            g.push_back({truth.level(q), q});
        }
        bw::rating::Fit f = bw::rating::fit(g, truth.datum);
        CHECK_THAT(f.rating.a, WithinRel(truth.a, 1e-6));
        CHECK_THAT(f.rating.b, WithinRel(truth.b, 1e-6));
    }
}

TEST_CASE("the flow exceeded falls as the share of days rises") {
    std::vector<bw::flows::Day> days;
    long start = bw::date::Date{2020, 1, 1}.serial();
    for (long d = 0; d < 500; ++d) {
        days.push_back({bw::date::from_serial(start + d), uniform(0, 30)});
    }
    bw::flows::Record r(days);
    double previous = r.exceeded(0);
    for (int k = 1; k <= 100; ++k) {
        double q = r.exceeded(k / 100.0);
        CHECK(q <= previous);
        previous = q;
    }
}

TEST_CASE("easing barriers never makes a river less connected, and every set beats greed") {
    for (int i = 0; i < 25; ++i) {
        int n = std::uniform_int_distribution<int>(2, 8)(engine);
        std::string csv =
            "reach,parent,length,drop,cost\nr0,-," + std::to_string(uniform(100, 900)) + ",,\n";
        for (int k = 1; k < n; ++k) {
            int parent = std::uniform_int_distribution<int>(0, k - 1)(engine);
            csv += "r" + std::to_string(k) + ",r" + std::to_string(parent) + "," +
                   std::to_string(uniform(100, 900)) + ",0.5," + std::to_string(uniform(10, 100)) +
                   "\n";
        }
        bw::network::Network net = bw::network::read(bw::csv::parse(csv));
        std::vector<double> pass(static_cast<std::size_t>(n));
        for (double& p : pass) {
            p = uniform(0, 1);
        }
        pass[net.mouth()] = 1;
        std::vector<std::vector<double>> fish{pass};
        double before = net.diadromous(pass);
        CHECK(before >= 0);
        CHECK(before <= 100 + 1e-9);
        CHECK(net.potamodromous(pass) <= 100 + 1e-9);
        for (std::size_t k = 0; k < pass.size(); ++k) {
            CHECK(bw::network::worth(net, fish, {k}, 1) >= before - 1e-9);
        }
        double budget = uniform(0, 250);
        bw::network::Plan g = bw::network::greedy(net, fish, budget, 1);
        bw::network::Plan e = bw::network::exact(net, fish, budget, 1);
        CHECK(g.cost <= budget + 1e-9);
        CHECK(e.cost <= budget + 1e-9);
        CHECK(e.after >= g.after - 1e-9);
    }
}

TEST_CASE("a bypass runs deeper and faster with more water above it") {
    for (int i = 0; i < 50; ++i) {
        bw::pass::Pass p{};
        p.type = bw::pass::Type::bypass;
        p.slots = 2;
        p.channel = bw::bypass::Channel{uniform(0.3, 3), uniform(0, 3), uniform(0.002, 0.05),
                                        uniform(0.025, 0.08)};
        p.exit_floor = 20;
        p.entrance_floor = 20 - uniform(0.5, 3);
        double tail = p.entrance_floor + uniform(0, 0.5);
        double low = 20 + uniform(0.05, 0.5);
        double high = low + uniform(0.01, 0.5);
        bw::profile::Profile a = bw::profile::through(p, low, tail);
        bw::profile::Profile b = bw::profile::through(p, high, tail);
        CHECK(b.flow > a.flow);
        CHECK(b.slots.front().jet >= a.slots.front().jet);
        CHECK(b.least_depth() > a.least_depth());
        // and its water never stands deeper than the water above stands over its inlet
        CHECK(a.least_depth() <= low - p.exit_floor + 1e-12);
    }
}

TEST_CASE("a spate never ends before it starts, and lies within the record") {
    std::vector<bw::flows::Day> days;
    long start = bw::date::Date{2021, 1, 1}.serial();
    double q = 2;
    for (long d = 0; d < 700; ++d) {
        q = 0.8 * q + 0.4 + (uniform(0, 1) < 0.05 ? uniform(5, 30) : 0);
        days.push_back({bw::date::from_serial(start + d), q});
    }
    bw::flows::Record r(days);
    auto spates = bw::flows::spates(r);
    CHECK_FALSE(spates.empty());
    for (std::size_t i = 0; i < spates.size(); ++i) {
        const auto& s = spates[i];
        CHECK(s.start <= s.peak);
        CHECK(s.peak <= s.end);
        CHECK(s.most > s.base);
        if (i > 0) {
            CHECK(spates[i - 1].end < s.start);
        }
    }
    double bfi = bw::flows::base_flow_index(r);
    CHECK(bfi > 0);
    CHECK(bfi <= 1);
}

TEST_CASE("a screen's head loss grows with the approach and shrinks with wider gaps") {
    for (int i = 0; i < 100; ++i) {
        bw::screen::Bars b{uniform(0.002, 0.05), uniform(0.002, 0.02),
                           static_cast<bw::screen::Shape>(i % 4), uniform(10, 90)};
        double v = uniform(0.05, 1);
        double loss = bw::screen::head_loss(b, v);
        CHECK(bw::screen::head_loss(b, v * 1.1) > loss);
        bw::screen::Bars wider = b;
        wider.gap *= 1.5;
        CHECK(bw::screen::head_loss(wider, v) < loss);
        CHECK(bw::screen::open_share(b) > 0);
        CHECK(bw::screen::open_share(b) < 1);
    }
}

TEST_CASE("a lock fills slower for a higher head and lifts fewer fish a day for it") {
    for (int i = 0; i < 100; ++i) {
        bw::lock::Chamber c{uniform(5, 60), uniform(0.5, 3), uniform(1, 30), uniform(0.05, 1)};
        bw::lock::Chamber higher = c;
        higher.head *= 1.5;
        CHECK(bw::lock::fill_time(higher) > bw::lock::fill_time(c));
        double attract = uniform(0, 3600);
        double exit = uniform(0, 1800);
        auto slow = bw::lock::cycle(higher, attract, exit);
        auto quick = bw::lock::cycle(c, attract, exit);
        CHECK(bw::lock::capacity(higher, slow, 2) <= bw::lock::capacity(c, quick, 2));
    }
}

TEST_CASE("a culvert's water runs faster and shallower on a steeper barrel") {
    for (int i = 0; i < 100; ++i) {
        bw::culvert::Box b{uniform(5, 60), uniform(0.6, 4), uniform(0.001, 0.03), 0.015, 0, 1};
        double q = uniform(0.1, 5);
        bw::culvert::Box steeper = b;
        steeper.slope *= 2;
        CHECK(bw::culvert::depth(steeper, q) < bw::culvert::depth(b, q));
    }
}

TEST_CASE("a Denil channel passes more with deeper water above it") {
    for (int i = 0; i < 60; ++i) {
        bw::pass::Pass p{};
        p.type = bw::pass::Type::denil;
        p.baffles = bw::denil::Channel{uniform(0.05, 0.25), uniform(0.3, 1), 0.5};
        p.flights = std::uniform_int_distribution<int>(1, 5)(engine);
        p.exit_floor = 20;
        p.entrance_floor = 20 - uniform(0.5, 4);
        p.pool_width = p.baffles->opening / 0.6;
        double low = 20 + uniform(0.1, 0.6);
        double high = low + uniform(0.01, 0.4);
        bw::profile::Profile a = bw::profile::through(p, low, p.entrance_floor);
        bw::profile::Profile b = bw::profile::through(p, high, p.entrance_floor);
        CHECK(b.flow > a.flow);
        CHECK(a.baffled);
        CHECK_THAT(a.run * p.flights, WithinRel(p.length(), 1e-12));
    }
}

TEST_CASE("another fish never asks less of a pass") {
    auto all = sp::all();
    for (int i = 0; i < 100; ++i) {
        std::vector<const sp::Species*> fish;
        std::size_t n = std::uniform_int_distribution<std::size_t>(1, 5)(engine);
        for (std::size_t k = 0; k < n; ++k) {
            const sp::Species* s =
                &all[std::uniform_int_distribution<std::size_t>(0, all.size() - 1)(engine)];
            if (std::find(fish.begin(), fish.end(), s) == fish.end()) {
                fish.push_back(s);
            }
        }
        bw::needs::Needs before = bw::needs::of(fish);
        fish.push_back(&all[std::uniform_int_distribution<std::size_t>(0, all.size() - 1)(engine)]);
        bw::needs::Needs after = bw::needs::of(fish);
        CHECK(after.drop <= before.drop);
        CHECK(after.dissipation <= before.dissipation);
        CHECK(after.slot >= before.slot);
        CHECK(after.pool_length >= before.pool_length);
        CHECK(after.depth >= before.depth);
    }
}

TEST_CASE("the share still below the top only falls, and stays a share") {
    for (int i = 0; i < 40; ++i) {
        std::vector<bw::telemetry::Track> tracks;
        int n = std::uniform_int_distribution<int>(1, 40)(engine);
        for (int k = 0; k < n; ++k) {
            bw::telemetry::Time came = static_cast<bw::telemetry::Time>(uniform(0, 1e6));
            bw::telemetry::Track t{"T" + std::to_string(k), came, std::nullopt, std::nullopt,
                                   came + static_cast<bw::telemetry::Time>(uniform(0, 2e5))};
            if (uniform(0, 1) < 0.7) {
                t.entered = t.last;
                t.exited = t.last;
            }
            tracks.push_back(t);
        }
        double previous = 1;
        for (const auto& s : bw::telemetry::kaplan_meier(tracks)) {
            CHECK(s.below <= previous);
            CHECK(s.below >= 0);
            previous = s.below;
        }
        std::vector<double> v;
        for (int k = 0; k < n; ++k) {
            v.push_back(uniform(-5, 5));
        }
        CHECK(bw::telemetry::quantile(v, 0.25) <= bw::telemetry::quantile(v, 0.75));
    }
}

TEST_CASE("every barrier passing all fish makes a river wholly connected") {
    for (int i = 0; i < 20; ++i) {
        int n = std::uniform_int_distribution<int>(1, 10)(engine);
        std::string csv = "reach,parent,length\nr0,-,500\n";
        for (int k = 1; k < n; ++k) {
            csv += "r" + std::to_string(k) + ",r" +
                   std::to_string(std::uniform_int_distribution<int>(0, k - 1)(engine)) + "," +
                   std::to_string(uniform(50, 2000)) + "\n";
        }
        bw::network::Network net = bw::network::read(bw::csv::parse(csv));
        std::vector<double> open(static_cast<std::size_t>(n), 1.0);
        CHECK_THAT(net.diadromous(open), WithinRel(100, 1e-9));
        CHECK_THAT(net.potamodromous(open), WithinRel(100, 1e-9));
    }
}

TEST_CASE("any pass written as a section reads back as the same pass") {
    for (int i = 0; i < 200; ++i) {
        bw::pass::Pass p{};
        p.type = static_cast<bw::pass::Type>(i % 4);
        p.exit_floor = std::round(uniform(5, 50) * 1000) / 1000;
        p.entrance_floor = p.exit_floor - std::round(uniform(0.5, 4) * 1000) / 1000;
        p.attraction = i % 3 == 0 ? std::round(uniform(0.01, 0.5) * 1000) / 1000 : 0;
        p.flights = 1;
        if (p.type == bw::pass::Type::bypass) {
            p.slots = 2;
            p.channel = bw::bypass::Channel{std::round(uniform(0.3, 3) * 100) / 100,
                                            std::round(uniform(0, 3) * 100) / 100,
                                            1.0 / std::round(uniform(20, 200)),
                                            std::round(uniform(0.025, 0.08) * 10000) / 10000};
        } else if (p.type == bw::pass::Type::denil) {
            p.baffles = bw::denil::Channel{std::round(uniform(5, 25) * 10) / 1000,
                                           std::round(uniform(0.3, 1) * 100) / 100, 0};
            p.flights = std::uniform_int_distribution<int>(1, 5)(engine);
        } else {
            p.slots = std::uniform_int_distribution<int>(2, 40)(engine);
            p.slot = std::round(uniform(0.15, 0.5) * 100) / 100;
            p.pool_length = std::round(uniform(1.5, 5) * 100) / 100;
            p.pool_width = std::round(uniform(1.2, 4) * 100) / 100;
            p.pool_depth = p.type == bw::pass::Type::pool_weir ? 1.0 : 0;
        }
        std::string text = bw::pass::section(p);
        INFO(text);
        bw::pass::Pass back = bw::pass::read(bw::ini::parse(text).front());
        CHECK(back.type == p.type);
        CHECK(bw::pass::section(back) == text);
        CHECK_THAT(back.climbs(), WithinRel(p.climbs(), 1e-6));
    }
}

TEST_CASE("every unit takes a value to its held unit and back") {
    for (bw::units::Kind k : bw::units::kinds) {
        for (const std::string& u : bw::units::spellings(k)) {
            double v = uniform(1, 500);
            double held = bw::units::held(v, u, k);
            INFO(u);
            CHECK_THAT(bw::units::express(held, u, k), WithinRel(v, 1e-12));
            CHECK_THAT(bw::units::parse(bw::text::fixed(v, 6) + " " + u, k), WithinRel(held, 1e-6));
        }
    }
}

TEST_CASE("the steps through a pass add up to the fall from above it to its foot") {
    for (int i = 0; i < 60; ++i) {
        int slots = std::uniform_int_distribution<int>(2, 25)(engine);
        double step = uniform(0.05, 0.2);
        bw::pass::Pass p{};
        p.type = i % 2 ? bw::pass::Type::pool_weir : bw::pass::Type::vertical_slot;
        p.slots = slots;
        p.slot = uniform(0.2, 0.5);
        p.pool_length = uniform(2, 4);
        p.pool_width = uniform(1.5, 3);
        p.exit_floor = 30;
        p.entrance_floor = 30 - (slots - 1) * step;
        p.coefficient = i % 2 ? 0.62 : 0.75;
        p.pool_depth = i % 2 ? 1.0 : 0;
        p.flights = 1;
        double head = 30 + uniform(0.1, 0.6);
        double tail = p.entrance_floor + uniform(0.1, 0.6);
        bw::profile::Profile f = bw::profile::through(p, head, tail);
        if (f.dry || f.drowned) {
            continue;
        }
        double fall = 0;
        for (const auto& s : f.slots) {
            fall += s.above - s.below;
        }
        INFO("slots " << slots << (i % 2 ? " weirs" : " slots"));
        CHECK_THAT(fall, WithinRel(head - f.slots.back().below, 1e-6));
    }
}

TEST_CASE("a drier river is drier on every day") {
    std::vector<bw::flows::Day> days;
    long start = bw::date::Date{2022, 1, 1}.serial();
    for (long d = 0; d < 365; ++d) {
        days.push_back({bw::date::from_serial(start + d), uniform(0.2, 20)});
    }
    bw::flows::Record r(days);
    bw::flows::Record dry = r.scaled(0.8, 0.7);
    for (std::size_t i = 0; i < r.days().size(); ++i) {
        CHECK(dry.days()[i].flow < r.days()[i].flow);
    }
}

TEST_CASE("a higher fall never lets more of a fish past") {
    for (const sp::Species& s : sp::all()) {
        for (int i = 0; i < 20; ++i) {
            bw::barrier::Structure low{"", uniform(0.06, 1.5), uniform(0.05, 0.6),
                                       uniform(0, 1) < 0.5 ? 2 : uniform(0.05, 0.9), uniform(0, 3)};
            bw::barrier::Structure high = low;
            high.drop += uniform(0.01, 1);
            double t = uniform(3, 20);
            INFO(s.key);
            CHECK(bw::barrier::score(high, s, t).passability <=
                  bw::barrier::score(low, s, t).passability);
        }
    }
}

TEST_CASE("a fish leaps higher and bursts faster in warmer water") {
    for (const sp::Species& s : sp::all()) {
        double previous_leap = -1;
        double previous_burst = 0;
        for (int c = 0; c <= 30; c += 3) {
            double leap = bw::culvert::leap_height(s, c);
            double burst = bw::swim::burst_speed(s, c);
            INFO(s.key << " at " << c << " C");
            CHECK(leap >= previous_leap);
            CHECK(burst > previous_burst);
            previous_leap = leap;
            previous_burst = burst;
        }
        // and one that does not leap never does
        if (!s.leaps) {
            CHECK(previous_leap == 0);
        }
    }
}

TEST_CASE("a longer culvert never lets more fish through") {
    for (int i = 0; i < 60; ++i) {
        bw::culvert::Box short_box{
            uniform(3, 20), uniform(0.8, 3), uniform(0.002, 0.03), 0.015, 0, 1};
        bw::culvert::Box long_box = short_box;
        long_box.length *= uniform(1.5, 6);
        double q = uniform(0.2, 4);
        for (const char* key : {"salmon", "chub", "dace"}) {
            const sp::Species& s = sp::find(key);
            bool through_long = bw::culvert::through(long_box, q, s, 10).verdict == "gets through";
            bool through_short =
                bw::culvert::through(short_box, q, s, 10).verdict == "gets through";
            CHECK((!through_long || through_short));
        }
    }
}

TEST_CASE("every pass the program designs keeps within its fish's needs at its design levels") {
    auto all = sp::all();
    for (int i = 0; i < 80; ++i) {
        std::vector<const sp::Species*> fish;
        for (int k = 0; k < 3; ++k) {
            const sp::Species* s =
                &all[std::uniform_int_distribution<std::size_t>(0, all.size() - 1)(engine)];
            if (std::find(fish.begin(), fish.end(), s) == fish.end()) {
                fish.push_back(s);
            }
        }
        bw::needs::Needs n = bw::needs::of(fish);
        double head = uniform(0.3, 4);
        bw::design::SlotPass slots = bw::design::vertical_slot(n, head, 20);
        CHECK(slots.drop <= n.drop + 1e-12);
        CHECK(slots.dissipation <= n.dissipation);
        CHECK(slots.slot >= n.slot - 1e-12);
        CHECK_THAT(slots.drop * slots.slots, WithinRel(head, 1e-12));
        bw::design::WeirPass weirs = bw::design::pool_weir(n, head, 20);
        CHECK(weirs.drop <= n.drop + 1e-12);
        CHECK(weirs.dissipation <= n.dissipation);
        CHECK(weirs.head >= n.notch - 1e-12);
        // and written as a pass, the water through it at the design levels steps no more
        bw::pass::Pass p = bw::design::as_pass(slots);
        bw::profile::Profile f = bw::profile::through(p, 20, 20 - head);
        CHECK(f.most_drop() <= n.drop + 1e-3);
    }
}
