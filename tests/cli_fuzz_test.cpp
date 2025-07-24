// Every command is run on words drawn at random from options, numbers, odd values and the example
// files. Whatever it is given it must finish with one of the program's own exit codes, never an
// internal fault.
#include <random>
#include <set>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "run.hpp"

TEST_CASE("every command answers random words with its own exit codes") {
    using testing::example;
    const std::vector<std::string> pool{"--json",
                                        "--csv",
                                        "--fish",
                                        "--temperature",
                                        "--length",
                                        "--water",
                                        "--distance",
                                        "--fall",
                                        "--angle",
                                        "--width",
                                        "--head",
                                        "--flow",
                                        "--below",
                                        "--coefficient",
                                        "--depth",
                                        "--drop",
                                        "--area",
                                        "--pool",
                                        "--slope",
                                        "--bars",
                                        "--shape",
                                        "--span",
                                        "--perch",
                                        "--bed",
                                        "--stones",
                                        "--roughness",
                                        "--sides",
                                        "--opening",
                                        "--exceeded",
                                        "--share",
                                        "--attraction",
                                        "--target",
                                        "--low",
                                        "--high",
                                        "--budget",
                                        "--to",
                                        "--exact",
                                        "--survival",
                                        "--rules",
                                        "--search",
                                        "--kind",
                                        "--group",
                                        "--month",
                                        "--steps",
                                        "--ini",
                                        "--name",
                                        "--approach",
                                        "--entrance",
                                        "--exit",
                                        "--datum",
                                        "--at",
                                        "--concrete",
                                        "--contingency",
                                        "0.8",
                                        "0.15",
                                        "2",
                                        "25",
                                        "0",
                                        "-1",
                                        "1e300",
                                        "nan",
                                        "inf",
                                        "1:20",
                                        "5%",
                                        "1:0",
                                        "35cfs",
                                        "250l/s",
                                        "15cm",
                                        "12ha",
                                        "salmon",
                                        "salmon,chub",
                                        "eel:7cm",
                                        "cod",
                                        "x",
                                        "",
                                        "--",
                                        "-",
                                        "2023-09-01",
                                        "upright",
                                        "teardrop",
                                        "50",
                                        example("mill-brook.ini"),
                                        example("ford-weir.ini"),
                                        example("mill-brook-flows.csv"),
                                        example("mill-brook-gaugings.csv"),
                                        example("mill-brook-river.csv"),
                                        example("mill-brook-counts.csv"),
                                        example("mill-brook-tags.csv"),
                                        "no-such-file.ini"};
    // the commands that work out a pass day by day over a flow record are slow, and run elsewhere
    const std::set<std::string> slow{"assess", "report",  "cost",        "attraction",
                                     "months", "compare", "sensitivity", "choose"};
    std::mt19937 g(4482);
    std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
    std::uniform_int_distribution<int> count(0, 6);
    for (const std::string& name : bw::cli::all_commands()) {
        if (slow.count(name)) {
            continue;
        }
        for (int i = 0; i < 150; ++i) {
            std::vector<std::string> words{name};
            int n = count(g);
            for (int k = 0; k < n; ++k) {
                words.push_back(pool[pick(g)]);
            }
            testing::Ran r = testing::run(words);
            INFO(name << " with " << words.size() - 1 << " words: " << r.err);
            CHECK(r.code >= bw::cli::ok);
            CHECK(r.code <= bw::cli::findings);
        }
    }
}
