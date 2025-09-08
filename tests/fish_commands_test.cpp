#include <algorithm>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::Ran;
using testing::run;

TEST_CASE("swim gives a fish's speeds and how long it holds them") {
    Ran r = run({"swim", "salmon"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("fish                 Atlantic salmon, 0.90 m\n"));
    CHECK_THAT(r.out, ContainsSubstring("burst                5.72 m/s"));
    CHECK_THAT(r.out, ContainsSubstring("muscle contracts in  55.0 ms"));
    // the first speed is the cruise, held without end, the last the burst
    CHECK_THAT(r.out, ContainsSubstring("1.80        2.0  without end"));
    CHECK_THAT(r.out, ContainsSubstring("5.72        6.4"));
    Ran small = run({"swim", "salmon", "--length", "30cm", "--steps", "2"});
    CHECK_THAT(small.out, StartsWith("fish                 Atlantic salmon, 0.30 m\n"));
    CHECK(std::count(small.out.begin(), small.out.end(), '\n') == 10);
    CHECK_THAT(run({"swim", "eel", "--json"}).out, ContainsSubstring("\"kind\": \"swim\""));
    CHECK(run({"swim", "salmon", "--length", "4m"}).code == bw::cli::usage);
    CHECK(run({"swim", "salmon", "--steps", "1"}).code == bw::cli::usage);
    CHECK_THAT(run({"swim"}).err, StartsWith("bafflewright swim: give the fish\n"));
}

TEST_CASE("reach gives how far a fish gets against water") {
    Ran r = run({"reach", "salmon", "--water", "4"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("swims at         4.76 m/s\n"));
    CHECK_THAT(r.out, ContainsSubstring("over the ground  0.76 m/s"));
    Ran slow = run({"reach", "salmon", "--water", "1"});
    CHECK_THAT(slow.out, ContainsSubstring("goes as far as it needs"));
    Ran none = run({"reach", "roach", "--water", "3"});
    CHECK(none.code == bw::cli::findings);
    CHECK_THAT(none.out, ContainsSubstring("it does not get up"));
    CHECK_THAT(run({"reach", "roach", "--water", "3", "--json"}).out,
               ContainsSubstring("\"stopped\": true"));
}

TEST_CASE("reach gives the fastest water a fish gets up a run") {
    Ran r = run({"reach", "chub", "--distance", "10m", "--temperature", "12"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("A chub of 0.50 m gets up 10.00 m of water running at up to "));
    CHECK_THAT(run({"reach", "chub", "--distance", "10", "--json"}).out,
               ContainsSubstring("\"fastest_water_m_per_s\": "));
    CHECK(run({"reach", "chub"}).code == bw::cli::usage);
    CHECK(run({"reach", "chub", "--water", "1", "--distance", "5"}).code == bw::cli::usage);
    CHECK(run({"reach", "chub", "--distance", "0"}).code == bw::cli::usage);
    CHECK(run({"reach", "chub", "--water", "-1"}).code == bw::cli::usage);
}

TEST_CASE("needs gives what a pass must give its fish, and the fish that sets each") {
    Ran r = run({"needs", "--fish", "salmon,chub,roach"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("the pass gives      at most or least  set by\n"));
    CHECK_THAT(r.out, ContainsSubstring("step between pools  at most 0.10 m    roach"));
    CHECK_THAT(r.out, ContainsSubstring("pool length         at least 2.70 m   salmon"));
    CHECK_THAT(r.out, ContainsSubstring("water depth         at least 0.50 m   the least depth"));
    Ran j = run({"needs", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"drop_by\": \"chub\""));
    CHECK(run({"needs", "--fish", ""}).code == bw::cli::usage);
}

TEST_CASE("leap gives how high a fish leaps and the pool it needs") {
    Ran r = run({"leap", "salmon", "--fall", "0.8"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("leaps       1.25 m at 60 degrees"));
    CHECK_THAT(r.out, ContainsSubstring("fall        0.80 m, cleared"));
    CHECK_THAT(r.out, ContainsSubstring("pool below  at least 1.00 m"));
    Ran high = run({"leap", "brown-trout", "--fall", "1.5", "--temperature", "5"});
    CHECK(high.code == bw::cli::findings);
    CHECK_THAT(high.out, ContainsSubstring("too high"));
    Ran chub = run({"leap", "chub", "--fall", "0.2"});
    CHECK(chub.code == bw::cli::findings);
    CHECK_THAT(chub.out, ContainsSubstring("does not leap"));
    CHECK(run({"leap", "chub"}).code == bw::cli::ok);
    CHECK_THAT(run({"leap", "salmon", "--angle", "90", "--json"}).out,
               ContainsSubstring("\"height_m\": "));
    CHECK(run({"leap", "salmon", "--angle", "120"}).code == bw::cli::usage);
}

TEST_CASE("reach gives the fastest water over runs from a metre to two hundred") {
    Ran r = run({"reach", "grayling", "--curve"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out,
               StartsWith("The fastest water a grayling of 0.45 m gets up a run at 10 C:\n"));
    CHECK_THAT(r.out, ContainsSubstring("run m  water m/s\n    1"));
    CHECK_THAT(r.out, ContainsSubstring("\n  200  "));
    CHECK_THAT(run({"reach", "eel", "--curve", "--json"}).out, ContainsSubstring("\"curve\": ["));
    std::string path = "reach-test.svg";
    Ran drawn = run({"reach", "salmon", "--svg", path});
    CHECK(drawn.code == bw::cli::ok);
    CHECK(drawn.out.empty());
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring(">15 C</text>"));
    CHECK(run({"reach", "salmon", "--curve", "--water", "2"}).code == bw::cli::usage);
}

TEST_CASE("species gives every fish's speeds in the water") {
    Ran r = run({"species", "--speeds", "--temperature", "6"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("In water at 6 C:\n\nkey "));
    CHECK_THAT(r.out, ContainsSubstring("\nallis-shad "));
    CHECK_THAT(r.out, ContainsSubstring("\nbrook-lamprey "));
    Ran shad = run({"species", "--speeds", "--group", "shad", "--json"});
    CHECK_THAT(shad.out, ContainsSubstring("\"key\": \"twaite-shad\""));
    CHECK_THAT(shad.out, ContainsSubstring("\"key\": \"allis-shad\""));
    CHECK(shad.out.find("salmon") == std::string::npos);
}

TEST_CASE("swim drawn, and a leap through the year's water") {
    std::string path = "swim-test.svg";
    CHECK(run({"swim", "grayling", "--svg", path}).code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("How far a grayling swims before it tires"));
    CHECK_THAT(svg, ContainsSubstring(">in still water</text>"));
    // the drawing takes the fish's own length and the water given
    CHECK(run({"swim", "grayling", "--length", "30cm", "--temperature", "5", "--svg", path}).code ==
          bw::cli::ok);
    CHECK_THAT(testing::slurp(path), ContainsSubstring("<polyline"));
    Ran r = run({"leap", "salmon", "--curve"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("water C  burst m/s  leaps m  from a pool of m\n      2"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 11);
    CHECK_THAT(run({"leap", "sea-trout", "--curve", "--json"}).out,
               ContainsSubstring("\"curve\": ["));
    // a salmon leaps higher in warm water than in cold
    auto height = [&](const std::string& c) {
        auto at = r.out.find("\n" + std::string(7 - c.size(), ' ') + c + "  ");
        std::string row = r.out.substr(at + 1, r.out.find('\n', at + 1) - at - 1);
        return std::stod(row.substr(19, 7));
    };
    CHECK(height("20") > height("2"));
    CHECK(run({"leap", "chub", "--curve"}).out.find("0.00") != std::string::npos);
}

TEST_CASE("needs for each kind of pass") {
    Ran weirs = run({"needs", "--pass", "pool-weir", "--fish", "salmon,chub"});
    CHECK(weirs.code == bw::cli::ok);
    CHECK_THAT(weirs.out, StartsWith("A pool-weir pass for these fish gives:\n\n"));
    CHECK_THAT(weirs.out, ContainsSubstring("water over a notch  at least 0.40 m"));
    Ran denil = run({"needs", "--pass", "denil", "--fish", "sea-trout"});
    CHECK_THAT(denil.out, ContainsSubstring("each flight"));
    CHECK_THAT(run({"needs", "--pass", "bypass", "--json"}).out,
               ContainsSubstring("\"pass\": \"bypass\""));
    CHECK_THAT(run({"needs", "--pass", "vertical-slot"}).out, ContainsSubstring("slot  "));
    CHECK(run({"needs", "--pass", "ladder"}).code == bw::cli::usage);
    // a pool and weir pass asks more water over its notches of a deep fish
    Ran bream = run({"needs", "--pass", "pool-weir", "--fish", "bream"});
    CHECK_THAT(bream.out, ContainsSubstring("water over a notch  at least 0.42 m"));
    Ran small = run({"needs", "--pass", "pool-weir", "--fish", "bullhead"});
    CHECK_THAT(small.out, ContainsSubstring("water over a notch  at least 0.20 m"));
    // and every kind's figures come as a document too
    for (const char* kind : {"vertical-slot", "pool-weir", "bypass", "denil"}) {
        CHECK_THAT(run({"needs", "--pass", kind, "--json"}).out, ContainsSubstring("\"needs\": {"));
    }
}
