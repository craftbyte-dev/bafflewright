#include "bafflewright/profile.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "run.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace pf = bw::profile;

namespace {

// eleven slots 0.2 m apart from a sill at 12.5 m, 0.3 m wide, in pools 3 by 2.4 m
bw::pass::Pass eleven() {
    return {bw::pass::Type::vertical_slot, 11, 0.3, 3.0, 2.4, 12.5, 10.5, 0.75};
}

}  // namespace

TEST_CASE("at the design levels every slot drops alike") {
    // 0.5 m over the top sill and the water below a step under the last pool's level
    pf::Profile f = pf::through(eleven(), 13.0, 10.5 + 0.5 - 0.2);
    REQUIRE(f.slots.size() == 11);
    REQUIRE(f.pools.size() == 10);
    CHECK_THAT(f.flow, WithinRel(bw::hydraulics::slot_flow(0.3, 0.5, 0.2), 1e-6));
    for (const pf::Slot& s : f.slots) {
        CHECK_THAT(s.drop, WithinAbs(0.2, 1e-6));
        CHECK_THAT(s.depth, WithinAbs(0.5, 1e-6));
    }
    CHECK_THAT(f.most_drop(), WithinAbs(0.2, 1e-6));
    CHECK_THAT(f.least_depth(), WithinAbs(0.5, 1e-6));
    double power = bw::hydraulics::dissipation(f.flow, 0.2, 3.0 * 2.4 * 0.5);
    CHECK_THAT(f.most_dissipation(), WithinRel(power, 1e-5));
    CHECK_FALSE(f.dry);
    CHECK_FALSE(f.drowned);
}

TEST_CASE("high water below backs up the lower pools and shrinks their steps") {
    pf::Profile low = pf::through(eleven(), 13.0, 10.8);
    pf::Profile high = pf::through(eleven(), 13.0, 11.6);
    CHECK(high.flow < low.flow);
    // the last step is smaller with the tail backed up
    CHECK(high.slots.back().drop < low.slots.back().drop);
    // and less flows, so the top step, at the same depth, is smaller too
    CHECK(high.slots.front().drop <= low.slots.front().drop);
    // the levels fall through the pass to the tailwater
    CHECK_THAT(high.slots.back().below, WithinAbs(11.6, 1e-6));
}

TEST_CASE("low water below lets the last slot fall free") {
    pf::Profile f = pf::through(eleven(), 13.0, 9.0);
    CHECK_THAT(f.slots.back().below, WithinAbs(10.5, 1e-6));
    CHECK(f.slots.back().drop > 0.2);
}

TEST_CASE("a pass with the water under its exit, and one drowned") {
    pf::Profile dry = pf::through(eleven(), 12.4, 10);
    CHECK(dry.dry);
    CHECK(dry.flow == 0);
    CHECK(dry.least_depth() == 0);
    pf::Profile drowned = pf::through(eleven(), 13.0, 13.2);
    CHECK(drowned.drowned);
    CHECK(drowned.flow == 0);
    CHECK_THROWS_AS(pf::through(eleven(), std::nan(""), 10), bw::InputError);
}

TEST_CASE("the example pass at the river's middle flow") {
    auto file = bw::site::load(testing::example("mill-brook.ini"));
    auto p = bw::pass::of(file);
    pf::Profile f = pf::at(file.site, p, 4.0);
    CHECK(f.flow > 0.1);
    CHECK(f.flow < 0.4);
    CHECK(f.most_drop() < 0.2);
    CHECK(f.least_depth() > 0.4);
}
