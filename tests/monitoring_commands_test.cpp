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

TEST_CASE("counts gives each fish's run in each year and when it ran") {
    Ran r = run({"counts", example("mill-brook-counts.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("fish       year   up  down  first"));
    CHECK_THAT(r.out, ContainsSubstring("\nsalmon     2021  168"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 7);
    Ran trout = run({"counts", example("mill-brook-counts.csv"), "--fish", "sea-trout", "--csv"});
    CHECK_THAT(trout.out, StartsWith("fish,year,up,down,first,5%,half,95%,last,peak,days\n"
                                     "sea-trout,2021,175,"));
    CHECK(std::count(trout.out.begin(), trout.out.end(), '\n') == 4);
    Ran j = run({"counts", example("mill-brook-counts.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"half\": \"2021-"));
    Ran none = run({"counts", example("mill-brook-counts.csv"), "--fish", "chub"});
    CHECK(none.code == bw::cli::failed);
    CHECK_THAT(none.err, ContainsSubstring("no run of those fish"));
    CHECK(run({"counts", example("mill-brook-counts.csv"), "--fish", "cod"}).code ==
          bw::cli::usage);
}

TEST_CASE("counts against the bands of the river's flows") {
    Ran r = run({"counts", example("mill-brook-counts.csv"), "--flows",
                 example("mill-brook-flows.csv"), "--fish", "salmon"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out,
               StartsWith("fish    band         flow m3/s       days  fish up  preference\n"));
    CHECK_THAT(r.out, ContainsSubstring("salmon  Q0 to Q10  "));
    CHECK_THAT(r.out, ContainsSubstring("salmon  Q95 to Q100"));
    Ran j = run({"counts", example("mill-brook-counts.csv"), "--flows",
                 example("mill-brook-flows.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"fish\": \"sea-trout\""));
    CHECK_THAT(j.out, ContainsSubstring("\"preference\": "));
    Ran c = run({"counts", example("mill-brook-counts.csv"), "--flows",
                 example("mill-brook-flows.csv"), "--csv", "--fish", "salmon"});
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 7);
}

TEST_CASE("tags gives how well tagged fish found and climbed the pass") {
    Ran r = run({"tags", example("mill-brook-tags.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("tags              54 seen\ncame to the weir  54\n"));
    CHECK_THAT(r.out, ContainsSubstring("entered the pass  49, 91% of those that came"));
    CHECK_THAT(r.out, ContainsSubstring("left the top      41, 84% of those that entered"));
    CHECK_THAT(r.out, ContainsSubstring("hours to enter    "));
    Ran j = run({"tags", example("mill-brook-tags.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"overall\": "));
    Ran c = run({"tags", example("mill-brook-tags.csv"), "--csv"});
    CHECK_THAT(c.out, StartsWith("tag,approached,entered,exited,last seen\n"));
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 55);
    // named otherwise, the antennas see nothing
    Ran none = run({"tags", example("mill-brook-tags.csv"), "--approach", "a", "--entrance", "b",
                    "--exit", "c"});
    CHECK(none.code == bw::cli::failed);
    CHECK(run({"tags", example("mill-brook-tags.csv"), "--exit", "approach"}).code ==
          bw::cli::usage);
}

TEST_CASE("tags gives the share still below the top over the hours") {
    Ran r = run({"tags", example("mill-brook-tags.csv"), "--survival"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("half through by "));
    CHECK_THAT(r.out, ContainsSubstring("hours  watched  passed  still below"));
    Ran j = run({"tags", example("mill-brook-tags.csv"), "--survival", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"median_hours\": "));
    Ran c = run({"tags", example("mill-brook-tags.csv"), "--survival", "--csv"});
    // a step for each of the 41 that passed, unless two passed at once
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 42);
    std::string path = "survival-test.svg";
    CHECK(run({"tags", example("mill-brook-tags.csv"), "--svg", path}).code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Fish still below the top of the pass"));
}

TEST_CASE("tags gives how well each antenna sees the fish") {
    Ran r = run({"tags", example("mill-brook-tags.csv"), "--antennas"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("antenna   went by  seen  efficiency\napproach  "));
    CHECK_THAT(r.out, ContainsSubstring("no antenna lies beyond it"));
    CHECK_THAT(run({"tags", example("mill-brook-tags.csv"), "--antennas", "--json"}).out,
               ContainsSubstring("\"antenna\": \"entrance\""));
}

TEST_CASE("counts on spates, and the runs drawn") {
    Ran r = run(
        {"counts", example("mill-brook-counts.csv"), "--spates", example("mill-brook-flows.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("fish       fish up  on spates  days  spate days  lift\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nsalmon         523"));
    CHECK_THAT(run({"counts", example("mill-brook-counts.csv"), "--spates",
                    example("mill-brook-flows.csv"), "--json"})
                   .out,
               ContainsSubstring("\"lift\": "));
    CHECK(run({"counts", example("mill-brook-counts.csv"), "--spates",
               example("mill-brook-flows.csv"), "--flows", example("mill-brook-flows.csv")})
              .code == bw::cli::usage);
    std::string path = "runs-test.svg";
    CHECK(run({"counts", example("mill-brook-counts.csv"), "--svg", path}).code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring(">sea-trout 2023</text>"));
}

TEST_CASE("tags gives the hours of the day fish move") {
    Ran r = run({"tags", example("mill-brook-tags.csv"), "--hours"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("hour   entered  left the top\n00:00  "));
    CHECK_THAT(r.out, ContainsSubstring("\n23:00  "));
    CHECK_THAT(r.out, ContainsSubstring("% of the fish left the top between 20:00 and 06:00."));
    CHECK_THAT(run({"tags", example("mill-brook-tags.csv"), "--hours", "--json"}).out,
               ContainsSubstring("\"night_share\": "));
}

TEST_CASE("counts gives the busiest days, and lock takes its busiest day from them") {
    Ran r = run({"counts", example("mill-brook-counts.csv"), "--busiest", "3"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("day         fish up\n"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 4);
    CHECK_THAT(run({"counts", example("mill-brook-counts.csv"), "--busiest", "2", "--json"}).out,
               ContainsSubstring("\"up\": "));
    Ran lock = run({"lock", "--head", "6", "--counts", example("mill-brook-counts.csv")});
    CHECK(lock.code == bw::cli::ok);
    CHECK_THAT(lock.out, ContainsSubstring("busiest day  "));
    CHECK(run({"lock", "--head", "6", "--counts", example("mill-brook-counts.csv"), "--peak", "3"})
              .code == bw::cli::usage);
}

TEST_CASE("counts by the water's temperature") {
    Ran r = run({"counts", example("mill-brook-counts.csv"), "--temperatures",
                 example("mill-brook-temperatures.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("fish       water C   fish up"));
    CHECK_THAT(r.out, ContainsSubstring("\nsalmon     "));
    CHECK_THAT(run({"counts", example("mill-brook-counts.csv"), "--temperatures",
                    example("mill-brook-temperatures.csv"), "--fish", "sea-trout", "--json"})
                   .out,
               ContainsSubstring("\"from_c\": "));
}

TEST_CASE("tags gives the flows tagged fish entered and left at") {
    Ran r =
        run({"tags", example("mill-brook-tags.csv"), "--flows", example("mill-brook-flows.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("flow         entered  left the top\nQ0 to Q10    "));
    CHECK_THAT(r.out, ContainsSubstring("\nQ95 to Q100  "));
    CHECK_THAT(run({"tags", example("mill-brook-tags.csv"), "--flows",
                    example("mill-brook-flows.csv"), "--json"})
                   .out,
               ContainsSubstring("\"band\": \"Q30 to Q70\""));
}
