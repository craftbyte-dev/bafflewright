#include "bafflewright/network.hpp"

#include <algorithm>
#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::network {

Network::Network(std::vector<Reach> reaches) : reaches_(std::move(reaches)) {
    if (reaches_.empty()) {
        throw InputError("a river has one reach or more");
    }
    std::map<std::string, std::size_t> place;
    for (std::size_t i = 0; i < reaches_.size(); ++i) {
        const Reach& r = reaches_[i];
        if (r.name.empty()) {
            throw InputError("a reach has a name", r.line);
        }
        if (!place.emplace(r.name, i).second) {
            throw InputError("reach " + r.name + " is given twice", r.line);
        }
        if (!(r.length > 0) || !std::isfinite(r.length)) {
            throw InputError("reach " + r.name + "'s length is more than nothing", r.line);
        }
    }
    parent_.assign(reaches_.size(), 0);
    int mouths = 0;
    for (std::size_t i = 0; i < reaches_.size(); ++i) {
        const Reach& r = reaches_[i];
        if (r.parent.empty()) {
            ++mouths;
            mouth_ = i;
            parent_[i] = i;
            if (r.barrier) {
                throw InputError("the mouth has no barrier at its foot: it meets the sea", r.line);
            }
            continue;
        }
        auto p = place.find(r.parent);
        if (p == place.end()) {
            throw InputError("reach " + r.name + " runs into " + r.parent + ", which is not given",
                             r.line);
        }
        parent_[i] = p->second;
    }
    if (mouths != 1) {
        throw InputError("a river has one mouth, a reach running into nothing, not " +
                         std::to_string(mouths));
    }
    // every reach must come down to the mouth, or the reaches run round in a ring
    for (std::size_t i = 0; i < reaches_.size(); ++i) {
        std::size_t at = i;
        for (std::size_t steps = 0; at != mouth_; ++steps) {
            if (steps > reaches_.size()) {
                throw InputError("reach " + reaches_[i].name + " never comes down to the mouth",
                                 reaches_[i].line);
            }
            at = parent_[at];
        }
    }
}

double Network::length() const {
    double sum = 0;
    for (const Reach& r : reaches_) {
        sum += r.length;
    }
    return sum;
}

std::size_t Network::find(const std::string& name) const {
    std::vector<std::string> names;
    for (std::size_t i = 0; i < reaches_.size(); ++i) {
        if (reaches_[i].name == name) {
            return i;
        }
        names.push_back(reaches_[i].name);
    }
    auto near = text::nearest(name, names);
    throw InputError("no reach " + name + (near ? "; did you mean " + *near + "?" : ""));
}

double Network::above(std::size_t i) const {
    double sum = 0;
    for (std::size_t j = 0; j < reaches_.size(); ++j) {
        std::vector<std::size_t> way = to_mouth(j);
        if (std::find(way.begin(), way.end(), i) != way.end()) {
            sum += reaches_[j].length;
        }
    }
    return sum;
}

std::vector<std::size_t> Network::to_mouth(std::size_t i) const {
    std::vector<std::size_t> out{i};
    while (out.back() != mouth_) {
        out.push_back(parent_[out.back()]);
    }
    return out;
}

double Network::between(std::size_t i, std::size_t j, const std::vector<double>& pass) const {
    if (i == j) {
        return 1;
    }
    std::vector<std::size_t> up = to_mouth(i);
    std::vector<std::size_t> down = to_mouth(j);
    // the reach where the two ways down meet: its own barrier is not between them
    std::size_t meet = mouth_;
    for (std::size_t a : up) {
        if (std::find(down.begin(), down.end(), a) != down.end()) {
            meet = a;
            break;
        }
    }
    double share = 1;
    for (const auto* way : {&up, &down}) {
        for (std::size_t a : *way) {
            if (a == meet) {
                break;
            }
            share *= pass[a];
        }
    }
    return share;
}

double Network::reached(const std::vector<double>& pass) const {
    double sum = 0;
    for (std::size_t i = 0; i < reaches_.size(); ++i) {
        sum += reaches_[i].length * between(i, mouth_, pass);
    }
    return sum;
}

double Network::diadromous(const std::vector<double>& pass) const {
    return 100 * reached(pass) / length();
}

double Network::potamodromous(const std::vector<double>& pass) const {
    double sum = 0;
    for (std::size_t i = 0; i < reaches_.size(); ++i) {
        for (std::size_t j = 0; j < reaches_.size(); ++j) {
            sum += reaches_[i].length * reaches_[j].length * between(i, j, pass);
        }
    }
    double l = length();
    return 100 * sum / (l * l);
}

std::vector<double> Network::passabilities(const species::Species& fish, double temperature) const {
    std::vector<double> out;
    for (const Reach& r : reaches_) {
        out.push_back(r.barrier ? barrier::score(*r.barrier, fish, temperature).passability : 1);
    }
    return out;
}

