#include <algorithm>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("spates lists the rises of the river") {
    Ran r = run({"spates", example("mill-brook-flows.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("record    mill-brook-flows.csv\nseason    all year\nspates    "));
    CHECK_THAT(r.out, ContainsSubstring("rose        peak        fell        days"));
    Ran salmon = run({"spates", example("mill-brook-flows.csv"), "--fish", "salmon", "--json"});
    CHECK_THAT(salmon.out, ContainsSubstring("\"season\": \"Apr to Dec\""));
    Ran csv = run({"spates", example("mill-brook-flows.csv"), "--rise", "3", "--csv"});
    CHECK_THAT(csv.out, StartsWith("rose,peak,fell,days,from m3/s,to m3/s\n"));
    CHECK(run({"spates", example("mill-brook-flows.csv"), "--rise", "1"}).code == bw::cli::usage);
}

TEST_CASE("lowflow gives the river's dry spells and its base flow") {
    Ran r = run({"lowflow", example("mill-brook-flows.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("record            mill-brook-flows.csv\nQ95               "));
    CHECK_THAT(r.out, ContainsSubstring("mean 7-day least  "));
    CHECK_THAT(r.out, ContainsSubstring("\n2021  "));
    CHECK_THAT(r.out, ContainsSubstring("\n2023  "));
    Ran j = run({"lowflow", example("mill-brook-flows.csv"), "--days", "30", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"base_flow_index\": "));
    CHECK_THAT(j.out, ContainsSubstring("\"days\": 30"));
    CHECK(run({"lowflow", example("mill-brook-flows.csv"), "--days", "0"}).code == bw::cli::usage);
}

TEST_CASE("water sums up a temperature record and what it does to each fish's burst") {
    Ran r = run({"water", example("mill-brook-temperatures.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("days     1095, 2021-01-01 to 2023-12-31\ncoldest  "));
    CHECK_THAT(r.out, ContainsSubstring("\nJul    "));
    CHECK_THAT(r.out, ContainsSubstring("fish         runs        coldest C"));
    Ran j = run({"water", example("mill-brook-temperatures.csv"), "--fish", "dace", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"burst_then_m_per_s\": "));
    CHECK(run({"water", example("mill-brook-flows.csv")}).code == bw::cli::failed);
}

TEST_CASE("spates and the driest spells drawn") {
    std::string path = "hydrology-test.svg";
    CHECK(run({"spates", example("mill-brook-flows.csv"), "--svg", path}).code == bw::cli::ok);
    std::string spates = testing::slurp(path);
    CHECK_THAT(spates, ContainsSubstring("Spates in mill-brook-flows.csv"));
    CHECK_THAT(spates, ContainsSubstring(">spate peaks</text>"));
    CHECK(run({"lowflow", example("mill-brook-flows.csv"), "--svg", path}).code == bw::cli::ok);
    std::string low = testing::slurp(path);
    CHECK_THAT(low, ContainsSubstring("Each year's driest 7 days"));
    CHECK_THAT(low, ContainsSubstring(">2022</text>"));
}

TEST_CASE("lowflow's years as a table for a spreadsheet") {
    Ran r = run({"lowflow", example("ford-weir-flows.csv"), "--days", "14", "--csv"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("year,least 14-day mean m3/s\n2021,"));
    CHECK_THAT(r.out, ContainsSubstring("\n2023,"));
}

TEST_CASE("water drawn and as a table") {
    std::string path = "water-test.svg";
    CHECK(run({"water", example("mill-brook-temperatures.csv"), "--svg", path}).code ==
          bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("The water through the year"));
    CHECK_THAT(svg, ContainsSubstring(">Jul</text>"));
    Ran c = run({"water", example("mill-brook-temperatures.csv"), "--csv"});
    CHECK_THAT(c.out, StartsWith("month,mean C\nJan,"));
    // a row for each month and the heading
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 13);
    // July is warmer than January on any river
    auto mean_of = [&](const std::string& month) {
        auto at = c.out.find("\n" + month + ",") + month.size() + 2;
        return std::stod(c.out.substr(at, c.out.find('\n', at) - at));
    };
    CHECK(mean_of("Jul") > mean_of("Jan"));
}
