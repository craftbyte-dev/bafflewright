#include "bafflewright/barrier.hpp"

#include <catch2/catch_test_macros.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

namespace br = bw::barrier;
namespace sp = bw::species;

TEST_CASE("a fall a salmon leaps and a chub does not") {
    br::Structure upright{"mill weir", 0.6, 0.4, 2, 1.0};
    const sp::Species& salmon = sp::find("salmon");
    const sp::Species& chub = sp::find("chub");
    br::Score s = br::score(upright, salmon, 10);
    CHECK(s.passability == br::free);
    CHECK(s.reason == "leaps it with room");
    br::Score c = br::score(upright, chub, 10);
    CHECK(c.passability == br::impassable);
    CHECK(c.reason == "an upright fall it does not leap");
}

TEST_CASE("a leap at a stretch, a shallow take off and a fall too high") {
    const sp::Species& salmon = sp::find("salmon");
    // the salmon leaps 1.25 m at 10 C
    CHECK(br::score({"", 1.0, 0.4, 2, 1.5}, salmon, 10).passability == br::high);
    CHECK(br::score({"", 1.0, 0.4, 2, 0.5}, salmon, 10).reason ==
          "the pool is too shallow to leap from");
    CHECK(br::score({"", 1.6, 0.4, 2, 2.5}, salmon, 10).passability == br::impassable);
}

TEST_CASE("a sloping face swum up, or not") {
    const sp::Species& dace = sp::find("dace");
    // a gentle glacis of 1 in 10 and a small fall, for a strong swimmer
    br::Score gentle = br::score({"", 0.1, 0.3, 0.1, 0.5}, sp::find("barbel"), 12);
    CHECK(gentle.passability == br::free);
    CHECK(gentle.reason == "swims up its face");
    // a long steep face for a small fish in cold water
    br::Score steep = br::score({"", 1.5, 0.3, 0.3, 0.5}, dace, 6);
    CHECK(steep.passability == br::impassable);
    CHECK(steep.reason == "its face runs too fast");
}

TEST_CASE("water over the crest and a fall drowned out") {
    const sp::Species& barbel = sp::find("barbel");
    CHECK(br::score({"", 0.04, 0.0, 2, 0}, barbel, 10).passability == br::free);
    CHECK(br::score({"", 0.3, 0.02, 0.2, 0.5}, barbel, 10).reason ==
          "too little water over the crest");
    // 2.5 x 0.18 x 0.6 = 0.27 m wanted; 0.15 m keeps it low at best
    br::Score shallow = br::score({"", 0.15, 0.15, 0.1, 0.5}, barbel, 12);
    CHECK(shallow.passability == br::low);
    CHECK(shallow.reason == "shallow water over the crest");
    CHECK_THROWS_AS(br::score({"", -1, 0.2, 1, 0}, barbel, 10), bw::InputError);
    CHECK_THROWS_AS(br::score({"", 1, 0.2, 0, 0}, barbel, 10), bw::InputError);
}

TEST_CASE("passability bands") {
    CHECK(br::band(1) == "free");
    CHECK(br::band(0.6) == "high");
    CHECK(br::band(0.45) == "low");
    CHECK(br::band(0.1) == "none");
}

TEST_CASE("a survey's structures read from a table") {
    auto s = br::read(bw::csv::parse("name,drop,slope\nweir,0.6,upright\nglacis,0.2,1:10\n"));
    REQUIRE(s.size() == 2);
    CHECK(s[0].slope == 2);
    CHECK(s[0].depth == 0.3);
    CHECK(s[1].slope == 0.1);
    CHECK_THROWS_AS(br::read(bw::csv::parse("name,drop\n")), bw::InputError);
    CHECK_THROWS_AS(br::read(bw::csv::parse("name,drop\nweir,-1\n")), bw::InputError);
    CHECK_THROWS_AS(br::read(bw::csv::parse("name,drop\n,1\n")), bw::InputError);
    CHECK_THROWS_AS(br::read(bw::csv::parse("name,drop,slope\nweir,1,sheer\n")), bw::InputError);
    CHECK(br::load(testing::example("mill-brook-survey.csv")).size() == 8);
}
