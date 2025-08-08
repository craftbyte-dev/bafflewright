#include <algorithm>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::Ran;
using testing::run;

TEST_CASE("barrier scores a structure for each fish") {
    Ran r =
        run({"barrier", "--drop", "0.6", "--depth", "0.4", "--pool", "1", "--name", "Mill weir"});
    CHECK(r.code == bw::cli::findings);
    CHECK_THAT(r.out, StartsWith("structure       Mill weir\nfall            0.60 m, upright\n"));
    CHECK_THAT(r.out, ContainsSubstring("salmon          1.0  free  leaps it with room"));
    CHECK_THAT(r.out, ContainsSubstring("chub            0.0  none  an upright fall"));
    Ran glacis = run({"barrier", "--drop", "0.1", "--depth", "0.3", "--slope", "1:10", "--fish",
                      "barbel", "--temperature", "12"});
    CHECK(glacis.code == bw::cli::ok);
    CHECK_THAT(glacis.out, ContainsSubstring("a face at 1:10 (10.0%)"));
    Ran j = run({"barrier", "--drop", "1.6", "--pool", "2.5", "--fish", "salmon", "--json"});
    CHECK(j.code == bw::cli::findings);
    CHECK_THAT(j.out, ContainsSubstring("\"band\": \"none\""));
    CHECK(run({"barrier"}).code == bw::cli::usage);
    CHECK(run({"barrier", "--drop", "1", "--slope", "sheer"}).code == bw::cli::usage);
    CHECK(run({"barrier", "--drop", "-1"}).code == bw::cli::failed);
}

TEST_CASE("network scores every barrier on a river and how connected it is for each fish") {
    Ran r = run({"network", testing::example("mill-brook-river.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("river  9 reaches, 49.0 km from estuary\n"));
    CHECK_THAT(r.out, ContainsSubstring("mill weir     middle main"));
    CHECK_THAT(r.out, ContainsSubstring("fish         reached km  DCI sea  DCI river"));
    Ran j =
        run({"network", testing::example("mill-brook-river.csv"), "--fish", "salmon", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"dci_diadromous\": "));
    CHECK_THAT(j.out, ContainsSubstring("\"barrier\": \"road culvert\""));
    CHECK(run({"network", "no-such-river.csv"}).code == bw::cli::failed);
    CHECK(run({"network"}).code == bw::cli::usage);
}

TEST_CASE("priority chooses the barriers to ease within a budget") {
    std::string river = testing::example("mill-brook-river.csv");
    Ran r = run({"priority", river, "--budget", "200000"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("budget    200000, "));
    CHECK_THAT(r.out, ContainsSubstring("chosen    greedily, the best value first"));
    CHECK_THAT(r.out, ContainsSubstring("order  barrier"));
    Ran e = run({"priority", river, "--budget", "200000", "--exact", "--json"});
    CHECK_THAT(e.out, ContainsSubstring("\"method\": \"exact\""));
    Ran none = run({"priority", river, "--budget", "1000"});
    CHECK_THAT(none.out, ContainsSubstring("The budget eases no barrier."));
    CHECK(run({"priority", river}).code == bw::cli::usage);
    CHECK(run({"priority", river, "--budget", "100", "--to", "2"}).code == bw::cli::usage);
}

TEST_CASE("network draws the river as a tree of reaches") {
    std::string path = "river-test.svg";
    Ran r =
        run({"network", testing::example("mill-brook-river.csv"), "--fish", "chub", "--svg", path});
    CHECK(r.code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Reaches and barriers for chub"));
    CHECK_THAT(svg, ContainsSubstring(">west moor</text>"));
    CHECK_THAT(svg, ContainsSubstring("mill weir 0.0"));
    // a box for each reach and an arrow for each but the mouth
    std::size_t boxes = 0;
    for (std::size_t at = svg.find("rx=\"6\""); at != std::string::npos;
         at = svg.find("rx=\"6\"", at + 1)) {
        ++boxes;
    }
    CHECK(boxes == 9);
    CHECK_THAT(svg, ContainsSubstring("#b0413e"));
}

TEST_CASE("priority over a list of budgets, and the barriers as a table") {
    std::string river = testing::example("mill-brook-river.csv");
    Ran r = run({"priority", river, "--budgets", "0,50000,200000,1000000"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith(" budget   spent  barriers  worth\n      0       0         0"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 5);
    CHECK_THAT(run({"priority", river, "--budgets", "100000", "--exact", "--json"}).out,
               ContainsSubstring("\"budgets\": ["));
    CHECK(run({"priority", river, "--budgets", "1,x"}).code == bw::cli::usage);
    CHECK(run({"priority", river, "--budgets", "1", "--budget", "2"}).code == bw::cli::usage);
    Ran c = run({"network", river, "--csv", "--fish", "salmon"});
    CHECK_THAT(c.out,
               StartsWith("barrier,reach,drop m,salmon\ntidal sluice,lower main,0.40,1.0\n"));
}

TEST_CASE("barrier scores a whole survey") {
    Ran r = run({"barrier", "--survey", testing::example("mill-brook-survey.csv"), "--fish",
                 "salmon,chub"});
    CHECK(r.code == bw::cli::findings);
    CHECK_THAT(r.out, StartsWith("structure           drop m  salmon  chub\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nbridge footing        0.10     1.0   1.0\n"));
    CHECK_THAT(
        run({"barrier", "--survey", testing::example("mill-brook-survey.csv"), "--json"}).out,
        ContainsSubstring("\"structure\": \"old mill\""));
    CHECK(run({"barrier", "--survey", testing::example("mill-brook-survey.csv"), "--drop", "1"})
              .code == bw::cli::usage);
}

TEST_CASE("network gives the way from the mouth to a reach") {
    std::string river = testing::example("mill-brook-river.csv");
    Ran r = run({"network", river, "--to", "headwaters", "--fish", "salmon,brown-trout"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("From the mouth to headwaters, with 6.0 km of river at and above "
                                 "it;"));
    CHECK_THAT(r.out, ContainsSubstring("\ntidal sluice  lower main"));
    CHECK_THAT(r.out, ContainsSubstring("\nford          headwaters"));
    CHECK_THAT(run({"network", river, "--to", "west moor", "--json"}).out,
               ContainsSubstring("\"above_m\": 4000.0"));
    CHECK(run({"network", river, "--to", "headwater"}).code == bw::cli::usage);
}
