#include "bafflewright/rating.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace rt = bw::rating;

namespace {

// gaugings that lie on Q = 6.5 (h - 10.1)^1.6 exactly
std::vector<rt::Gauging> exact() {
    std::vector<rt::Gauging> g;
    for (double q : {0.9, 1.6, 2.8, 4.1, 6.5, 11.0, 19.0, 28.0}) {
        g.push_back({10.1 + std::pow(q / 6.5, 1 / 1.6), q});
    }
    return g;
}

}  // namespace

TEST_CASE("a power rating read both ways") {
    rt::Power p{10.1, 6.5, 1.6};
    CHECK_THAT(p.flow(11.1), WithinAbs(6.5, 1e-12));
    CHECK_THAT(p.level(6.5), WithinAbs(11.1, 1e-12));
    CHECK(p.flow(10.0) == 0);
    CHECK_THAT(p.level(p.flow(12.34)), WithinAbs(12.34, 1e-12));
    CHECK_THROWS_AS(p.level(-1), bw::InputError);
}

TEST_CASE("a rating fitted with its datum given and found") {
    rt::Fit given = rt::fit(exact(), 10.1);
    CHECK_THAT(given.rating.a, WithinRel(6.5, 1e-9));
    CHECK_THAT(given.rating.b, WithinRel(1.6, 1e-9));
    CHECK(given.scatter < 1e-9);
    CHECK(given.gaugings == 8);

    rt::Fit found = rt::fit(exact());
    CHECK_THAT(found.rating.datum, WithinAbs(10.1, 1e-3));
    CHECK_THAT(found.rating.b, WithinAbs(1.6, 0.01));
    CHECK(found.scatter < 1e-3);
}

TEST_CASE("a rating refuses gaugings it cannot fit") {
    CHECK_THROWS_WITH(rt::fit({{1, 1}, {2, 2}}), ContainsSubstring("three gaugings or more"));
    CHECK_THROWS_WITH(rt::fit(exact(), 10.5), ContainsSubstring("below the lowest gauging"));
    CHECK_THROWS_WITH(rt::fit({{11, 1}, {11, 2}, {11, 3}}, 10),
                      ContainsSubstring("all at one level"));
    CHECK_THROWS_WITH(rt::fit({{11, 3}, {12, 2}, {13, 1}}, 10),
                      ContainsSubstring("do not rise with their levels"));
    CHECK_THROWS_AS(rt::fit({{11, 0}, {12, 2}, {13, 3}}, 10), bw::InputError);
}

TEST_CASE("the example gaugings below the weir") {
    auto g = rt::load(testing::example("mill-brook-gaugings.csv"));
    CHECK(g.size() == 12);
    rt::Fit f = rt::fit(g);
    CHECK_THAT(f.rating.datum, WithinAbs(10.1, 0.15));
    CHECK(f.scatter < 0.08);
    CHECK_THROWS_WITH(rt::load("no-such-gaugings.csv"), ContainsSubstring("no-such-gaugings.csv"));
}

TEST_CASE("the level above a weir") {
    rt::Weir w{12.9, 18, 0.62};
    CHECK_THAT(w.level(0), WithinAbs(12.9, 1e-12));
    CHECK_THAT(w.level(5.414), WithinAbs(13.2, 0.001));
}
