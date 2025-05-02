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
    CHECK(r.out == "Mill Brook mill weir: the pass keeps all 9 rules.\n");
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
    CHECK_THAT(r.out, StartsWith("rule      says\nstep      no step between pools"));
    CHECK_THAT(run({"check", "--rules", "--json"}).out, ContainsSubstring("\"rule\": \"season\""));
    CHECK(run({"check"}).code == bw::cli::usage);
}