Network read(const csv::Table& table) {
    std::size_t name = table.column("reach");
    std::size_t parent = table.column("parent");
    std::size_t length = table.heading().size();
    for (std::size_t c = 0; c < table.heading().size(); ++c) {
        if (table.heading()[c].rfind("length", 0) == 0) {
            length = c;
            break;
        }
    }
    if (length == table.heading().size()) {
        throw InputError("a river's table has a length column, as length km");
    }
    std::string unit(text::trim(table.heading()[length].substr(6)));
    if (unit.empty()) {
        unit = "m";
    }
    if (!units::knows(unit, units::Kind::length)) {
        throw InputError("the length column's unit, " + unit + ", is not a unit of length");
    }
    auto optional = [&](std::size_t r, const char* column, double fallback) {
        if (!table.has(column) || text::trim(table.text(r, table.column(column))).empty()) {
            return fallback;
        }
        return table.number(r, table.column(column));
    };
    std::vector<Reach> reaches;
    for (std::size_t r = 0; r < table.size(); ++r) {
        Reach reach;
        reach.name = std::string(text::trim(table.text(r, name)));
        std::string p(text::trim(table.text(r, parent)));
        reach.parent = p == "-" ? "" : p;
        reach.length = units::held(table.number(r, length), unit, units::Kind::length);
        reach.line = table.line(r);
        if (table.has("drop") && !text::trim(table.text(r, table.column("drop"))).empty()) {
            barrier::Structure s;
            s.name = table.has("barrier")
                         ? std::string(text::trim(table.text(r, table.column("barrier"))))
                         : "";
            if (s.name.empty()) {
                s.name = "below " + reach.name;
            }
            s.drop = table.number(r, table.column("drop"));
            s.depth = optional(r, "depth", 0.3);
            s.pool = optional(r, "pool", 0);
            std::string slope = table.has("slope")
                                    ? std::string(text::trim(table.text(r, table.column("slope"))))
                                    : "";
            try {
                s.slope = slope.empty() || text::lower(slope) == "upright"
                              ? 2
                              : hydraulics::parse_slope(slope);
            } catch (const InputError& e) {
                throw InputError(e.detail(), reach.line);
            }
            reach.barrier = s;
        }
        if (table.has("cost")) {
            reach.cost = optional(r, "cost", 0);
            if (!(reach.cost >= 0)) {
                throw InputError("a cost is nothing or more", reach.line);
            }
        }
        reaches.push_back(reach);
    }
    return Network(std::move(reaches));
}

double worth(const Network& n, const std::vector<std::vector<double>>& pass,
             const std::vector<std::size_t>& eased, double to) {
    if (pass.empty()) {
        throw InputError("a river is worth something to one fish or more");
    }
    double sum = 0;
    for (std::vector<double> p : pass) {
        for (std::size_t i : eased) {
            p[i] = std::max(p[i], to);
        }
        sum += n.diadromous(p);
    }
    return sum / static_cast<double>(pass.size());
}

namespace {

// the barriers that can be eased: those with a cost
std::vector<std::size_t> candidates(const Network& n) {
    std::vector<std::size_t> out;
    for (std::size_t i = 0; i < n.reaches().size(); ++i) {
        if (n.reaches()[i].barrier && n.reaches()[i].cost > 0) {
            out.push_back(i);
        }
    }
    return out;
}

void check_plan(double budget, double to) {
    if (!(budget >= 0) || !std::isfinite(budget)) {
        throw InputError("a budget is nothing or more");
    }
    if (!(to > 0 && to <= 1)) {
        throw InputError("an eased barrier lets through more than none and at most all");
    }
}

}  // namespace

Plan greedy(const Network& n, const std::vector<std::vector<double>>& pass, double budget,
            double to) {
    check_plan(budget, to);
    Plan plan{{}, 0, worth(n, pass, {}, to), 0};
    plan.after = plan.before;
    std::vector<std::size_t> left = candidates(n);
    while (true) {
        std::size_t best = left.size();
        double best_rate = 0;
        double best_worth = plan.after;
        for (std::size_t k = 0; k < left.size(); ++k) {
            double cost = n.reaches()[left[k]].cost;
            if (plan.cost + cost > budget) {
                continue;
            }
            std::vector<std::size_t> trial = plan.eased;
            trial.push_back(left[k]);
            double w = worth(n, pass, trial, to);
            double rate = (w - plan.after) / cost;
            if (rate > best_rate) {
                best = k;
                best_rate = rate;
                best_worth = w;
            }
        }
        if (best == left.size()) {
            return plan;
        }
        plan.eased.push_back(left[best]);
        plan.cost += n.reaches()[left[best]].cost;
        plan.after = best_worth;
        left.erase(left.begin() + static_cast<std::ptrdiff_t>(best));
    }
}

Plan exact(const Network& n, const std::vector<std::vector<double>>& pass, double budget,
           double to) {
    check_plan(budget, to);
    std::vector<std::size_t> c = candidates(n);
    if (c.size() > 20) {
        throw InputError("too many barriers with costs, " + std::to_string(c.size()) +
                         ", to try every set of; ease them greedily");
    }
    Plan plan{{}, 0, worth(n, pass, {}, to), 0};
    plan.after = plan.before;
    for (unsigned long set = 1; set < (1ul << c.size()); ++set) {
        std::vector<std::size_t> eased;
        double cost = 0;
        for (std::size_t k = 0; k < c.size(); ++k) {
            if ((set >> k) & 1ul) {
                eased.push_back(c[k]);
                cost += n.reaches()[c[k]].cost;
            }
        }
        if (cost > budget) {
            continue;
        }
        double w = worth(n, pass, eased, to);
        // the most worth, and of equal worth the cheaper
        if (w > plan.after + 1e-9 || (std::abs(w - plan.after) <= 1e-9 && cost < plan.cost)) {
            plan.eased = eased;
            plan.cost = cost;
            plan.after = w;
        }
    }
    return plan;
}

Network load(const std::string& path) {
    try {
        return read(csv::load(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

}  // namespace bw::network
