#include <algorithm>
#include <cstdio>
#include <fstream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("vslot sizes a vertical slot pass for a site's fish") {
    Ran r = run({"vslot", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site            Mill Brook mill weir\n"
                                 "fish run        Feb to Dec\n"));
    CHECK_THAT(r.out, ContainsSubstring(" m\n\nslots           "));
    CHECK_THAT(r.out, ContainsSubstring("slot            0.30 m wide, 0.50 m of water"));
    CHECK_THAT(r.out, ContainsSubstring("W/m3 at most for grayling"));
    Ran j = run({"vslot", example("mill-brook.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"vertical-slot\""));
    CHECK_THAT(j.out, ContainsSubstring("\"slot_m\": 0.3"));
}

TEST_CASE("vslot for other fish and as a pass section") {
    Ran roach = run({"vslot", example("mill-brook.ini"), "--fish", "salmon,roach"});
    CHECK_THAT(roach.out, ContainsSubstring("for roach"));
    Ran ini = run({"vslot", example("mill-brook.ini"), "--ini"});
    CHECK_THAT(ini.out, StartsWith("[pass]\ntype = vertical-slot\nslots = "));
    CHECK_THAT(ini.out, ContainsSubstring("\nslot = 0.30\n"));
    CHECK(run({"vslot", example("mill-brook.ini"), "--fish", "cod"}).code == bw::cli::usage);
    CHECK(run({"vslot", example("mill-brook.ini"), "--low", "95", "--high", "10"}).code ==
          bw::cli::usage);
    CHECK(run({"vslot"}).code == bw::cli::usage);
}

