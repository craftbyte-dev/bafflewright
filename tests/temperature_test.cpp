#include "bafflewright/temperature.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace wt = bw::temperature;

TEST_CASE("a day's temperature, the nearest within a week, or the fallback") {
    wt::Record r = wt::read(bw::csv::parse("date,temperature\n2024-05-01,9\n2024-05-10,12\n"));
    CHECK(r.size() == 2);
    CHECK(r.on({2024, 5, 1}, 20) == 9);
    CHECK(r.on({2024, 5, 3}, 20) == 9);
    CHECK(r.on({2024, 5, 8}, 20) == 12);
    CHECK(r.on({2024, 4, 20}, 20) == 20);
    CHECK(r.on({2024, 6, 1}, 20) == 20);
    CHECK(wt::Record().on({2024, 5, 1}, 7) == 7);
    CHECK_THAT(r.monthly_mean(5, 0), WithinAbs(10.5, 1e-12));
    CHECK(r.monthly_mean(6, 4) == 4);
}

TEST_CASE("a temperature record's mistakes are named") {
    CHECK_THROWS_WITH(wt::read(bw::csv::parse("date,temperature\n2024-05-01,40\n")),
                      ContainsSubstring("line 2: a river's water is from 0 C to 35 C"));
    CHECK_THROWS_WITH(wt::read(bw::csv::parse("date,temperature\n2024-05-01,9\n2024-05-01,9\n")),
                      ContainsSubstring("line 3: 2024-05-01 is given twice"));
    CHECK_THROWS_WITH(wt::read(bw::csv::parse("date,temperature\nmay,9\n")),
                      ContainsSubstring("line 2: a date is written"));
    CHECK_THROWS_AS(wt::read(bw::csv::parse("date,temperature\n")), bw::InputError);
    wt::Record ex = wt::load(testing::example("mill-brook-temperatures.csv"));
    CHECK(ex.size() == 1095);
    CHECK(ex.monthly_mean(1, 0) < ex.monthly_mean(7, 0));
}

TEST_CASE("the coldest and warmest days of a season") {
    wt::Record r =
        wt::read(bw::csv::parse("date,temperature\n2024-02-01,3\n2024-02-02,5\n"
                                "2024-07-01,18\n"));
    auto feb = r.range(1u << 1, 10);
    CHECK(feb.first == 3);
    CHECK(feb.second == 5);
    auto year = r.range(0xFFFu, 10);
    CHECK(year.second == 18);
    CHECK(r.range(1u << 4, 10).first == 10);
    CHECK(r.first() == bw::date::Date{2024, 2, 1});
    CHECK(r.last() == bw::date::Date{2024, 7, 1});
    CHECK_THROWS_AS(wt::Record().first(), bw::InputError);
    CHECK_THROWS_AS(wt::Record().last(), bw::InputError);
}
