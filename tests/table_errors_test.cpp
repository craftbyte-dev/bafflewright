// A table that cannot be read is named with its file and line by every command that reads one,
// and the program exits 1 rather than faulting.
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bafflewright/cli.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using testing::Ran;
using testing::run;

namespace {

// runs a command on a table of the given text, kept in a file of its own name
Ran with_table(const std::vector<std::string>& words, const std::string& name,
               const std::string& text) {
    {
        std::ofstream out(name);
        out << text;
    }
    std::vector<std::string> all;
    for (const std::string& w : words) {
        all.push_back(w == "TABLE" ? name : w);
    }
    Ran r = run(all);
    std::remove(name.c_str());
    return r;
}

struct Case {
    std::vector<std::string> words;
    std::string text;
    std::string says;
};

}  // namespace

TEST_CASE("every command that reads a table names the line of a bad row") {
    const std::vector<Case> cases{
        {{"flows", "TABLE"},
         "date,flow\n2024-01-01,1\n2024-01-02,lots\n",
         "line 3: flow is a number"},
        {{"spates", "TABLE"}, "date,flow\n2024-02-30,1\n", "line 2: a date is written"},
        {{"lowflow", "TABLE"}, "date,flow\n2024-01-02,1\n2024-01-01,1\n", "follows"},
        {{"rating", "TABLE"}, "level,flow\n10.5,1\n10.7,x\n", "line 3: flow is a number"},
        {{"counts", "TABLE"}, "date,species,up\n2024-06-01,cod,1\n", "line 2: no fish cod"},
        {{"tags", "TABLE"}, "tag,antenna,time\nA1,exit,later\n", "line 2: a time is written"},
        {{"network", "TABLE"},
         "reach,parent,length\na,-,1\nb,c,1\n",
         "line 3: reach b runs into c"},
        {{"barrier", "--survey", "TABLE"}, "name,drop\nweir,deep\n", "line 2: drop is a number"},
        {{"water", "TABLE"}, "date,temperature\n2024-01-01,99\n", "line 2: a river's water"},
        {{"counts", "TABLE"},
         "date,species,up\n2024-06-01,chub,1\n2024-06-01,chub,2\n",
         "line 3: chub is counted twice"},
        {{"network", "TABLE"},
         "reach,parent,length,drop,slope\na,-,1,,\nb,a,1,0.5,flat\n",
         "line 3: a slope is written"},
    };
    int n = 0;
    for (const Case& c : cases) {
        std::string name = "table-errors-" + std::to_string(++n) + ".csv";
        Ran r = with_table(c.words, name, c.text);
        INFO(c.words.front() << ": " << r.err);
        CHECK(r.code == bw::cli::failed);
        CHECK_THAT(r.err, ContainsSubstring(name));
        CHECK_THAT(r.err, ContainsSubstring(c.says));
    }
}

TEST_CASE("an empty table is refused, not faulted on") {
    for (const char* command : {"flows", "rating", "counts", "tags", "network", "water"}) {
        Ran r = with_table({command, "TABLE"}, std::string("empty-") + command + ".csv", "");
        INFO(command);
        CHECK(r.code == bw::cli::failed);
        CHECK_THAT(r.err, ContainsSubstring("needs a heading row"));
    }
}
