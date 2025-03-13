#include "bafflewright/date.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/error.hpp"

using Catch::Matchers::ContainsSubstring;
namespace dt = bw::date;

TEST_CASE("dates read and written") {
    dt::Date d = dt::parse(" 2025-07-14 ");
    CHECK(d == dt::Date{2025, 7, 14});
    CHECK(d.str() == "2025-07-14");
    CHECK(dt::parse("2024-02-29").day == 29);
    for (const char* bad : {"2025-02-29", "2025-13-01", "2025-7-14", "14/07/2025", "2025-07-1x", "",
                            "2025-00-10", "2025-04-31"}) {
        INFO(bad);
        CHECK_THROWS_WITH(dt::parse(bad), ContainsSubstring("a date is written as 2025-07-14"));
    }
}

TEST_CASE("days between dates and back") {
    CHECK(dt::Date{1970, 1, 1}.serial() == 0);
    CHECK(dt::Date{2000, 3, 1}.serial() == 11017);
    CHECK(dt::between({2025, 2, 27}, {2025, 3, 1}) == 2);
    CHECK(dt::between({2024, 2, 27}, {2024, 3, 1}) == 3);
    CHECK(dt::between({2025, 3, 1}, {2025, 2, 27}) == -2);
    for (long s : {-1000L, 0L, 1L, 11016L, 19000L, 20500L}) {
        INFO(s);
        CHECK(dt::from_serial(s).serial() == s);
    }
    CHECK(dt::from_serial(-1) == dt::Date{1969, 12, 31});
    CHECK(dt::Date{2025, 1, 31} < dt::Date{2025, 2, 1});
}

TEST_CASE("leap years and month lengths") {
    CHECK(dt::leap(2024));
    CHECK_FALSE(dt::leap(2025));
    CHECK_FALSE(dt::leap(1900));
    CHECK(dt::leap(2000));
    CHECK(dt::days_in(2025, 2) == 28);
    CHECK(dt::days_in(2024, 2) == 29);
    CHECK(dt::days_in(2025, 9) == 30);
    CHECK_THROWS_AS(dt::days_in(2025, 0), bw::InputError);
}
