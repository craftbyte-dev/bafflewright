#include <optional>
#include <string>

#include "bafflewright/check.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/pass.hpp"
#include "bafflewright/site.hpp"
#include "bafflewright/text.hpp"
#include "commands.hpp"

namespace bw::cli {

int check_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool list_rules = args.flag("rules");
    std::vector<std::string> words = args.finish(list_rules ? 0 : 1, 1, "the site file");
    if (list_rules) {
        text::Table t({"rule", "says"});
        json::Value list = json::Value::array();
        for (const check::Rule& r : check::rules()) {
            t.row({std::string(r.name), std::string(r.says)});
            json::Value v = json::Value::object();
            v.put("rule", std::string(r.name)).put("says", std::string(r.says));
            list.add(v);
        }
        if (as_json) {
            json::Value v = document("rules");
            v.put("rules", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    site::File f = site::load(words[0]);
    pass::Pass p = pass::of(f);
    std::optional<flows::Record> record;
    if (!f.site.flows_path.empty()) {
        record = flows::load(f.site.flows_path);
    }
    auto found = check::run(f.site, p, record);
    if (as_json) {
        json::Value v = document("check");
        json::Value list = json::Value::array();
        for (const check::Finding& x : found) {
            json::Value r = json::Value::object();
            r.put("rule", std::string(x.rule)).put("message", x.message);
            list.add(r);
        }
        v.put("site", f.site.name)
            .put("rules", static_cast<int>(check::rules().size()))
            .put("flows_checked", record.has_value())
            .put("findings", list);
        io.out << v.str();
        return found.empty() ? ok : findings;
    }
    if (found.empty()) {
        io.out << f.site.name << ": the pass keeps all " << check::rules().size() << " rules"
               << (record ? "" : ", those needing flows passed over for want of a record") << ".\n";
        return ok;
    }
    text::Table t({"rule", "finding"});
    for (const check::Finding& x : found) {
        t.row({std::string(x.rule), x.message});
    }
    io.out << f.site.name << ": " << found.size() << (found.size() == 1 ? " finding" : " findings")
           << "\n\n"
           << t.str();
    return findings;
}

}  // namespace bw::cli
