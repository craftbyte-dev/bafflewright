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

TEST_CASE("check finds nothing wrong with the example passes") {
    Ran r = run({"check", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK(r.out == "Mill Brook mill weir: the pass keeps all 11 rules.\n");
    CHECK(run({"check", example("ford-weir.ini"), "--json"}).out.find("\"findings\": []") !=
          std::string::npos);
}

TEST_CASE("check names what a pass gets wrong") {
    std::string path = "check-test.ini";
    {
        std::ofstream out(path);
        out << "[site]\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\ntail_a = 6.5\n"
               "tail_b = 1.6\nfish = salmon, roach\n\n[pass]\nslots = 10\nslot = 0.2\n"
               "pool_length = 2\npool_width = 1.5\nexit_floor = 12.5\nentrance_floor = 10.5\n";
    }
    Ran r = run({"check", path});
    std::remove(path.c_str());
    CHECK(r.code == bw::cli::findings);
    CHECK_THAT(r.out, StartsWith("the weir: 3 findings\n\nrule   finding\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("step   the pass steps 0.222 m at each slot; roach climbs"));
    CHECK_THAT(r.out, ContainsSubstring("pools  the pools are 2.000 m by 1.500 m; salmon needs"));
}

TEST_CASE("check lists its rules") {
    Ran r = run({"check", "--rules"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("rule        says\nstep        no step between pools"));
    CHECK_THAT(run({"check", "--rules", "--json"}).out, ContainsSubstring("\"rule\": \"season\""));
    CHECK(run({"check"}).code == bw::cli::usage);
}

TEST_CASE("report writes a site's pass up in Markdown") {
    Ran r = run({"report", example("mill-brook.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("# Mill Brook mill weir\n\nA vertical-slot pass of 20 slots"));
    CHECK_THAT(r.out,
               ContainsSubstring("## The fish\n\n| fish | runs | length | step | burst |\n"));
    CHECK_THAT(r.out, ContainsSubstring("| Atlantic salmon | Apr to Dec | 0.90 m |"));
    CHECK_THAT(r.out, ContainsSubstring("## The season"));
    CHECK_THAT(r.out, ContainsSubstring("## The year\n\n| month | fish running |"));
    CHECK_THAT(r.out, ContainsSubstring("| Jan | 0 |"));
    CHECK_THAT(r.out, ContainsSubstring(" spates, and its driest week ran at "));
    CHECK_THAT(r.out, ContainsSubstring("The pass keeps every rule."));
    CHECK_THAT(r.out, ContainsSubstring("## Cost\n\nAbout "));
    CHECK_THAT(r.out,
               ContainsSubstring("## Other kinds of pass\n\n| pass | length | works | cost |"));
    CHECK_THAT(r.out, ContainsSubstring("| pool and weir | "));
    std::string path = "report-test.md";
    Ran w = run({"report", example("ford-weir.ini"), "--out", path});
    CHECK(w.out == "wrote " + path + "\n");
    std::string md = testing::slurp(path);
    CHECK_THAT(md, StartsWith("# Ford weir\n"));
    CHECK(run({"report"}).code == bw::cli::usage);
}

TEST_CASE("compare sets several sites' passes side by side") {
    Ran r = run(
        {"compare", example("mill-brook.ini"), example("ford-weir.ini"), example("lowmoor.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site                  pass           length m"));
    CHECK_THAT(r.out, ContainsSubstring("\nMill Brook mill weir  vertical-slot"));
    CHECK_THAT(r.out, ContainsSubstring("\nLowmoor weir          bypass"));
    Ran c = run({"compare", example("mill-brook.ini"), example("ford-weir.ini"), "--csv"});
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 3);
    CHECK_THAT(run({"compare", example("mill-brook.ini"), example("lowmoor.ini"), "--json"}).out,
               ContainsSubstring("\"share_working\": "));
    CHECK(run({"compare", example("mill-brook.ini")}).code == bw::cli::usage);
}

TEST_CASE("check as a register of every rule kept or broken") {
    Ran r = run({"check", example("lowmoor.ini"), "--csv"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("rule,kept,finding\nstep,yes,\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nattraction,yes,\npower,yes,\n"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 12);
    Ran rules = run({"check", "--rules", "--csv"});
    CHECK_THAT(rules.out, StartsWith("rule,says\nstep,"));
    CHECK_THAT(rules.out, ContainsSubstring("\npower,the pools are calm enough"));
}

TEST_CASE("choose sizes each kind of pass for a site and compares them") {
    Ran r = run({"choose", example("garth-beck.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out,
               StartsWith("Garth Beck intake weir: each kind of pass sized for its fish over "
                          "a head of "));
    CHECK_THAT(r.out, ContainsSubstring("\nvertical slot  "));
    CHECK_THAT(r.out, ContainsSubstring("\npool and weir  "));
    CHECK_THAT(r.out, ContainsSubstring("\nDenil  "));
    Ran ford = run({"choose", example("ford-weir.ini"), "--json"});
    CHECK_THAT(ford.out, ContainsSubstring("\"pass\": \"pool and weir\""));
    CHECK_THAT(ford.out, ContainsSubstring("\"head_m\": "));
}

TEST_CASE("check over several sites, a register of a river's passes") {
    Ran r = run({"check", example("mill-brook.ini"), example("ford-weir.ini"),
                 example("lowmoor.ini"), example("garth-beck.ini")});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("site                    pass           rules kept  broken\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nGarth Beck intake weir  denil          11 of 11    -"));
    Ran c = run({"check", example("mill-brook.ini"), example("lowmoor.ini"), "--csv"});
    CHECK(std::count(c.out.begin(), c.out.end(), '\n') == 3);
    CHECK_THAT(run({"check", example("mill-brook.ini"), example("lowmoor.ini"), "--json"}).out,
               ContainsSubstring("\"broken\": []"));
    CHECK(run({"check", "--rules", example("mill-brook.ini"), example("lowmoor.ini")}).code ==
          bw::cli::usage);
}

TEST_CASE("a register with a pass that breaks a rule exits 3") {
    std::string path = "register-test.ini";
    {
        std::ofstream out(path);
        out << "[site]\nname = steep weir\ncrest = 12.9\nweir_width = 18\ntail_datum = 10.1\n"
               "tail_a = 6.5\ntail_b = 1.6\nfish = roach\n\n[pass]\nslots = 5\nslot = 0.3\n"
               "pool_length = 3\npool_width = 2.4\nexit_floor = 12.5\nentrance_floor = 10.5\n";
    }
    Ran r = run({"check", example("lowmoor.ini"), path});
    std::remove(path.c_str());
    CHECK(r.code == bw::cli::findings);
    CHECK_THAT(r.out, ContainsSubstring("steep weir    vertical-slot  10 of 11    step"));
}

TEST_CASE("compare draws the passes side by side") {
    std::string path = "compare-test.svg";
    CHECK(run({"compare", example("lowmoor.ini"), example("garth-beck.ini"), "--svg", path}).code ==
          bw::cli::ok);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Passes side by side"));
    CHECK_THAT(svg, ContainsSubstring(">Garth Beck intake weir</text>"));
}

TEST_CASE("choose drawn and as a table") {
    std::string path = "choose-test.svg";
    Ran r = run({"choose", example("garth-beck.ini"), "--svg", path, "--csv"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("pass,length m,works,found,rules broken,cost\nvertical slot,"));
    CHECK(std::count(r.out.begin(), r.out.end(), '\n') == 4);
    std::string svg = testing::slurp(path);
    CHECK_THAT(svg, ContainsSubstring("Each kind of pass for Garth Beck intake weir"));
    CHECK_THAT(svg, ContainsSubstring(">Denil</text>"));
}
