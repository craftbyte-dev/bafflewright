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
