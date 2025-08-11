#include "bafflewright/topics.hpp"

#include <set>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::Ran;
using testing::run;

TEST_CASE("every topic has a name, a title and a note of whole lines") {
    std::set<std::string> names;
    for (const bw::topics::Topic& t : bw::topics::all()) {
        INFO(t.name);
        CHECK(names.insert(std::string(t.name)).second);
        CHECK_FALSE(t.title.empty());
        CHECK(t.text.size() > 200);
        // notes are laid out to fit a terminal
        std::size_t start = 0;
        while (start < t.text.size()) {
            std::size_t end = t.text.find('\n', start);
            if (end == std::string_view::npos) {
                end = t.text.size();
            }
            CHECK(end - start <= 96);
            start = end + 1;
        }
    }
    CHECK(bw::topics::all().size() == 25);
    CHECK(bw::topics::search("walkover").size() == 2);
    CHECK(bw::topics::find("eel-ramps").has_value());
    CHECK(bw::topics::search("Institute of Hydrology").size() == 1);
    CHECK(bw::topics::find(" Burst ").has_value());
    CHECK(bw::topics::find("kaplan-meier").has_value());
    CHECK_FALSE(bw::topics::find("kaplan").has_value());
    CHECK(bw::topics::search("Villemonte").size() == 1);
    CHECK(bw::topics::search("  ").empty());
}

TEST_CASE("explain lists the topics and prints a note") {
    Ran list = run({"explain"});
    CHECK(list.code == bw::cli::ok);
    CHECK_THAT(
        list.out,
        StartsWith("topic                about\nburst                How fast a fish swims\n"));
    CHECK_THAT(list.out, ContainsSubstring("bafflewright explain TOPIC prints a note."));
    Ran one = run({"explain", "denil"});
    CHECK_THAT(one.out, StartsWith("Denil passes\n\nA Denil pass is a steep channel"));
    Ran all = run({"explain", "--all"});
    CHECK_THAT(all.out, ContainsSubstring("Intake screens\n\n"));
    CHECK_THAT(run({"explain", "--search", "Kirschmer"}).out,
               StartsWith("topic    about\nscreens"));
    CHECK_THAT(run({"explain", "--search", "sturgeon"}).out,
               StartsWith("no topic mentions sturgeon"));
    CHECK_THAT(run({"explain", "--json"}).out, ContainsSubstring("\"name\": \"connectivity\""));
    Ran wrong = run({"explain", "dennil"});
    CHECK(wrong.code == bw::cli::usage);
    CHECK_THAT(wrong.err, ContainsSubstring("did you mean denil?"));
    CHECK(run({"explain", "denil", "--search", "x"}).code == bw::cli::usage);
}

TEST_CASE("completion writes a bash completion script") {
    Ran c = run({"completion"});
    CHECK(c.code == bw::cli::ok);
    CHECK_THAT(c.out, StartsWith("# bash completion for bafflewright"));
    CHECK_THAT(c.out, ContainsSubstring("complete -F _bafflewright bafflewright\n"));
    for (const std::string& name : bw::cli::all_commands()) {
        CHECK_THAT(c.out, ContainsSubstring("        " + name + ") COMPREPLY="));
    }
    CHECK_THAT(c.out, ContainsSubstring("weir) COMPREPLY=($(compgen -W \"--width --head --flow "
                                        "--heads --below --coefficient --json --help\""));
    CHECK(run({"completion", "bash"}).out == c.out);
    // the words a command takes are offered too
    CHECK_THAT(c.out, ContainsSubstring("explain) COMPREPLY=($(compgen -W \"--search --all --json "
                                        "--help burst endurance"));
    CHECK_THAT(c.out, ContainsSubstring(" spates base-flow cold-water"));
    CHECK_THAT(c.out, ContainsSubstring("leap) COMPREPLY=($(compgen -W \"--fall --angle "
                                        "--temperature --json --help salmon sea-trout"));
    CHECK(run({"completion", "zsh"}).code == bw::cli::usage);
}
