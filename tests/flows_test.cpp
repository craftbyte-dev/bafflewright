#include "bafflewright/flows.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace fl = bw::flows;

namespace {

// nine days of flows 1 to 9, out of order of size
fl::Record nine() {
    std::vector<fl::Day> days;
    double q[] = {5, 1, 9, 3, 7, 2, 8, 4, 6};
    for (int i = 0; i < 9; ++i) {
        days.push_back({{2024, 4, i + 1}, q[i]});
    }
    return fl::Record(days, "nine");
}

}  // namespace

TEST_CASE("the flow exceeded on a share of the days") {
    fl::Record r = nine();
    // ranked 9 down to 1, rank i at i / 10
    CHECK_THAT(r.exceeded(0.1), WithinAbs(9, 1e-12));
    CHECK_THAT(r.exceeded(0.5), WithinAbs(5, 1e-12));
    CHECK_THAT(r.exceeded(0.55), WithinAbs(4.5, 1e-12));
    CHECK_THAT(r.exceeded(0.9), WithinAbs(1, 1e-12));
    // beyond the ends it is the largest or the least
    CHECK(r.exceeded(0) == 9);
    CHECK(r.exceeded(0.99) == 1);
    CHECK_THROWS_AS(r.exceeded(1.2), bw::InputError);
    CHECK_THAT(r.exceedance(6.5), WithinAbs(3.0 / 9, 1e-12));
    CHECK_THAT(r.mean(), WithinAbs(5, 1e-12));
    CHECK(r.least() == 1);
    CHECK(r.most() == 9);
    CHECK(r.span() == 9);
}

TEST_CASE("monthly means and the days of a season") {
    std::vector<fl::Day> days{{{2024, 1, 30}, 4}, {{2024, 1, 31}, 6}, {{2024, 3, 1}, 2}};
    fl::Record r(days);
    auto m = r.monthly_means();
    CHECK(m[0] == 5);
    CHECK(std::isnan(m[1]));
    CHECK(m[2] == 2);
    CHECK(r.months(1u << 2).size() == 1);
    CHECK_THROWS_AS(r.months(1u << 6), bw::InputError);
    CHECK(r.span() == 32);
}

TEST_CASE("a record's days run in order and its flows are real") {
    CHECK_THROWS_WITH(fl::Record({{{2024, 1, 2}, 1}, {{2024, 1, 1}, 1}}),
                      ContainsSubstring("2024-01-01 follows 2024-01-02"));
    CHECK_THROWS_WITH(fl::Record({{{2024, 1, 2}, 1}, {{2024, 1, 2}, 1}}),
                      ContainsSubstring("each once"));
    CHECK_THROWS_AS(fl::Record({{{2024, 1, 2}, -1}}), bw::InputError);
    CHECK_THROWS_AS(fl::Record(std::vector<fl::Day>{}), bw::InputError);
}

TEST_CASE("a record read from a table, in its own unit") {
    fl::Record r = fl::read(bw::csv::parse("date,flow l/s\n2024-05-01,250\n2024-05-02,300\n"));
    CHECK_THAT(r.days()[1].flow, WithinAbs(0.3, 1e-12));
    fl::Record plain = fl::read(bw::csv::parse("Date,Flow\n2024-05-01,2.5\n"));
    CHECK(plain.days()[0].flow == 2.5);
    CHECK_THROWS_WITH(fl::read(bw::csv::parse("date,flow kg\n2024-05-01,1\n")),
                      ContainsSubstring("kg, is not a unit of flow"));
    CHECK_THROWS_WITH(fl::read(bw::csv::parse("date,level\n2024-05-01,1\n")),
                      ContainsSubstring("has a column named flow"));
    CHECK_THROWS_WITH(fl::read(bw::csv::parse("date,flow\n2024-05-01,1\n2024-05-32,1\n")),
                      ContainsSubstring("line 3: a date is written"));
}

TEST_CASE("the example record and its duration curve") {
    fl::Record r = fl::load(testing::example("mill-brook-flows.csv"));
    CHECK(r.size() == 1095);
    CHECK(r.name() == "mill-brook-flows.csv");
    auto curve = fl::duration_curve(r, 11);
    REQUIRE(curve.size() == 11);
    for (std::size_t i = 1; i < curve.size(); ++i) {
        CHECK(curve[i].second <= curve[i - 1].second);
    }
    CHECK(r.exceeded(0.95) < r.exceeded(0.5));
    CHECK(r.exceeded(0.5) < r.mean());
    CHECK_THROWS_WITH(fl::load("no-such-flows.csv"), ContainsSubstring("no-such-flows.csv"));
    CHECK_THROWS_AS(fl::duration_curve(r, 1), bw::InputError);
}

TEST_CASE("a record scaled drier, its low flows most") {
    fl::Record r = nine();
    fl::Record dry = r.scaled(0.8);
    CHECK_THAT(dry.mean(), WithinAbs(4, 1e-12));
    CHECK(dry.name() == "nine");
    // with the low flows taken down by half again at the very least flow, the median stays put
    fl::Record drought = r.scaled(1, 0.5);
    CHECK_THAT(drought.exceeded(0.5), WithinAbs(5, 1e-12));
    // the least flow, 1, lies 0.8 of the way down to nothing: 1 x (1 - 0.5 x 0.8)
    CHECK_THAT(drought.least(), WithinAbs(0.6, 1e-12));
    CHECK(drought.most() == 9);
    CHECK_THROWS_AS(r.scaled(0), bw::InputError);
    CHECK_THROWS_AS(r.scaled(1, 12), bw::InputError);
}

TEST_CASE("the spates in a record") {
    // a steady 2, a rise to 10 and 12, a fall, then a smaller rise to 3
    double q[] = {2, 2, 2, 2, 2, 2, 2, 2, 10, 12, 8, 6, 2, 2, 2, 3, 2};
    std::vector<fl::Day> days;
    for (int i = 0; i < 17; ++i) {
        days.push_back({{2024, 10, i + 1}, q[i]});
    }
    auto s = fl::spates(fl::Record(days));
    REQUIRE(s.size() == 1);
    CHECK(s[0].start == bw::date::Date{2024, 10, 9});
    CHECK(s[0].peak == bw::date::Date{2024, 10, 10});
    // it lasts while above (2 + 12) / 2 = 7
    CHECK(s[0].end == bw::date::Date{2024, 10, 11});
    CHECK(s[0].days() == 3);
    CHECK(s[0].base == 2);
    CHECK(s[0].most == 12);
    // a lower bar finds the small rise to 3 too
    CHECK(fl::spates(fl::Record(days), 1.4).size() == 2);
    CHECK_THROWS_AS(fl::spates(fl::Record(days), 1), bw::InputError);
    CHECK(fl::spates(fl::load(testing::example("mill-brook-flows.csv"))).size() > 10);
}
