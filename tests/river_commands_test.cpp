#include <algorithm>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("flows sums up a record and its duration curve") {
    Ran r = run({"flows", example("mill-brook-flows.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("record  mill-brook-flows.csv\n"
                                 "days    1095, 2021-01-01 to 2023-12-31\n"
                                 "season  all year\n"));
    CHECK_THAT(r.out, ContainsSubstring("exceeded  flow m3/s  of the mean"));
    CHECK_THAT(r.out, ContainsSubstring("Q95"));
    CHECK_THAT(r.out, ContainsSubstring("\nJan  "));
    CHECK_THAT(r.out, ContainsSubstring("\nDec  "));
}

TEST_CASE("flows over the months a fish runs") {
    Ran r = run({"flows", example("mill-brook-flows.csv"), "--fish", "barbel"});
    CHECK(r.code == bw::cli::ok);
    // April to June in three years: 91 days a year
    CHECK_THAT(r.out, ContainsSubstring("season  Apr to Jun, 273 days\n"));
    Ran j = run({"flows", example("mill-brook-flows.csv"), "--fish", "barbel", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"days\": 273"));
    CHECK_THAT(j.out, ContainsSubstring("\"Q95_m3_per_s\": "));
    CHECK_THAT(j.out, ContainsSubstring("\"missing_days\": 0"));
    CHECK(run({"flows", example("mill-brook-flows.csv"), "--fish", "cod"}).code == bw::cli::usage);
}

TEST_CASE("flows as a curve for a spreadsheet") {
    Ran c = run({"flows", example("mill-brook-flows.csv"), "--csv"});
    CHECK(c.code == bw::cli::ok);
    CHECK_THAT(c.out, StartsWith("exceeded share,flow m3/s\n0.00,"));
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 22);
    CHECK(run({"flows", example("mill-brook-flows.csv"), "--csv", "--json"}).code ==
          bw::cli::usage);
}

TEST_CASE("flows refuses a record it cannot read") {
    Ran r = run({"flows", "no-such-record.csv"});
    CHECK(r.code == bw::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("cannot read no-such-record.csv"));
    CHECK_THAT(run({"flows"}).err, StartsWith("bafflewright flows: give the flow record\n"));
}
