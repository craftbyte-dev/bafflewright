// Properties the models must keep whatever they are given, checked over random inputs: a weir's
// head and flow are each other's inverse, more water above a pass sends more through it, a fish
// gets less far up faster water, an eased barrier never makes a river less connected, and the
// exact choice of barriers is never worse than the greedy one.
#include <cmath>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/network.hpp"
#include "bafflewright/profile.hpp"
#include "bafflewright/rating.hpp"
#include "bafflewright/swim.hpp"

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
                         std::nullopt};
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
