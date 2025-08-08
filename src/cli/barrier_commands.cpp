#include <string>

#include "bafflewright/barrier.hpp"
#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/network.hpp"
#include "bafflewright/svg.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"
#include "commands.hpp"

namespace bw::cli {
namespace {

// a face's slope: a share, a percentage, one in so many, or upright
double face_slope(const std::optional<std::string>& word) {
    if (!word || text::lower(*word) == "upright") {
        return 2;
    }
    try {
        return hydraulics::parse_slope(*word);
    } catch (const InputError& e) {
        throw UsageError("--slope: " + e.detail() + ", or upright");
    }
}

}  // namespace

namespace {

// every structure of a survey scored for every fish
int survey_table(const std::vector<barrier::Structure>& structures,
                 const std::vector<const species::Species*>& fish, double temperature, bool as_json,
                 Streams& io) {
    std::vector<std::string> heading{"structure", "drop m"};
    for (const species::Species* f : fish) {
        heading.emplace_back(f->key);
    }
    text::Table t(heading);
    json::Value list = json::Value::array();
    int blocked = 0;
    for (const barrier::Structure& s : structures) {
        std::vector<std::string> row{s.name, text::fixed(s.drop, 2)};
        json::Value scores = json::Value::object();
        for (const species::Species* f : fish) {
            double p = barrier::score(s, *f, temperature).passability;
            blocked += p == barrier::impassable ? 1 : 0;
            row.push_back(text::fixed(p, 1));
            scores.put(std::string(f->key), p);
        }
        t.row(row);
        json::Value v = json::Value::object();
        v.put("structure", s.name).put("drop_m", s.drop).put("passability", scores);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("survey");
        v.put("structures", list);
        io.out << v.str();
        return blocked ? findings : ok;
    }
    io.out << t.str();
    return blocked ? findings : ok;
}

}  // namespace

int barrier_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    auto drop = args.quantity("drop", units::Kind::length);
    double depth = args.quantity("depth", units::Kind::length).value_or(0.3);
    double slope = face_slope(args.option("slope"));
    double pool = args.quantity("pool", units::Kind::length).value_or(0);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,sea-trout,brown-trout,grayling,chub,dace,eel");
    auto name = args.option("name");
    auto survey = args.option("survey");
    args.finish(0, 0);
    if (survey) {
        if (drop) {
            throw UsageError("give --drop or --survey, not both");
        }
        return survey_table(barrier::load(*survey), fish, temperature, as_json, io);
    }
    if (!drop) {
        throw UsageError("give --drop, the fall over the structure");
    }
    barrier::Structure s{name.value_or("the structure"), *drop, depth, slope, pool};
    text::Table t({"fish", "passes", "band", "why"});
    json::Value list = json::Value::array();
    int blocked = 0;
    for (const species::Species* f : fish) {
        barrier::Score sc = barrier::score(s, *f, temperature);
        blocked += sc.passability == barrier::impassable ? 1 : 0;
        t.row({std::string(f->key), text::fixed(sc.passability, 1), barrier::band(sc.passability),
               sc.reason});
        json::Value r = json::Value::object();
        r.put("fish", std::string(f->key))
            .put("passability", sc.passability)
            .put("band", barrier::band(sc.passability))
            .put("reason", sc.reason);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("barrier");
        v.put("name", s.name)
            .put("drop_m", s.drop)
            .put("depth_m", s.depth)
            .put("upright", slope >= 1)
            .put("pool_m", s.pool)
            .put("temperature_c", temperature)
            .put("fish", list);
        io.out << v.str();
        return blocked ? findings : ok;
    }
    facts(io.out, {
                      {"structure", s.name},
                      {"fall", units::show(s.drop, units::Kind::length) + ", " +
                                   (slope >= 1 ? std::string("upright")
                                               : "a face at " + hydraulics::show_slope(slope))},
                      {"over the crest", units::show(s.depth, units::Kind::length)},
                      {"pool below", units::show(s.pool, units::Kind::length)},
                  });
    io.out << "\n" << t.str();
    return blocked ? findings : ok;
}

}  // namespace bw::cli

