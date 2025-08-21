#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

#include "bafflewright/cli.hpp"
#include "bafflewright/eel.hpp"
#include "bafflewright/screen.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/topics.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {

int explain_command(Args& args, Streams& io) {
    bool every = args.flag("all");
    bool as_json = args.flag("json");
    auto search = args.option("search");
    std::vector<std::string> words = args.finish(0, 1);
    std::vector<topics::Topic> chosen;
    if (search) {
        if (!words.empty()) {
            throw UsageError("give a topic or --search, not both");
        }
        chosen = topics::search(*search);
        if (chosen.empty() && !as_json) {
            io.out << "no topic mentions " << *search << "\n";
            return ok;
        }
        if (!as_json) {
            text::Table t({"topic", "about"});
            for (const topics::Topic& x : chosen) {
                t.row({std::string(x.name), std::string(x.title)});
            }
            io.out << t.str();
            return ok;
        }
    } else if (!words.empty()) {
        auto t = topics::find(words[0]);
        if (!t) {
            std::vector<std::string> names;
            for (const topics::Topic& x : topics::all()) {
                names.emplace_back(x.name);
            }
            auto near = text::nearest(words[0], names);
            throw UsageError("no topic " + words[0] +
                             (near ? "; did you mean " + *near + "?" : std::string()));
        }
        chosen.push_back(*t);
    } else if (every || as_json) {
        chosen = topics::all();
    }
    if (as_json) {
        json::Value v = document("topics");
        json::Value list = json::Value::array();
        for (const topics::Topic& t : chosen) {
            json::Value r = json::Value::object();
            r.put("name", std::string(t.name))
                .put("title", std::string(t.title))
                .put("text", std::string(t.text));
            list.add(r);
        }
        v.put("topics", list);
        io.out << v.str();
        return ok;
    }
    if (chosen.empty()) {
        text::Table t({"topic", "about"});
        for (const topics::Topic& x : topics::all()) {
            t.row({std::string(x.name), std::string(x.title)});
        }
        io.out << t.str() << "\nbafflewright explain TOPIC prints a note.\n";
        return ok;
    }
    for (std::size_t i = 0; i < chosen.size(); ++i) {
        io.out << (i ? "\n" : "") << chosen[i].title << "\n\n" << chosen[i].text << "\n";
    }
    return ok;
}

namespace {

// the options whose values are a list of words, and the words
std::vector<std::pair<std::string, std::vector<std::string>>> option_values() {
    std::vector<std::string> fish;
    for (const species::Species& f : species::all()) {
        fish.emplace_back(f.key);
    }
    std::vector<std::string> groups;
    for (species::Group g :
         {species::Group::salmonid, species::Group::rheophilic, species::Group::limnophilic,
          species::Group::eel, species::Group::lamprey, species::Group::shad,
          species::Group::small}) {
        groups.emplace_back(species::group_name(g));
    }
    std::vector<std::string> kinds;
    for (units::Kind k : units::kinds) {
        std::string n = units::name(k);
        // a kind of two words is not offered: it would be read as two
        if (n.find(' ') == std::string::npos) {
            kinds.push_back(n);
        }
    }
    kinds.emplace_back("slope");
    std::vector<std::string> shapes;
    for (screen::Shape sh : {screen::Shape::rectangular, screen::Shape::rounded_front,
                             screen::Shape::rounded, screen::Shape::teardrop}) {
        shapes.emplace_back(screen::shape_name(sh));
    }
    std::vector<std::string> substrates;
    for (const eel::Kind& k : eel::kinds()) {
        substrates.emplace_back(k.name);
    }
    return {{"--fish", fish},
            {"--group", groups},
            {"--kind", kinds},
            {"--shape", shapes},
            {"--substrate", substrates}};
}

}  // namespace

int completion_command(Args& args, Streams& io) {
    std::vector<std::string> words = args.finish(0, 1);
    if (!words.empty() && words[0] != "bash") {
        throw UsageError("only bash is written for, not " + words[0]);
    }
    std::string names;
    for (const Command& c : command_table()) {
        names += (names.empty() ? "" : " ") + std::string(c.name);
    }
    io.out
        << "# bash completion for bafflewright; load it with: source <(bafflewright completion)\n"
        << "_bafflewright() {\n"
        << "    local cur=\"${COMP_WORDS[COMP_CWORD]}\"\n"
        << "    if [ \"$COMP_CWORD\" -eq 1 ]; then\n"
        << "        COMPREPLY=($(compgen -W \"help " << names << "\" -- \"$cur\"))\n"
        << "        return\n"
        << "    fi\n"
        << "    local prev=\"${COMP_WORDS[COMP_CWORD-1]}\"\n"
        << "    case \"$prev\" in\n";
    // the values an option takes, offered after it
    for (const auto& [option, values] : option_values()) {
        std::string list;
        for (const std::string& v : values) {
            list += (list.empty() ? "" : " ") + v;
        }
        io.out << "        " << option << ") COMPREPLY=($(compgen -W \"" << list
               << "\" -- \"$cur\")); return ;;\n";
    }
    io.out << "    esac\n"
           << "    case \"${COMP_WORDS[1]}\" in\n";
    for (const Command& c : command_table()) {
        // the options a command takes, as its usage names them, each once
        std::vector<std::string> options;
        std::string spelt(c.usage);
        for (std::size_t at = spelt.find("--"); at != std::string::npos;
             at = spelt.find("--", at + 2)) {
            std::size_t end = at + 2;
            while (end < spelt.size() &&
                   (std::isalnum(static_cast<unsigned char>(spelt[end])) || spelt[end] == '-')) {
                ++end;
            }
            std::string o = spelt.substr(at, end - at);
            if (o.size() > 2 && std::find(options.begin(), options.end(), o) == options.end()) {
                options.push_back(o);
            }
        }
        options.emplace_back("--help");
        // the words a command takes as well as its options: explain's topics, the fish
        if (c.name == "explain") {
            for (const topics::Topic& t : topics::all()) {
                options.emplace_back(t.name);
            }
        } else if (c.name == "species" || c.name == "swim" || c.name == "reach" ||
                   c.name == "leap") {
            for (const species::Species& f : species::all()) {
                options.emplace_back(f.key);
            }
        }
        std::string list;
        for (const std::string& o : options) {
            list += (list.empty() ? "" : " ") + o;
        }
        io.out << "        " << c.name << ") COMPREPLY=($(compgen -W \"" << list
               << "\" -- \"$cur\")) ;;\n";
    }
    io.out << "    esac\n"
           << "    if [ ${#COMPREPLY[@]} -eq 0 ]; then\n"
           << "        COMPREPLY=($(compgen -f -- \"$cur\"))\n"
           << "    fi\n"
           << "}\n"
           << "complete -F _bafflewright bafflewright\n";
    return ok;
}

}  // namespace bw::cli
