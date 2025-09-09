#include "bafflewright/cli.hpp"

#include <algorithm>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/species.hpp"
#include "bafflewright/version.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;

using testing::Ran;
using testing::run;

TEST_CASE("no words shows the overview and is a usage error") {
    Ran r = run({});
    CHECK(r.code == bw::cli::usage);
    CHECK_THAT(r.err, StartsWith("usage: bafflewright COMMAND"));
    for (const std::string& name : bw::cli::all_commands()) {
        CHECK_THAT(r.err, ContainsSubstring("  " + name + " "));
    }
}

TEST_CASE("every command is listed once in the overview") {
    auto listed = bw::cli::listed_commands();
    auto all = bw::cli::all_commands();
    std::sort(listed.begin(), listed.end());
    std::sort(all.begin(), all.end());
    CHECK(listed == all);
    CHECK(std::adjacent_find(listed.begin(), listed.end()) == listed.end());
}

TEST_CASE("help, a command's help and the version") {
    Ran r = run({"help"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("Designing and checking fish passes"));
    r = run({"help", "convert"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("usage: bafflewright convert QUANTITY"));
    CHECK(run({"convert", "--help"}).out == r.out);
    CHECK(run({"help", "nothing"}).code == bw::cli::usage);
    r = run({"--version"});
    CHECK(r.out == std::string("bafflewright ") + bw::version + "\n");
}

TEST_CASE("every command's help at once, and the version as a document") {
    Ran all = run({"help", "--all"});
    CHECK(all.code == bw::cli::ok);
    for (const std::string& name : bw::cli::all_commands()) {
        CHECK_THAT(all.out, ContainsSubstring("usage: bafflewright " + name + " "));
    }
    Ran v = run({"--version", "--json"});
    CHECK_THAT(v.out, ContainsSubstring(std::string("\"version\": \"") + bw::version + "\""));
    CHECK_THAT(v.out, ContainsSubstring("\"commands\": " +
                                        std::to_string(bw::cli::all_commands().size())));
}

TEST_CASE("a mistyped command or option is met with the nearest") {
    Ran r = run({"specise"});
    CHECK(r.code == bw::cli::usage);
    CHECK_THAT(r.err, StartsWith("bafflewright: no command specise; did you mean species?"));
    Ran opt = run({"species", "--grup", "shad"});
    CHECK(opt.code == bw::cli::usage);
    CHECK_THAT(opt.err, ContainsSubstring("no option --grup; did you mean --group?"));
}

TEST_CASE("units lists every kind") {
    Ran r = run({"units"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("m3/s L/s m3/h ML/d cfs cms lps"));
    CHECK_THAT(run({"units", "--json"}).out, ContainsSubstring("\"bare\": \"W/m3\""));
    CHECK(run({"units", "extra"}).code == bw::cli::usage);
}

TEST_CASE("convert gives a quantity in every unit of its kind") {
    Ran r = run({"convert", "35cfs"});
    CHECK(r.code == bw::cli::ok);
    CHECK_THAT(r.out, StartsWith("flow: 0.991 m3/s\n"));
    CHECK_THAT(r.out, ContainsSubstring("L/s    991.09"));
    CHECK_THAT(run({"convert", "15cm"}).out, StartsWith("length: 0.15 m\n"));
    CHECK_THAT(run({"convert", "2", "--kind", "speed"}).out, ContainsSubstring("km/h  7.2000"));
    CHECK_THAT(run({"convert", "250l/s", "--json"}).out, ContainsSubstring("\"held\": 0.25"));
}

TEST_CASE("convert refuses what it cannot read") {
    CHECK_THAT(run({"convert", "2"}).err, ContainsSubstring("a bare number needs --kind"));
    CHECK_THAT(run({"convert", "2", "--kind", "sped"}).err,
               ContainsSubstring("no kind sped; did you mean speed?"));
    CHECK_THAT(run({"convert", "2 furlongs"}).err,
               ContainsSubstring("furlongs is not a unit the program reads"));
    CHECK_THAT(run({"convert", "fast"}).err, ContainsSubstring("starts with a number"));
    CHECK(run({"convert", "2kg", "--kind", "flow"}).code == bw::cli::usage);
    CHECK_THAT(run({"convert"}).err, StartsWith("bafflewright convert: give the quantity\n"));
}

TEST_CASE("species lists the fish and gives one in full") {
    Ran all = run({"species"});
    CHECK(all.code == bw::cli::ok);
    CHECK_THAT(all.out, StartsWith("key "));
    CHECK_THAT(all.out, ContainsSubstring("river-lamprey  river lamprey"));
    Ran shad = run({"species", "--group", "shad"});
    CHECK(std::count(shad.out.begin(), shad.out.end(), '\n') == 3);
    Ran winter = run({"species", "--month", "1"});
    CHECK_THAT(winter.out, ContainsSubstring("river-lamprey"));
    CHECK(winter.out.find("barbel") == std::string::npos);

    Ran one = run({"species", "salmon"});
    CHECK(one.code == bw::cli::ok);
    CHECK_THAT(one.out, StartsWith("fish                Atlantic salmon (Salmo salar)\n"));
    CHECK_THAT(one.out, ContainsSubstring("burst               5.72 m/s at 10 C"));
    CHECK_THAT(one.out, ContainsSubstring("swims               subcarangiform, leaps falls"));
    CHECK_THAT(run({"species", "eel", "--json"}).out,
               ContainsSubstring("\"mode\": \"anguilliform\""));
    CHECK_THAT(run({"species", "samlon"}).err, ContainsSubstring("did you mean salmon?"));
    CHECK(run({"species", "--month", "13"}).code == bw::cli::usage);
    CHECK(run({"species", "salmon", "--temperature", "40"}).code == bw::cli::usage);
}

TEST_CASE("convert reads a slope") {
    Ran r = run({"convert", "1:20"});
    CHECK(r.code == bw::cli::ok);
    CHECK(r.out ==
          "slope: 1:20 (5.0%)\n\nshare     0.0500\nper cent  5.00\none in    20.0\n"
          "degrees   2.86\n");
    CHECK_THAT(run({"convert", "15%", "--kind", "slope", "--json"}).out,
               ContainsSubstring("\"one_in\": 6.666666667"));
    CHECK(run({"convert", "1:0"}).code == bw::cli::usage);
    CHECK(run({"convert", "steep", "--kind", "slope"}).code == bw::cli::usage);
    CHECK_THAT(run({"units"}).out, ContainsSubstring("A slope is written as a share (0.05)"));
}

TEST_CASE("species and needs as tables for a spreadsheet") {
    Ran s = run({"species", "--csv"});
    CHECK_THAT(s.out, StartsWith("key,fish,group,length m,step m,W/m3,migrates\nsalmon,"));
    // a row for every fish and the heading
    CHECK(std::count(s.out.begin(), s.out.end(), '\n') ==
          static_cast<long>(bw::species::all().size()) + 1);
    Ran n = run({"needs", "--csv"});
    CHECK_THAT(n.out, StartsWith("the pass gives,at most or least,set by\nstep between pools,"));
}

TEST_CASE("the version as a document says what the program knows") {
    Ran v = run({"--version", "--json"});
    CHECK_THAT(v.out, ContainsSubstring("\"species\": 21"));
    CHECK_THAT(v.out, ContainsSubstring("\"pass_types\": [\n    \"vertical-slot\",\n    "
                                        "\"pool-weir\",\n    \"bypass\",\n    \"denil\"\n  ]"));
    CHECK_THAT(v.out, ContainsSubstring("\"check_rules\": 11"));
    CHECK_THAT(v.out, ContainsSubstring("\"topics\": "));
}