namespace bw::cli {

namespace {

// the river as a tree from its mouth on the left: each reach a box in a column as far from the
// mouth as it lies, its rows taken in turn by the reaches at its head, the barrier at its foot
// and its passability for a fish under its name; red where none get past, amber where some do
std::string river_svg(const network::Network& n, const species::Species& fish,
                      const std::vector<double>& pass) {
    std::size_t count = n.reaches().size();
    std::vector<std::vector<std::size_t>> above(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (i != n.mouth()) {
            above[n.parent(i)].push_back(i);
        }
    }
    svg::Diagram d;
    d.title = "Reaches and barriers for " + std::string(fish.name);
    std::vector<std::size_t> box(count);
    int next_row = 0;
    // depth first, so a reach's head waters lie in the rows beside and below it
    std::vector<std::pair<std::size_t, int>> stack{{n.mouth(), 0}};
    while (!stack.empty()) {
        auto [i, column] = stack.back();
        stack.pop_back();
        const network::Reach& r = n.reaches()[i];
        std::string note = text::fixed(r.length / 1000, 1) + " km";
        std::string colour = "#2e7d32";
        if (r.barrier) {
            note += ", " + r.barrier->name + " " + text::fixed(pass[i], 1);
            colour = pass[i] <= 0 ? "#b0413e" : pass[i] < 1 ? "#c7841a" : colour;
        }
        box[i] = d.boxes.size();
        d.boxes.push_back({r.name, note, column, next_row, colour});
        if (above[i].empty()) {
            ++next_row;
        }
        for (auto it = above[i].rbegin(); it != above[i].rend(); ++it) {
            stack.emplace_back(*it, column + 1);
        }
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (i != n.mouth()) {
            d.arrows.emplace_back(box[n.parent(i)], box[i]);
        }
    }
    return d.str();
}

}  // namespace

namespace {

// the way from the mouth up to a reach: each barrier on it and the share of each fish still
// coming on above it
int way_to(const network::Network& n, const std::string& name,
           const std::vector<const species::Species*>& fish, double temperature, bool as_json,
           Streams& io) {
    std::size_t target = 0;
    try {
        target = n.find(name);
    } catch (const InputError& e) {
        throw UsageError("--to: " + e.detail());
    }
    std::vector<std::size_t> way = n.to_mouth(target);
    std::vector<std::string> heading{"barrier", "reach"};
    for (const species::Species* f : fish) {
        heading.emplace_back(f->key);
    }
    text::Table t(heading);
    std::vector<double> still(fish.size(), 1.0);
    json::Value list = json::Value::array();
    for (auto it = way.rbegin(); it != way.rend(); ++it) {
        const network::Reach& r = n.reaches()[*it];
        if (!r.barrier) {
            continue;
        }
        std::vector<std::string> row{r.barrier->name, r.name};
        json::Value shares = json::Value::object();
        for (std::size_t k = 0; k < fish.size(); ++k) {
            still[k] *= barrier::score(*r.barrier, *fish[k], temperature).passability;
            row.push_back(text::fixed(still[k], 2));
            shares.put(std::string(fish[k]->key), still[k]);
        }
        t.row(row);
        json::Value v = json::Value::object();
        v.put("barrier", r.barrier->name).put("reach", r.name).put("still_coming", shares);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("way");
        v.put("to", name).put("above_m", n.above(target)).put("barriers", list);
        io.out << v.str();
        return ok;
    }
    io.out << "From the mouth to " << name << ", with " << text::fixed(n.above(target) / 1000, 1)
           << " km of river at and above it; the share of each fish still coming on:\n\n"
           << t.str();
    return ok;
}

}  // namespace

int network_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool as_csv = args.flag("csv");
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,sea-trout,brown-trout,chub,eel");
    auto svg_path = args.option("svg");
    auto to = args.option("to");
    std::vector<std::string> words = args.finish(1, 1, "the river file");
    network::Network n = network::load(words[0]);
    if (to) {
        return way_to(n, *to, fish, temperature, as_json, io);
    }
    if (svg_path) {
        save(*svg_path, river_svg(n, *fish.front(), n.passabilities(*fish.front(), temperature)));
    }
    // each barrier's passability for each fish, and each fish's indexes
    std::vector<std::vector<double>> pass;
    for (const species::Species* f : fish) {
        pass.push_back(n.passabilities(*f, temperature));
    }
    std::vector<std::string> heading{"barrier", "reach", "drop m"};
    for (const species::Species* f : fish) {
        heading.emplace_back(f->key);
    }
    text::Table barriers(heading);
    json::Value list = json::Value::array();
    for (std::size_t i = 0; i < n.reaches().size(); ++i) {
        const network::Reach& r = n.reaches()[i];
        if (!r.barrier) {
            continue;
        }
        std::vector<std::string> row{r.barrier->name, r.name, text::fixed(r.barrier->drop, 2)};
        json::Value b = json::Value::object();
        json::Value scores = json::Value::object();
        for (std::size_t f = 0; f < fish.size(); ++f) {
            row.push_back(text::fixed(pass[f][i], 1));
            scores.put(std::string(fish[f]->key), pass[f][i]);
        }
        barriers.row(row);
        b.put("barrier", r.barrier->name)
            .put("reach", r.name)
            .put("drop_m", r.barrier->drop)
            .put("passability", scores);
        list.add(b);
    }
    text::Table indexes({"fish", "reached km", "DCI sea", "DCI river"});
    json::Value fish_list = json::Value::array();
    for (std::size_t f = 0; f < fish.size(); ++f) {
        double reached = n.reached(pass[f]);
        double d = n.diadromous(pass[f]);
        double p = n.potamodromous(pass[f]);
        indexes.row({std::string(fish[f]->key), text::fixed(reached / 1000, 1), text::fixed(d, 1),
                     text::fixed(p, 1)});
        json::Value v = json::Value::object();
        v.put("fish", std::string(fish[f]->key))
            .put("reached_m", reached)
            .put("dci_diadromous", d)
            .put("dci_potamodromous", p);
        fish_list.add(v);
    }
    if (as_json) {
        json::Value v = document("network");
        v.put("reaches", static_cast<int>(n.reaches().size()))
            .put("length_m", n.length())
            .put("barriers", list)
            .put("fish", fish_list);
        io.out << v.str();
        return ok;
    }
    if (as_csv) {
        io.out << barriers.csv();
        return ok;
    }
    facts(io.out, {
                      {"river", std::to_string(n.reaches().size()) + " reaches, " +
                                    text::fixed(n.length() / 1000, 1) + " km from " +
                                    n.reaches()[n.mouth()].name},
                      {"water", text::fixed(temperature, 1) + " C"},
                  });
    io.out << "\n" << barriers.str() << "\n" << indexes.str();
    return ok;
}

}  // namespace bw::cli

