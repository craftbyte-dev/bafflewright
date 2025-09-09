#include "bafflewright/cli.hpp"

#include <algorithm>
#include <array>
#include <exception>
#include <string>

#include "bafflewright/check.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/topics.hpp"
#include "bafflewright/version.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

const Command* find(std::string_view name) {
    for (const Command& c : command_table()) {
        if (c.name == name) {
            return &c;
        }
    }
    return nullptr;
}

void overview(std::ostream& out) {
    out << "usage: bafflewright COMMAND [OPTIONS]\n\n"
        << "Designing and checking fish passes at weirs and dams.\n";
    std::size_t width = 0;
    for (const Command& c : command_table()) {
        width = std::max(width, c.name.size());
    }
    for (const Group& g : group_table()) {
        out << "\n" << g.title << ":\n";
        for (std::string_view name : g.names) {
            if (name.empty()) {
                continue;
            }
            const Command* c = find(name);
            out << "  " << name << std::string(width - name.size() + 2, ' ')
                << (c ? c->summary : std::string_view("")) << "\n";
        }
    }
    out << "\nbafflewright help COMMAND shows what a command does.\n";
}

void help(const Command& c, std::ostream& out) {
    out << "usage: bafflewright " << c.name << " " << c.usage << "\n\n"
        << c.summary << ".\n\n"
        << c.details << "\n";
}

}  // namespace

std::vector<std::string> listed_commands() {
    std::vector<std::string> out;
    for (const Group& g : group_table()) {
        for (std::string_view name : g.names) {
            if (!name.empty()) {
                out.emplace_back(name);
            }
        }
    }
    return out;
}

std::vector<std::string> all_commands() {
    std::vector<std::string> out;
    for (const Command& c : command_table()) {
        out.emplace_back(c.name);
    }
    return out;
}

int run(const std::vector<std::string>& words, std::istream& in, std::ostream& out,
        std::ostream& err) {
    if (words.empty()) {
        overview(err);
        return usage;
    }
    const std::string& name = words.front();
    if (name == "help" || name == "--help" || name == "-h") {
        if (words.size() == 1) {
            overview(out);
            return ok;
        }
        if (words[1] == "--json") {
            // every command, its group, summary and usage, for other tools to read
            json::Value v = document("commands");
            json::Value list = json::Value::array();
            for (const Group& g : group_table()) {
                for (std::string_view n : g.names) {
                    if (n.empty()) {
                        continue;
                    }
                    const Command* c = find(n);
                    json::Value r = json::Value::object();
                    r.put("name", std::string(c->name))
                        .put("group", std::string(g.title))
                        .put("summary", std::string(c->summary))
                        .put("usage", std::string(c->usage));
                    list.add(r);
                }
            }
            v.put("commands", list);
            out << v.str();
            return ok;
        }
        if (words[1] == "--all") {
            // every command's help in the order the overview lists them
            bool first = true;
            for (const std::string& n : listed_commands()) {
                out << (first ? "" : "\n");
                help(*find(n), out);
                first = false;
            }
            return ok;
        }
        const Command* c = find(words[1]);
        if (!c) {
            err << "bafflewright: no command " << words[1];
            if (auto near = text::nearest(words[1], all_commands())) {
                err << "; did you mean " << *near << "?";
            }
            err << "\n";
            return usage;
        }
        help(*c, out);
        return ok;
    }
    if (name == "--version" || name == "version") {
        if (words.size() == 2 && words[1] == "--json") {
            json::Value v = document("version");
            json::Value types = json::Value::array();
            for (pass::Type t : {pass::Type::vertical_slot, pass::Type::pool_weir,
                                 pass::Type::bypass, pass::Type::denil}) {
                types.add(pass::type_name(t));
            }
            v.put("version", std::string(version))
                .put("commands", static_cast<int>(command_table().size()))
                .put("species", static_cast<int>(species::all().size()))
                .put("pass_types", types)
                .put("topics", static_cast<int>(topics::all().size()))
                .put("check_rules", static_cast<int>(check::rules().size()));
            out << v.str();
            return ok;
        }
        out << "bafflewright " << version << "\n";
        return ok;
    }
    const Command* c = find(name);
    if (!c) {
        err << "bafflewright: no command " << name;
        if (auto near = text::nearest(name, all_commands())) {
            err << "; did you mean " << *near << "?";
        }
        err << "\n\n";
        overview(err);
        return usage;
    }
    Args args(std::vector<std::string>(words.begin() + 1, words.end()));
    Streams io{in, out};
    try {
        if (args.flag("help")) {
            help(*c, out);
            return ok;
        }
        return c->run(args, io);
    } catch (const UsageError& e) {
        err << "bafflewright " << c->name << ": " << e.what() << "\nusage: bafflewright " << c->name
            << " " << c->usage << "\n";
        return usage;
    } catch (const InputError& e) {
        err << "bafflewright " << c->name << ": " << e.what() << "\n";
        return failed;
    } catch (const DesignError& e) {
        err << "bafflewright " << c->name << ": " << e.what() << "\n";
        return failed;
    } catch (const std::exception& e) {
        err << "bafflewright " << c->name << ": internal fault: " << e.what() << "\n";
        return fault;
    }
}

}  // namespace bw::cli
