#include "bafflewright/needs.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::WithinAbs;
namespace sp = bw::species;

TEST_CASE("each figure is set by the fish that asks most of it") {
    auto n = bw::needs::of(sp::list("salmon,chub,roach"));
    // the roach climbs the smallest step and rests in the calmest pool
    CHECK(n.drop == 0.10);
    CHECK(n.drop_by == "roach");
    CHECK(n.dissipation == 100);
    CHECK(n.dissipation_by == "roach");
    // the salmon is the longest and the deepest
    CHECK_THAT(n.pool_length, WithinAbs(2.7, 1e-12));
    CHECK_THAT(n.pool_width, WithinAbs(1.8, 1e-12));
    CHECK(n.pool_by == "salmon");
    // 2.5 x 0.22 x 0.9 = 0.495 m: under the least depth
    CHECK(n.depth == bw::needs::least_depth);
    CHECK(n.depth_by == "the least depth");
    // 3 x 0.11 x 0.9 = 0.297 m for the salmon; the chub's 3 x 0.12 x 0.5 = 0.18 is narrower
    CHECK_THAT(n.slot, WithinAbs(0.297, 1e-12));
    CHECK(n.slot_by == "salmon");
    // twice the salmon's height over a notch: 2 x 0.22 x 0.9
    CHECK_THAT(n.notch, WithinAbs(0.396, 1e-12));
}

TEST_CASE("a pass for small fish is still built to the least slot and depth") {
    auto n = bw::needs::of(sp::list("bullhead,eel"));
    CHECK(n.slot == bw::needs::least_slot);
    CHECK(n.slot_by == "the least slot");
    CHECK(n.depth == bw::needs::least_depth);
    CHECK(n.drop == 0.05);
    CHECK(n.notch == bw::needs::least_notch);
    CHECK_THROWS_AS(bw::needs::of({}), bw::InputError);
}

TEST_CASE("a deep bodied fish sets the depth") {
    auto n = bw::needs::of(sp::list("bream,grayling"));
    // 2.5 x 0.35 x 0.6 = 0.525 m
    CHECK_THAT(n.depth, WithinAbs(0.525, 1e-12));
    CHECK(n.depth_by == "bream");
    CHECK(n.pool_by == "bream");
}