TEST_CASE("profile gives the water through the pass at a river flow") {
    Ran r = run({"profile", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("river             Q50, 3.969 m3/s\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("slot  sill m  above m  depth m  step m  jet m/s  pool W/m3"));
    CHECK_THAT(r.out, ContainsSubstring("\n  20  10.033 "));
    CHECK_THAT(r.out, ContainsSubstring("largest step   "));
    Ran low = run({"profile", example("mill-brook.ini"), "--exceeded", "95", "--json"});
    CHECK_THAT(low.out, ContainsSubstring("\"within_needs\": "));
    Ran csv = run({"profile", example("mill-brook.ini"), "--flow", "4", "--csv"});
    CHECK_THAT(csv.out,
               StartsWith("slot,sill m,above m,depth m,step m,jet m/s,pool W/m3\n1,12.495,"));
}

TEST_CASE("profile says when the pass is dry or drowned") {
    Ran flood = run({"profile", example("mill-brook.ini"), "--flow", "400"});
    CHECK(flood.code == bw::cli::findings);
    CHECK_THAT(flood.out, ContainsSubstring("the weir and the pass are drowned"));
    CHECK(run({"profile", example("mill-brook.ini"), "--flow", "4", "--exceeded", "50"}).code ==
          bw::cli::usage);
    CHECK(run({"profile", example("mill-brook.ini"), "--exceeded", "100"}).code == bw::cli::usage);
    CHECK(run({"profile", example("mill-brook-flows.csv")}).code == bw::cli::failed);
}

TEST_CASE("assess counts the days the pass works for each fish") {
    Ran r = run({"assess", example("mill-brook.ini"), "--target", "5"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site    Mill Brook mill weir\n"
                                 "pass    vertical-slot, 20 slots\n"
                                 "record  mill-brook-flows.csv, 1095 days\n"));
    CHECK_THAT(r.out, ContainsSubstring("fish         runs        days  works  found  lost to"));
    CHECK_THAT(r.out, ContainsSubstring("\nsalmon       Apr to Dec   825"));
    Ran strict = run({"assess", example("mill-brook.ini"), "--target", "99.9"});
    CHECK(strict.code == bw::cli::findings);
    CHECK_THAT(strict.out, ContainsSubstring("the pass working on fewer than 100% of the days"));
    Ran j = run({"assess", example("mill-brook.ini"), "--json", "--attraction", "2"});
    CHECK_THAT(j.out, ContainsSubstring("\"attraction_share\": 0.02"));
    CHECK_THAT(j.out, ContainsSubstring("\"too steep\": "));
    CHECK(run({"assess", example("mill-brook.ini"), "--target", "120"}).code == bw::cli::usage);
}

TEST_CASE("profile draws the pass along its length") {
    std::string path = "profile-test.svg";
    Ran r = run({"profile", example("mill-brook.ini"), "--flow", "4", "--svg", path});
    CHECK(r.code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Through the pass at 4.000 m3/s, Mill Brook mill weir"));
    CHECK_THAT(svg, ContainsSubstring(">above the weir</text>"));
    CHECK_THAT(svg, ContainsSubstring(">floor</text>"));
    CHECK_THAT(svg, ContainsSubstring(">water</text>"));
    // a drowned pass still draws its floor
    Ran flood = run({"profile", example("mill-brook.ini"), "--flow", "400", "--svg", path});
    CHECK(flood.code == bw::cli::findings);
    std::string drowned = testing::slurp(path);
    CHECK_THAT(drowned, ContainsSubstring(">floor</text>"));
    CHECK(drowned.find(">water</text>") == std::string::npos);
}

TEST_CASE("assess as a table for a spreadsheet") {
    Ran c = run({"assess", example("mill-brook.ini"), "--csv", "--target", "1"});
    CHECK(c.code == bw::cli::ok);
    CHECK_THAT(c.out, StartsWith("fish,days,works,found,dry,drowned,too steep,too shallow,too "
                                 "rough,too fast\nsalmon,825,"));
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 7);
}

TEST_CASE("weirs sizes a pool and weir pass for a site's fish") {
    Ran r = run({"weirs", example("ford-weir.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site            Ford weir\n"));
    CHECK_THAT(r.out, ContainsSubstring("weirs           10, each dropping 0.10 m"));
    CHECK_THAT(r.out, ContainsSubstring("water           streams through the notches"));
    Ran ini = run({"weirs", example("ford-weir.ini"), "--ini"});
    CHECK_THAT(ini.out, StartsWith("[pass]\ntype = pool-weir\nslots = 10\n"));
    CHECK_THAT(ini.out, ContainsSubstring("\npool_depth = 1.00\n"));
    Ran trout = run({"weirs", example("ford-weir.ini"), "--fish", "brown-trout", "--json"});
    CHECK_THAT(trout.out, ContainsSubstring("\"weirs\": 5,"));
    CHECK(run({"weirs", example("ford-weir.ini"), "--low", "5", "--high", "96"}).code ==
          bw::cli::usage);
}

TEST_CASE("the pool and weir pass of the example works through its seasons") {
    Ran a = run({"assess", example("ford-weir.ini"), "--attraction", "1", "--target", "99.9"});
    CHECK(a.code == bw::cli::findings);
    CHECK_THAT(a.out, StartsWith("site    Ford weir\npass    pool-weir, 10 slots\n"));
    CHECK_THAT(a.out, ContainsSubstring("dace         Feb to Apr   267  99%"));
    Ran p = run({"profile", example("ford-weir.ini"), "--exceeded", "50"});
    CHECK(p.code == bw::cli::ok);
    CHECK_THAT(p.out, ContainsSubstring("  10  20.183 "));
}

TEST_CASE("attraction gives the pass's share of the river and the water it lacks") {
    Ran r = run({"attraction", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::findings);
    CHECK_THAT(r.out, StartsWith("site          Mill Brook mill weir\n"
                                 "wanted        5.0% of the river through the pass\n"));
    CHECK_THAT(r.out, ContainsSubstring("flow  river m3/s  pass m3/s  share"));
    CHECK_THAT(r.out, ContainsSubstring("\nQ95 "));
    CHECK_THAT(r.out, ContainsSubstring("an attraction channel beside its entrance"));
    Ran low = run({"attraction", example("mill-brook.ini"), "--share", "1", "--json"});
    CHECK(low.code == bw::cli::ok);
    CHECK_THAT(low.out, ContainsSubstring("\"extra_m3_per_s\": 0.0"));
    CHECK(run({"attraction", example("mill-brook.ini"), "--share", "100"}).code == bw::cli::usage);
}

TEST_CASE("cost prices the site's pass") {
    Ran r = run({"cost", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site      Mill Brook mill weir\n"
                                 "pass      vertical-slot, 60.80 m long, walls "));
    CHECK_THAT(r.out, ContainsSubstring("item         quantity  rate    cost"));
    CHECK_THAT(r.out, ContainsSubstring("contingency  30%"));
    CHECK_THAT(r.out, ContainsSubstring("per metre of head  "));
    Ran dear = run(
        {"cost", example("mill-brook.ini"), "--concrete", "600", "--contingency", "40", "--json"});
    CHECK_THAT(dear.out, ContainsSubstring("\"total\": "));
    Ran weirs = run({"cost", example("ford-weir.ini")});
    CHECK_THAT(weirs.out, ContainsSubstring("pool-weir, 18.00 m long"));
    CHECK(run({"cost", example("mill-brook.ini"), "--contingency", "100"}).code == bw::cli::usage);
}

TEST_CASE("assess judges each day at the water's temperature that day") {
    Ran r = run({"assess", example("mill-brook.ini"), "--target", "1", "--json"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("\"too fast\": "));
}

TEST_CASE("assess over a drier river") {
    Ran now = run({"assess", example("ford-weir.ini"), "--target", "1", "--json"});
    Ran dry = run({"assess", example("ford-weir.ini"), "--target", "1", "--scale", "0.7",
                   "--low-flows", "0.6", "--json"});
    CHECK(now.code == bw::cli::ok);
    CHECK(dry.code == bw::cli::ok);
    CHECK(now.out != dry.out);
    CHECK(run({"assess", example("ford-weir.ini"), "--scale", "0"}).code == bw::cli::usage);
}

TEST_CASE("profile says whether each notch of a pool and weir pass streams or plunges") {
    Ran r = run({"profile", example("ford-weir.ini"), "--exceeded", "50"});
    CHECK_THAT(r.out, ContainsSubstring("pool W/m3  over the notch"));
    CHECK_THAT(r.out, ContainsSubstring("streams"));
    Ran slots = run({"profile", example("mill-brook.ini")});
    CHECK(slots.out.find("over the notch") == std::string::npos);
    CHECK_THAT(run({"profile", example("ford-weir.ini"), "--json"}).out,
               ContainsSubstring("\"streaming\": "));
}

TEST_CASE("a bypass through the commands that take a site") {
    Ran p = run({"profile", example("lowmoor.ini"), "--exceeded", "95"});
    CHECK(p.code == bw::cli::ok);
    CHECK_THAT(p.out, ContainsSubstring("channel  229.50 m at 1:150 (0.7%)"));
    CHECK(p.out.find("slot  sill m") == std::string::npos);
    CHECK(run({"check", example("lowmoor.ini")}).code == bw::cli::ok);
    Ran c = run({"cost", example("lowmoor.ini")});
    CHECK_THAT(c.out, ContainsSubstring("\nstone  "));
    Ran a = run({"assess", example("lowmoor.ini"), "--target", "50"});
    CHECK(a.code == bw::cli::ok);
}

TEST_CASE("months gives the pass month by month") {
    Ran r = run({"months", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("Mill Brook mill weir, vertical-slot pass, month by month\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nJan    -  "));
    CHECK_THAT(r.out, ContainsSubstring("\nOct    salmon,sea-trout,brown-trout"));
    Ran c = run({"months", example("ford-weir.ini"), "--csv"});
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 13);
    CHECK_THAT(run({"months", example("lowmoor.ini"), "--json"}).out,
               ContainsSubstring("\"month\": 12"));
}

TEST_CASE("sensitivity gives how the season moves with each input") {
    Ran r = run({"sensitivity", example("lowmoor.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site        Lowmoor weir\nworks       "));
    CHECK_THAT(r.out, ContainsSubstring("input              down"));
    CHECK_THAT(r.out, ContainsSubstring("\nriver flows  "));
    CHECK_THAT(r.out, ContainsSubstring("\nwater temperature  "));
    CHECK_THAT(run({"sensitivity", example("lowmoor.ini"), "--by", "20", "--json"}).out,
               ContainsSubstring("\"by\": 0.2"));
    CHECK(run({"sensitivity", example("lowmoor.ini"), "--by", "0"}).code == bw::cli::usage);
}

TEST_CASE("profile across the river's flows") {
    Ran r = run({"profile", example("ford-weir.ini"), "--range"});
    CHECK_THAT(r.out, StartsWith("Ford weir, across the river's flows\n\nflow  river m3/s"));
    CHECK_THAT(r.out, ContainsSubstring("\nQ95 "));
    CHECK_THAT(r.out, ContainsSubstring("\nQ5  "));
    // a flood above Q5 drowns no pass of the examples, and the driest day dries none
    CHECK(r.out.find("drowned") == std::string::npos);
    CHECK(r.out.find("dry") == std::string::npos);
    Ran c = run({"profile", example("mill-brook.ini"), "--range", "--csv"});
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 10);
    CHECK_THAT(run({"profile", example("lowmoor.ini"), "--range", "--json"}).out,
               ContainsSubstring("\"within_needs\": "));
    CHECK(run({"profile", example("lowmoor.ini"), "--range", "--flow", "2"}).code ==
          bw::cli::usage);
}

TEST_CASE("attraction drawn, and the cost as a table") {
    std::string path = "attraction-test.svg";
    Ran r = run({"attraction", example("lowmoor.ini"), "--svg", path});
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("The pass's share of the river, Lowmoor weir"));
    CHECK_THAT(svg, ContainsSubstring(">wanted</text>"));
    Ran c = run({"cost", example("mill-brook.ini"), "--csv"});
    CHECK(c.code == bw::cli::ok);
    CHECK_THAT(c.out, StartsWith("item,quantity,rate,cost\ndigging,"));
    CHECK_THAT(c.out, ContainsSubstring("\ntotal,,,"));
    Ran stone = run({"cost", example("lowmoor.ini"), "--csv"});
    CHECK_THAT(stone.out, ContainsSubstring("\nstone,"));
}

TEST_CASE("assess draws each fish's days, and cost prices stone as asked") {
    std::string path = "assess-test.svg";
    run({"assess", example("ford-weir.ini"), "--target", "50", "--svg", path});
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Each fish's days at Ford weir"));
    CHECK_THAT(svg, ContainsSubstring(">barbel</text>"));
    CHECK_THAT(svg, ContainsSubstring(">target</text>"));
    Ran dear = run({"cost", example("lowmoor.ini"), "--stone", "200", "--csv"});
    CHECK_THAT(dear.out, ContainsSubstring("\nstone,"));
    CHECK_THAT(dear.out, ContainsSubstring(",200,"));
}

TEST_CASE("a command that works over the river's days needs a flow record") {
    std::string path = "no-flows-test.ini";
    {
        std::ofstream out(path);
        out << "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\ntail_a = 6.5\n"
               "tail_b = 1.6\n\n[pass]\nslots = 20\nslot = 0.3\npool_length = 3\n"
               "pool_width = 2.4\nexit_floor = 12.495\nentrance_floor = 10.033\n";
    }
    for (const char* command : {"assess", "months", "attraction", "cost", "vslot", "sensitivity"}) {
        Ran r = run({command, path});
        INFO(command);
        CHECK(r.code == bw::cli::failed);
        CHECK_THAT(r.err, ContainsSubstring("no-flows-test.ini names no flow record"));
    }
    CHECK(run({"profile", path, "--flow", "4"}).code == bw::cli::ok);
    std::remove(path.c_str());
}

TEST_CASE("vslot and weirs draw the pass they design") {
    std::string path = "design-test.svg";
    CHECK(run({"vslot", example("mill-brook.ini"), "--svg", path}).code == bw::cli::ok);
    std::string slots = testing::slurp(path);
    CHECK_THAT(slots, ContainsSubstring("Through the pass at its design flow, "));
    CHECK_THAT(slots, ContainsSubstring(">water</text>"));
    CHECK(run({"weirs", example("ford-weir.ini"), "--svg", path}).code == bw::cli::ok);
    std::string weirs = testing::slurp(path);
    CHECK_THAT(weirs, ContainsSubstring("Ford weir"));
    CHECK_THAT(weirs, ContainsSubstring(">floor</text>"));
}

TEST_CASE("months drawn") {
    std::string path = "months-test.svg";
    CHECK(run({"months", example("ford-weir.ini"), "--svg", path}).code == bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("The pass month by month, Ford weir"));
    CHECK_THAT(svg, ContainsSubstring(">Dec</text>"));
}
