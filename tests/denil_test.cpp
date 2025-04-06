#include "bafflewright/denil.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "bafflewright/swim.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace dn = bw::denil;
namespace sp = bw::species;

TEST_CASE("the flow down a Denil channel by Larinier's fit") {
    dn::Channel c{0.15, 0.6, 0.6};
    // with the depth the opening, (h / b)^1.584 is 1
    CHECK_THAT(dn::flow(c), WithinRel(1.35 * std::sqrt(9.80665 * 0.15 * std::pow(0.6, 5)), 1e-12));
    CHECK_THAT(dn::flow(c), WithinAbs(0.457, 0.001));
    CHECK_THAT(dn::speed(c), WithinRel(dn::flow(c) / 0.36, 1e-12));
    // deeper water runs more than in proportion
    dn::Channel deep{0.15, 0.6, 0.9};
    CHECK(dn::flow(deep) / dn::flow(c) > 1.5);
    CHECK_THROWS_WITH(dn::flow({0.3, 0.6, 0.6}), ContainsSubstring("from 5 to 25 per cent"));
    CHECK_THROWS_AS(dn::flow({0.1, 0, 0.6}), bw::InputError);
}

TEST_CASE("a Denil pass in flights the weakest fish gets up") {
    dn::Channel c{0.15, 0.6, 0.6};
    auto fish = sp::list("salmon,sea-trout,brown-trout");
    dn::Layout l = dn::lay_out(c, 3.0, fish, 10);
    CHECK_THAT(l.channel, WithinRel(3.0 / std::sin(std::atan(0.15)), 1e-12));
    REQUIRE(l.reaches.size() == 3);
    REQUIRE(l.weakest != nullptr);
    CHECK(l.weakest->key == "brown-trout");
    double reach = bw::swim::best_ascent(*l.weakest, l.speed, 10).distance;
    CHECK(l.flight <= 0.8 * reach + 1e-9);
    CHECK_THAT(l.flight * l.flights, WithinRel(l.channel, 1e-12));
    CHECK(l.resting_pools == l.flights - 1);
}

TEST_CASE("fish that cruise up the channel need no rest") {
    dn::Channel gentle{0.05, 0.6, 0.3};
    dn::Layout l = dn::lay_out(gentle, 1.0, sp::list("salmon"), 15);
    CHECK(l.reaches[0].unlimited);
    CHECK(l.flights == 1);
    CHECK(l.resting_pools == 0);
    CHECK(l.weakest == nullptr);
}

TEST_CASE("a Denil pass refuses fish it holds back and heads of nothing") {
    dn::Channel steep{0.25, 0.9, 1.2};
    CHECK_THROWS_WITH(dn::lay_out(steep, 2.0, sp::list("bullhead"), 8),
                      ContainsSubstring("bullhead does not get up water"));
    CHECK_THROWS_AS(dn::lay_out(steep, 0, sp::list("salmon"), 8), bw::InputError);
    CHECK_THROWS_AS(dn::lay_out(steep, 1, {}, 8), bw::InputError);
}
