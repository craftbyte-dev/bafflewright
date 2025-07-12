#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::Ran;
using testing::run;

TEST_CASE("denil lays a Denil pass out in flights") {
    Ran r = run({"denil", "--head", "3"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("channel        20.22 m at 1:6.7 (15.0%)\n"));
    CHECK_THAT(r.out, ContainsSubstring("speed          1.27 m/s"));
    CHECK_THAT(r.out, ContainsSubstring("set by brown-trout"));
    CHECK_THAT(r.out, ContainsSubstring("salmon       without end  gets up"));
    Ran chub = run({"denil", "--head", "3", "--fish", "chub,dace", "--slope", "1:8", "--depth",
                    "0.5", "--temperature", "12", "--json"});
    CHECK(chub.code == bw::cli::ok);
    CHECK_THAT(chub.out, ContainsSubstring("\"slope\": 0.125"));
    CHECK_THAT(chub.out, ContainsSubstring("\"resting_pools\": "));
    CHECK(run({"denil", "--head", "2", "--fish", "bullhead", "--slope", "25%", "--opening", "0.9",
               "--depth", "1.2", "--temperature", "8"})
              .code == bw::cli::failed);
    CHECK(run({"denil"}).code == bw::cli::usage);
    CHECK(run({"denil", "--head", "2", "--slope", "steep"}).code == bw::cli::usage);
    CHECK(run({"denil", "--head", "2", "--slope", "40%"}).code == bw::cli::failed);
}

TEST_CASE("bypass gives the water down a nature-like channel and the fish it lets up") {
    Ran r = run({"bypass", "--head", "2.4", "--flow", "1.1", "--bed", "1"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("channel    240.00 m at 1:100 (1.0%)\n"));
    CHECK_THAT(r.out, ContainsSubstring("roughness  0.038 from the stones"));
    CHECK_THAT(r.out, ContainsSubstring("salmon"));
    Ran shallow =
        run({"bypass", "--head", "2.4", "--flow", "0.2", "--bed", "3", "--fish", "salmon"});
    CHECK(shallow.code == bw::cli::findings);
    CHECK_THAT(shallow.out, ContainsSubstring("too shallow"));
    Ran rough = run({"bypass", "--head", "2.4", "--flow", "2", "--bed", "2", "--slope", "6%",
                     "--fish", "roach", "--json"});
    CHECK(rough.code == bw::cli::findings);
    CHECK_THAT(rough.out, ContainsSubstring("\"verdict\": \"too rough\""));
    CHECK(run({"bypass", "--head", "2.4", "--flow", "0.6"}).code == bw::cli::usage);
    CHECK(run({"bypass", "--head", "2.4", "--flow", "0.6", "--bed", "2", "--stones", "0.2",
               "--roughness", "0.04"})
              .code == bw::cli::usage);
    CHECK(run({"bypass", "--head", "2.4", "--flow", "0.6", "--bed", "2", "--roughness", "0.9"})
              .code == bw::cli::failed);
}

TEST_CASE("culvert gives each fish's way through a road culvert") {
    Ran r = run({"culvert", "--length", "12", "--span", "1.5", "--flow", "2.5", "--slope", "0.5%",
                 "--fish", "salmon,sea-trout"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("barrel  12.00 m long, 1.50 m wide at 1:200 (0.5%)\n"));
    CHECK_THAT(r.out, ContainsSubstring("outlet  at the water below"));
    Ran perched = run({"culvert", "--length", "12", "--span", "1.5", "--flow", "2.5", "--slope",
                       "0.5%", "--perch", "0.4"});
    CHECK(perched.code == bw::cli::findings);
    CHECK_THAT(perched.out, ContainsSubstring("chub         -        "));
    CHECK_THAT(perched.out, ContainsSubstring("the fall"));
    CHECK_THAT(run({"culvert", "--length", "60", "--span", "1.2", "--flow", "1.5", "--slope", "4%",
                    "--roughness", "0.013", "--json"})
                   .out,
               ContainsSubstring("\"verdict\": \"too fast\""));
    CHECK(run({"culvert", "--length", "12"}).code == bw::cli::usage);
}

TEST_CASE("eel lays a ramp for eels over a weir") {
    Ran r = run({"eel", "--head", "2"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out,
               StartsWith("ramp            4.00 m along its slope at 30 degrees, 0.30 m wide\n"));
    CHECK_THAT(r.out, ContainsSubstring("wetted by       1.20 L/s"));
    Ran steep = run(
        {"eel", "--head", "2", "--substrate", "large-studs", "--angle", "40", "--least", "15cm"});
    CHECK(steep.code == bw::cli::findings);
    CHECK_THAT(steep.out, ContainsSubstring("lay it at 35 degrees or less"));
    Ran small = run({"eel", "--head", "4", "--substrate", "small-studs", "--json"});
    CHECK(small.code == bw::cli::findings);
    CHECK_THAT(small.out, ContainsSubstring("\"serves\": false"));
    CHECK(run({"eel"}).code == bw::cli::usage);
    CHECK(run({"eel", "--head", "2", "--substrate", "moss"}).code == bw::cli::usage);
}

TEST_CASE("lock gives a fish lock's cycle and the fish it lifts in a day") {
    Ran r = run({"lock", "--head", "6"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("chamber   20.0 m2, 1.50 m of water when empty\n"));
    CHECK_THAT(r.out, ContainsSubstring("fills in  "));
    Ran busy = run({"lock", "--head", "6", "--peak", "5000", "--json"});
    CHECK(busy.code == bw::cli::findings);
    CHECK_THAT(busy.out, ContainsSubstring("\"cycles_a_day\": "));
    Ran quick =
        run({"lock", "--head", "6", "--attract", "10min", "--exit", "5min", "--peak", "50"});
    CHECK_THAT(quick.out, ContainsSubstring("busiest day  50 fish, within it"));
    CHECK(run({"lock"}).code == bw::cli::usage);
    CHECK(run({"lock", "--head", "6", "--valve", "30"}).code == bw::cli::failed);
}

TEST_CASE("culvert over the days of each fish's run") {
    Ran r = run({"culvert", "--length", "12", "--span", "1.5", "--slope", "0.5%", "--flows",
                 testing::example("mill-brook-flows.csv"), "--fish", "salmon,dace"});
    CHECK_THAT(r.out, StartsWith("Through the culvert on the days of mill-brook-flows.csv:\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("salmon  Apr to Dec   825"));
    Ran j = run({"culvert", "--length", "12", "--span", "1.5", "--flows",
                 testing::example("mill-brook-flows.csv"), "--share", "50", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"share_through\": "));
    CHECK(run({"culvert", "--length", "12", "--span", "1.5", "--flow", "2", "--flows",
               testing::example("mill-brook-flows.csv")})
              .code == bw::cli::usage);
    CHECK(run({"culvert", "--length", "12", "--span", "1.5", "--flows",
               testing::example("mill-brook-flows.csv"), "--share", "0"})
              .code == bw::cli::usage);
}

TEST_CASE("denil sized for a site and written as its pass") {
    std::string site = testing::example("garth-beck.ini");
    Ran r = run({"denil", "--site", site, "--opening", "0.45", "--slope", "1:6"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("opening        0.45 m wide, 0.45 m of water"));
    Ran ini = run({"denil", "--site", site, "--opening", "0.45", "--slope", "1:6", "--ini"});
    CHECK_THAT(ini.out, StartsWith("[pass]\ntype = denil\nslope = 16.7%\nopening = 0.45\n"));
    CHECK(run({"denil", "--head", "2", "--ini"}).code == bw::cli::usage);
    CHECK(run({"denil", "--head", "2", "--site", site}).code == bw::cli::usage);
    // the example's own pass keeps every rule
    CHECK(run({"check", site}).code == bw::cli::ok);
    CHECK_THAT(run({"profile", site}).out, ContainsSubstring("channel  "));
}
