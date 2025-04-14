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