namespace bw::cli {

namespace {

// the river's worth with the best barriers each of a list of budgets eases
int worth_by_budget(const network::Network& n, const std::vector<const species::Species*>& fish,
                    double temperature, const std::string& words, double to, bool exact,
                    bool as_json, Streams& io) {
    std::vector<std::vector<double>> pass;
    for (const species::Species* f : fish) {
        pass.push_back(n.passabilities(*f, temperature));
    }
    text::Table t({"budget", "spent", "barriers", "worth"});
    json::Value list = json::Value::array();
    for (const std::string& w : text::split(words, ',')) {
        auto b = text::number(w);
        if (!b || !(*b >= 0)) {
            throw UsageError("--budgets is a list of sums of money, nothing or more, not " + w);
        }
        network::Plan plan =
            exact ? network::exact(n, pass, *b, to) : network::greedy(n, pass, *b, to);
        t.row({text::fixed(*b, 0), text::fixed(plan.cost, 0), std::to_string(plan.eased.size()),
               text::fixed(plan.after, 1)});
        json::Value v = json::Value::object();
        v.put("budget", *b)
            .put("cost", plan.cost)
            .put("eased", static_cast<int>(plan.eased.size()))
            .put("worth", plan.after);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("priority");
        v.put("method", exact ? "exact" : "greedy").put("budgets", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

}  // namespace

int priority_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool exact = args.flag("exact");
    auto budget = args.number("budget");
    auto budgets = args.option("budgets");
    double to = args.number("to").value_or(0.9);
    double temperature = temperature_option(args);
    auto fish = fish_option(args, "salmon,sea-trout,brown-trout,chub,eel");
    std::vector<std::string> words = args.finish(1, 1, "the river file");
    if (budgets) {
        if (budget) {
            throw UsageError("give --budget or --budgets, not both");
        }
        if (!(to > 0 && to <= 1)) {
            throw UsageError("--to is the passability an eased barrier reaches, more than 0");
        }
        return worth_by_budget(network::load(words[0]), fish, temperature, *budgets, to, exact,
                               as_json, io);
    }
    if (!budget || !(*budget >= 0)) {
        throw UsageError("give --budget, the money to spend, nothing or more");
    }
    if (!(to > 0 && to <= 1)) {
        throw UsageError(
            "--to is the passability an eased barrier reaches, more than 0, at most 1");
    }
    network::Network n = network::load(words[0]);
    std::vector<std::vector<double>> pass;
    for (const species::Species* f : fish) {
        pass.push_back(n.passabilities(*f, temperature));
    }
    network::Plan plan =
        exact ? network::exact(n, pass, *budget, to) : network::greedy(n, pass, *budget, to);
    text::Table t({"order", "barrier", "reach", "cost", "worth after"});
    json::Value list = json::Value::array();
    std::vector<std::size_t> so_far;
    double spent = 0;
    for (std::size_t k = 0; k < plan.eased.size(); ++k) {
        const network::Reach& r = n.reaches()[plan.eased[k]];
        so_far.push_back(plan.eased[k]);
        spent += r.cost;
        double w = network::worth(n, pass, so_far, to);
        t.row({std::to_string(k + 1), r.barrier->name, r.name, text::fixed(r.cost, 0),
               text::fixed(w, 1)});
        json::Value v = json::Value::object();
        v.put("barrier", r.barrier->name).put("reach", r.name).put("cost", r.cost).put("worth", w);
        list.add(v);
    }
    if (as_json) {
        json::Value v = document("priority");
        v.put("budget", *budget)
            .put("method", exact ? "exact" : "greedy")
            .put("eased_to", to)
            .put("cost", plan.cost)
            .put("worth_before", plan.before)
            .put("worth_after", plan.after)
            .put("eased", list);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"budget", text::fixed(*budget, 0) + ", " + text::fixed(spent, 0) + " spent"},
              {"chosen", exact ? "the best of every set" : "greedily, the best value first"},
              {"eased to", text::fixed(to, 2) + " for every fish"},
              {"worth", text::fixed(plan.before, 1) + " to " + text::fixed(plan.after, 1) +
                            ", the fish's mean index for sea fish"},
          });
    if (plan.eased.empty()) {
        io.out << "\nThe budget eases no barrier.\n";
        return ok;
    }
    io.out << "\n" << t.str();
    return ok;
}

}  // namespace bw::cli
