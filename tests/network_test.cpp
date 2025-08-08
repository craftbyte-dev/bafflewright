#include "bafflewright/network.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace nw = bw::network;

namespace {

// a mouth of 4 km, a main stem of 4 km above a weir, and a tributary of 2 km above a culvert
// that joins the mouth reach
nw::Network small() {
    return nw::read(
        bw::csv::parse("reach,parent,length km,drop,slope,pool,barrier\n"
                       "estuary,-,4,,,,\n"
                       "main,estuary,4,0.6,upright,1,mill weir\n"
                       "tributary,estuary,2,0.3,1:5,0.4,\n"));
}

std::string message(const std::string& text) {
    try {
        nw::read(bw::csv::parse(text));
    } catch (const bw::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a river read as a tree from its mouth") {
    nw::Network n = small();
    REQUIRE(n.reaches().size() == 3);
    CHECK(n.mouth() == 0);
    CHECK_THAT(n.length(), WithinAbs(10000, 1e-9));
    CHECK(n.parent(2) == 0);
    CHECK(n.to_mouth(1) == std::vector<std::size_t>{1, 0});
    REQUIRE(n.reaches()[1].barrier.has_value());
    CHECK(n.reaches()[1].barrier->name == "mill weir");
    CHECK(n.reaches()[1].barrier->slope == 2);
    CHECK(n.reaches()[2].barrier->name == "below tributary");
    CHECK_THAT(n.reaches()[2].barrier->slope, WithinAbs(0.2, 1e-12));
    CHECK_FALSE(n.reaches()[0].barrier.has_value());
}

TEST_CASE("the share of fish between two reaches, and the indexes") {
    nw::Network n = small();
    std::vector<double> pass{1, 0.5, 0.3};
    CHECK(n.between(1, 1, pass) == 1);
    CHECK_THAT(n.between(1, 0, pass), WithinAbs(0.5, 1e-12));
    // from the main stem to the tributary passes both barriers, but not the mouth's
    CHECK_THAT(n.between(1, 2, pass), WithinAbs(0.15, 1e-12));
    CHECK_THAT(n.between(2, 1, pass), WithinAbs(0.15, 1e-12));
    // 4 + 4 x 0.5 + 2 x 0.3 = 6.6 km of 10
    CHECK_THAT(n.reached(pass), WithinAbs(6600, 1e-9));
    CHECK_THAT(n.diadromous(pass), WithinAbs(66, 1e-9));
    // pairs: 16 + 16 + 4 on the diagonal and 2 (16 x 0.5 + 8 x 0.3 + 8 x 0.15) = 59.2 of 100
    CHECK_THAT(n.potamodromous(pass), WithinAbs(59.2, 1e-9));
    std::vector<double> open{1, 1, 1};
    CHECK_THAT(n.diadromous(open), WithinAbs(100, 1e-9));
    CHECK_THAT(n.potamodromous(open), WithinAbs(100, 1e-9));
}

TEST_CASE("passabilities from the barriers for a fish") {
    nw::Network n = small();
    auto salmon = n.passabilities(bw::species::find("salmon"), 10);
    CHECK(salmon[0] == 1);
    CHECK(salmon[1] == 1);
    auto chub = n.passabilities(bw::species::find("chub"), 10);
    CHECK(chub[1] == 0);
}

TEST_CASE("a river's mistakes are named with their lines") {
    CHECK_THAT(message("reach,parent,length\na,-,1\na,a,1\n"),
               ContainsSubstring("line 3: reach a is given twice"));
    CHECK_THAT(message("reach,parent,length\na,-,1\nb,c,1\n"),
               ContainsSubstring("line 3: reach b runs into c, which is not given"));
    CHECK_THAT(message("reach,parent,length\na,-,1\nb,-,1\n"), ContainsSubstring("one mouth"));
    CHECK_THAT(message("reach,parent,length\na,b,1\nb,a,1\n"), ContainsSubstring("not 0"));
    CHECK_THAT(message("reach,parent,length\na,-,1\nb,c,1\nc,b,1\n"),
               ContainsSubstring("never comes down to the mouth"));
    CHECK_THAT(message("reach,parent,length\na,-,0\n"), ContainsSubstring("more than nothing"));
    CHECK_THAT(message("reach,parent,length,drop\na,-,1,0.5\n"),
               ContainsSubstring("the mouth has no barrier"));
    CHECK_THAT(message("reach,parent,size\na,-,1\n"), ContainsSubstring("a length column"));
    CHECK_THAT(message("reach,parent,length kg\na,-,1\n"),
               ContainsSubstring("not a unit of length"));
    CHECK_THAT(message("reach,parent,length,drop,slope\na,-,1,,\nb,a,1,0.5,steep\n"),
               ContainsSubstring("line 3: a slope is written"));
}

TEST_CASE("the example river") {
    nw::Network n = nw::load(testing::example("mill-brook-river.csv"));
    CHECK(n.reaches().size() >= 8);
    CHECK_THROWS_WITH(nw::load("no-such-river.csv"), ContainsSubstring("no-such-river.csv"));
}

TEST_CASE("the barriers to ease for the most river within a budget") {
    nw::Network n =
        nw::read(bw::csv::parse("reach,parent,length km,drop,cost\n"
                                "mouth,-,2,,\n"
                                "a,mouth,4,0.5,100\n"
                                "b,a,4,0.5,100\n"
                                "c,mouth,3,0.5,120\n"));
    // every barrier lets through none: only the mouth is reached
    std::vector<std::vector<double>> pass{{1, 0, 0, 0}};
    CHECK_THAT(nw::worth(n, pass, {}, 1), WithinAbs(100 * 2.0 / 13, 1e-9));
    CHECK_THAT(nw::worth(n, pass, {1, 2}, 1), WithinAbs(100 * 10.0 / 13, 1e-9));
    // easing b alone gives nothing: it lies behind a
    CHECK_THAT(nw::worth(n, pass, {2}, 1), WithinAbs(100 * 2.0 / 13, 1e-9));

    // with 200, the greedy way takes a first (4 km for 100) and then b, 8 km in all
    nw::Plan g = nw::greedy(n, pass, 200, 1);
    CHECK(g.eased == std::vector<std::size_t>{1, 2});
    CHECK_THAT(g.after, WithinAbs(100 * 10.0 / 13, 1e-9));
    nw::Plan e = nw::exact(n, pass, 200, 1);
    CHECK_THAT(e.after, WithinAbs(g.after, 1e-9));
    CHECK(e.cost == 200);

    // with 130 a alone, 4 km, beats c alone, 3 km
    nw::Plan small = nw::exact(n, pass, 130, 1);
    CHECK(small.eased == std::vector<std::size_t>{1});
    // eased to 0.9, a barrier still holds back a tenth
    CHECK_THAT(nw::worth(n, pass, {1}, 0.9), WithinAbs(100 * (2 + 3.6) / 13, 1e-9));
    CHECK(nw::greedy(n, pass, 50, 1).eased.empty());
    CHECK_THROWS_AS(nw::greedy(n, pass, -1, 1), bw::InputError);
    CHECK_THROWS_AS(nw::exact(n, pass, 10, 0), bw::InputError);
    CHECK_THROWS_AS(nw::worth(n, {}, {}, 1), bw::InputError);
}

TEST_CASE("the greedy way can miss the best set, which the exact one finds") {
    // a cheap short reach tempts the greedy way, leaving too little for the long one
    nw::Network n =
        nw::read(bw::csv::parse("reach,parent,length km,drop,cost\n"
                                "mouth,-,1,,\n"
                                "short,mouth,2,0.5,10\n"
                                "long,mouth,10,0.5,100\n"));
    std::vector<std::vector<double>> pass{{1, 0, 0}};
    nw::Plan g = nw::greedy(n, pass, 100, 1);
    nw::Plan e = nw::exact(n, pass, 100, 1);
    CHECK(g.eased == std::vector<std::size_t>{1});
    CHECK(e.eased == std::vector<std::size_t>{2});
    CHECK(e.after > g.after);
}

TEST_CASE("a reach found by name, and the river above it") {
    nw::Network n = small();
    CHECK(n.find("tributary") == 2);
    CHECK_THROWS_WITH(n.find("tributry"), ContainsSubstring("did you mean tributary?"));
    CHECK_THAT(n.above(0), WithinAbs(10000, 1e-9));
    CHECK_THAT(n.above(1), WithinAbs(4000, 1e-9));
}
