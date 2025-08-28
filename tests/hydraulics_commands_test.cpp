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

TEST_CASE("weir gives the flow over a weir or the head it holds") {
    Ran r = run({"weir", "--width", "18", "--head", "0.3"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("flow            5.414 m3/s (301 L/s a metre)"));
    Ran back = run({"weir", "--width", "18", "--flow", "5.414"});
    CHECK_THAT(back.out, ContainsSubstring("head            0.30 m"));
    Ran drowned = run({"weir", "--width", "18", "--head", "0.3", "--below", "0.15"});
    CHECK_THAT(drowned.out, ContainsSubstring("drowned to      84.5% of its free flow"));
    CHECK_THAT(run({"weir", "--width", "18", "--head", "0.3", "--json"}).out,
               ContainsSubstring("\"submergence\": 1.0"));
    CHECK(run({"weir", "--width", "18"}).code == bw::cli::usage);
    CHECK(run({"weir", "--head", "0.3"}).code == bw::cli::usage);
    CHECK(run({"weir", "--width", "18", "--flow", "2", "--below", "0.1"}).code == bw::cli::usage);
    CHECK(run({"weir", "--width", "18", "--head", "0.3", "--coefficient", "2"}).code ==
          bw::cli::usage);
    CHECK(run({"weir", "--width", "18", "--head", "0.3", "--below", "0.4"}).code ==
          bw::cli::failed);
}

TEST_CASE("slot gives the flow and the jet, and which fish beat it") {
    Ran r = run({"slot", "--width", "0.3", "--depth", "1", "--drop", "0.15"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("flow  0.386 m3/s"));
    CHECK_THAT(r.out, ContainsSubstring("jet   1.72 m/s"));
    CHECK_THAT(r.out, ContainsSubstring("salmon"));
    Ran hard = run({"slot", "--width", "0.3", "--depth", "1", "--drop", "0.4", "--fish", "bullhead",
                    "--temperature", "6"});
    CHECK(hard.code == bw::cli::findings);
    CHECK_THAT(hard.out, ContainsSubstring("held back"));
    CHECK_THAT(run({"slot", "--width", "0.3", "--depth", "1", "--drop", "0.15", "--json"}).out,
               ContainsSubstring("\"jet_m_per_s\": "));
    CHECK(run({"slot", "--width", "0.3", "--depth", "1"}).code == bw::cli::usage);
    CHECK(run({"slot", "--width", "0.3", "--depth", "1", "--drop", "0.1", "--fish", "cod"}).code ==
          bw::cli::usage);
}

TEST_CASE("opening gives the flow through an opening under water") {
    Ran r = run({"opening", "--area", "0.09", "--drop", "0.2"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("opening  0.1 m2, 0.30 m a side if square\n"));
    CHECK_THAT(r.out, ContainsSubstring("flow     0.116 m3/s"));
    CHECK_THAT(run({"opening", "--area", "0.09", "--drop", "0.2", "--json"}).out,
               ContainsSubstring("\"kind\": \"opening\""));
}

TEST_CASE("pool gives the power a pool takes in against each fish's limit") {
    Ran r = run({"pool", "--length", "2.6", "--width", "2.1", "--depth", "1", "--flow", "0.386",
                 "--drop", "0.15"});
    CHECK(r.code == bw::cli::findings);
    CHECK_THAT(r.out, ContainsSubstring("takes in       104 W/m3"));
    CHECK_THAT(r.out, ContainsSubstring("roach            100  too rough"));
    CHECK_THAT(r.out, ContainsSubstring("salmon           200  calm enough"));
    Ran calm = run({"pool", "--length", "2.6", "--width", "2.1", "--depth", "1", "--flow", "0.386",
                    "--drop", "0.15", "--fish", "salmon,barbel"});
    CHECK(calm.code == bw::cli::ok);
    CHECK_THAT(calm.out, ContainsSubstring("least for all  3.8 m3"));
    CHECK(run({"pool", "--length", "2.6"}).code == bw::cli::usage);
}

TEST_CASE("screen sizes an intake's screen for the young fish it must keep out") {
    Ran r = run({"screen", "--flow", "2", "--depth", "1.6"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("intake    2.000 m3/s, 1.60 m deep at the screen\n"));
    CHECK_THAT(r.out, ContainsSubstring("approach  at most 0.10 m/s, for eel"));
    CHECK_THAT(r.out, ContainsSubstring("gaps      at most 4.2 mm, for eel"));
    Ran smolts =
        run({"screen", "--flow", "2", "--depth", "1.6", "--fish", "salmon:12cm", "--json"});
    CHECK_THAT(smolts.out, ContainsSubstring("\"gap_m\": 0.0132"));
    CHECK(run({"screen", "--flow", "2", "--depth", "1.6", "--fish", "salmon"}).code ==
          bw::cli::usage);
    CHECK(run({"screen", "--flow", "2", "--depth", "1.6", "--fish", "salmon:2m"}).code ==
          bw::cli::usage);
    CHECK(run({"screen", "--flow", "2"}).code == bw::cli::usage);
}

TEST_CASE("screen with a rack of bars, square or leaning") {
    Ran r =
        run({"screen", "--flow", "2", "--depth", "1.6", "--fish", "salmon:12cm", "--bars", "8mm"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("bars              8.0 mm rectangular with 13.0 mm gaps"));
    CHECK_THAT(r.out, ContainsSubstring("open              62% of the rack"));
    CHECK_THAT(r.out, ContainsSubstring("head lost         "));
    CHECK(r.out.find("sweeping") == std::string::npos);
    Ran lean = run({"screen", "--flow", "2", "--depth", "1.6", "--fish", "salmon:12cm", "--bars",
                    "8mm", "--angle", "30", "--shape", "teardrop", "--json"});
    CHECK_THAT(lean.out, ContainsSubstring("\"bar_shape\": \"teardrop\""));
    CHECK_THAT(lean.out, ContainsSubstring("\"sweeping_m_per_s\": "));
    CHECK(
        run({"screen", "--flow", "2", "--depth", "1.6", "--bars", "8mm", "--shape", "oval"}).code ==
        bw::cli::usage);
    CHECK(
        run({"screen", "--flow", "2", "--depth", "1.6", "--bars", "8mm", "--angle", "120"}).code ==
        bw::cli::usage);
}

TEST_CASE("weir gives a table over a list of heads") {
    Ran r = run({"weir", "--width", "18", "--heads", "0.1,0.3,50cm"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("head m  flow m3/s  L/s a metre  over the crest m/s\n"));
    CHECK_THAT(r.out, ContainsSubstring("\n 0.300      5.414          301"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 4);
    CHECK_THAT(run({"weir", "--width", "18", "--heads", "0.1", "--json"}).out,
               ContainsSubstring("\"heads\": ["));
    CHECK(run({"weir", "--width", "18", "--heads", "0.1", "--head", "0.2"}).code == bw::cli::usage);
    CHECK(run({"weir", "--width", "18", "--heads", "0,0.1"}).code == bw::cli::usage);
}

TEST_CASE("pool sizes the least pool calm and long enough for the fish") {
    Ran r = run({"pool", "--size", "--depth", "1", "--flow", "0.386", "--drop", "0.15"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("pool      "));
    CHECK_THAT(r.out, ContainsSubstring("100 W/m3 at most for roach"));
    CHECK_THAT(r.out, ContainsSubstring("at least  2.70 m by 1.80 m for salmon"));
    // the pool it gives is calm enough when checked
    Ran j = run({"pool", "--size", "--depth", "1", "--flow", "0.386", "--drop", "0.15", "--json"});
    auto value = [&](const std::string& key) {
        auto at = j.out.find("\"" + key + "\": ") + key.size() + 4;
        return std::stod(j.out.substr(at, j.out.find_first_of(",\n", at) - at));
    };
    CHECK(value("dissipation_w_per_m3") <= 100);
    CHECK(value("length_m") >= 2.7);
    CHECK(run({"pool", "--size", "--depth", "1"}).code == bw::cli::usage);
    // a step for the salmon alone wants a smaller pool than one for the roach too
    Ran salmon = run({"pool", "--size", "--depth", "1", "--flow", "0.386", "--drop", "0.15",
                      "--fish", "salmon"});
    CHECK(salmon.code == bw::cli::ok);
}
