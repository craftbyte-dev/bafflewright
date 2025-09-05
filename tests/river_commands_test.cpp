#include <algorithm>
#include <string>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/site.hpp"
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

TEST_CASE("rating fits the water's rise below a weir to its gaugings") {
    Ran r = run({"rating", example("mill-brook-gaugings.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("gaugings  12\nrating    Q = "));
    CHECK_THAT(r.out, ContainsSubstring(", the best fit\n"));
    CHECK_THAT(r.out, ContainsSubstring("flow m3/s  level m"));
    Ran given =
        run({"rating", example("mill-brook-gaugings.csv"), "--datum", "10.1", "--at", "4,250l/s"});
    CHECK_THAT(given.out, ContainsSubstring("datum     10.100 m, as given\n"));
    CHECK_THAT(given.out, ContainsSubstring("    0.250  "));
    CHECK_THAT(run({"rating", example("mill-brook-gaugings.csv"), "--json"}).out,
               ContainsSubstring("\"datum_fitted\": true"));
    CHECK(run({"rating", example("mill-brook-gaugings.csv"), "--at", "0"}).code == bw::cli::usage);
    CHECK(run({"rating", example("mill-brook-gaugings.csv"), "--at", "x"}).code == bw::cli::usage);
    CHECK(run({"rating", example("mill-brook-gaugings.csv"), "--datum", "11"}).code ==
          bw::cli::failed);
}

TEST_CASE("site gives the levels either side of the weir over the river's flows") {
    Ran r = run({"site", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site   Mill Brook mill weir\n"
                                 "weir   crest 12.90 m, 18.00 m wide\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("fish   salmon, sea-trout, brown-trout, grayling, chub, dace"));
    CHECK_THAT(r.out, ContainsSubstring("flow    m3/s  above m  below m  head m"));
    CHECK_THAT(r.out, ContainsSubstring("\nQ95 "));
    Ran j = run({"site", example("mill-brook.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"exceeded\": \"Q50\""));
    CHECK(run({"site", "no-such-site.ini"}).code == bw::cli::failed);
}

TEST_CASE("flows draws its duration curve") {
    std::string path = "flows-test.svg";
    Ran r = run({"flows", example("mill-brook-flows.csv"), "--fish", "salmon", "--svg", path});
    CHECK(r.code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, StartsWith("<svg xmlns="));
    CHECK_THAT(svg, ContainsSubstring("Flow duration, mill-brook-flows.csv, Apr to Dec"));
    CHECK_THAT(svg, ContainsSubstring(">Q95</text>"));
    CHECK(run({"flows", example("mill-brook-flows.csv"), "--svg", "no-such-folder/x.svg"}).code ==
          bw::cli::failed);
}

TEST_CASE("site as a table and drawn") {
    Ran c = run({"site", example("mill-brook.ini"), "--csv"});
    CHECK(c.code == bw::cli::ok);
    CHECK_THAT(c.out, StartsWith("flow,m3/s,above m,below m,head m\nQ5,"));
    std::string path = "site-test.svg";
    CHECK(run({"site", example("mill-brook.ini"), "--svg", path}).code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Levels at Mill Brook mill weir"));
    CHECK_THAT(svg, ContainsSubstring(">crest</text>"));
    CHECK_THAT(svg, ContainsSubstring(">below the weir</text>"));
}

TEST_CASE("rating draws its curve through the gaugings") {
    std::string path = "rating-test.svg";
    CHECK(run({"rating", example("mill-brook-gaugings.csv"), "--svg", path}).code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Rating fitted to 12 gaugings"));
    CHECK_THAT(svg, ContainsSubstring(">gaugings</text>"));
}

TEST_CASE("flows of a drier river") {
    Ran now = run({"flows", example("mill-brook-flows.csv"), "--json"});
    Ran dry = run({"flows", example("mill-brook-flows.csv"), "--scale", "0.5", "--json"});
    auto mean = [](const std::string& out) {
        auto at = out.find("\"mean_m3_per_s\": ") + 17;
        return std::stod(out.substr(at, out.find(',', at) - at));
    };
    CHECK(mean(dry.out) == Catch::Approx(mean(now.out) / 2).epsilon(1e-9));
    Ran drought = run({"flows", example("mill-brook-flows.csv"), "--low-flows", "0.5"});
    CHECK(drought.code == bw::cli::ok);
    CHECK(run({"flows", example("mill-brook-flows.csv"), "--scale", "20"}).code == bw::cli::usage);
}

TEST_CASE("rating gives each gauging beside the flow it rates at") {
    Ran r = run({"rating", example("mill-brook-gaugings.csv"), "--residuals"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("level m  gauged m3/s  rated m3/s  departure\n"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 15);
    CHECK_THAT(r.out, ContainsSubstring("% from the rating."));
    CHECK_THAT(run({"rating", example("mill-brook-gaugings.csv"), "--residuals", "--json"}).out,
               ContainsSubstring("\"worst_departure\": "));
}

TEST_CASE("site writes a template of a site file, which reads") {
    Ran r = run({"site", "--template"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("# A site file for bafflewright"));
    CHECK_THAT(r.out, ContainsSubstring("\n[pass]\n"));
    // the template reads as a site file, but for its flow record
    std::string text = r.out;
    text.erase(text.find("flows = flows.csv\n"), 18);
    bw::site::File f = bw::site::parse(text);
    CHECK(f.site.name == "the weir");
    CHECK(bw::pass::of(f).slots == 20);
    CHECK(run({"site", "--template", example("mill-brook.ini")}).code == bw::cli::usage);
}

TEST_CASE("site checks its rating against the gaugings") {
    Ran r =
        run({"site", example("mill-brook.ini"), "--gaugings", example("mill-brook-gaugings.csv")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("flow m3/s  gauged m  rated m   off m\n"));
    CHECK_THAT(r.out, ContainsSubstring("The rating lies within "));
    // the ford's rating is not the mill brook's
    Ran wrong = run({"site", example("ford-weir.ini"), "--gaugings",
                     example("mill-brook-gaugings.csv"), "--json"});
    CHECK(wrong.code == bw::cli::findings);
    CHECK_THAT(wrong.out, ContainsSubstring("\"worst_m\": "));
    Ran c = run({"site", example("mill-brook.ini"), "--gaugings",
                 example("mill-brook-gaugings.csv"), "--csv"});
    CHECK_THAT(c.out, StartsWith("flow m3/s,gauged m,rated m,off m\n0.945,10.401,"));
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 13);
}
