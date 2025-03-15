#include "bafflewright/rating.hpp"

#include <algorithm>
#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/flows.hpp"
#include "bafflewright/hydraulics.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::rating {
namespace {

struct Line {
    double intercept;
    double slope;
    double squares;
};

// least squares of ln Q on ln (h - z)
Line regress(const std::vector<Gauging>& g, double datum) {
    double n = static_cast<double>(g.size());
    double sx = 0;
    double sy = 0;
    double sxx = 0;
    double sxy = 0;
    for (const Gauging& x : g) {
        double lx = std::log(x.level - datum);
        double ly = std::log(x.flow);
        sx += lx;
        sy += ly;
        sxx += lx * lx;
        sxy += lx * ly;
    }
    double denominator = n * sxx - sx * sx;
    if (!(std::abs(denominator) > 1e-12)) {
        throw InputError("the gaugings are all at one level");
    }
    double slope = (n * sxy - sx * sy) / denominator;
    double intercept = (sy - slope * sx) / n;
    double squares = 0;
    for (const Gauging& x : g) {
        double r = std::log(x.flow) - intercept - slope * std::log(x.level - datum);
        squares += r * r;
    }
    return {intercept, slope, squares};
}

}  // namespace

double Power::level(double q) const {
    if (!(q >= 0)) {
        throw InputError("a flow is nothing or more");
    }
    return datum + std::pow(q / a, 1 / b);
}

double Power::flow(double h) const {
    return h <= datum ? 0 : a * std::pow(h - datum, b);
}

Fit fit(const std::vector<Gauging>& gaugings, std::optional<double> datum) {
    if (gaugings.size() < 3) {
        throw InputError("a rating needs three gaugings or more");
    }
    double lowest = gaugings.front().level;
    for (const Gauging& g : gaugings) {
        if (!(g.flow > 0) || !std::isfinite(g.flow) || !std::isfinite(g.level)) {
            throw InputError("a gauging's flow is more than nothing");
        }
        lowest = std::min(lowest, g.level);
    }
    double z = 0;
    if (datum) {
        if (!(*datum < lowest)) {
            throw InputError("the datum is below the lowest gauging, " + text::fixed(lowest, 3) +
                             " m");
        }
        z = *datum;
    } else {
        // the best datum lies within a few metres below the lowest gauging; the fit's squares
        // fall to one least, found by golden sections
        double lo = lowest - 5;
        double hi = lowest - 1e-4;
        const double golden = (std::sqrt(5.0) - 1) / 2;
        double x1 = hi - golden * (hi - lo);
        double x2 = lo + golden * (hi - lo);
        double f1 = regress(gaugings, x1).squares;
        double f2 = regress(gaugings, x2).squares;
        for (int i = 0; i < 100; ++i) {
            if (f1 < f2) {
                hi = x2;
                x2 = x1;
                f2 = f1;
                x1 = hi - golden * (hi - lo);
                f1 = regress(gaugings, x1).squares;
            } else {
                lo = x1;
                x1 = x2;
                f1 = f2;
                x2 = lo + golden * (hi - lo);
                f2 = regress(gaugings, x2).squares;
            }
        }
        z = (lo + hi) / 2;
    }
    Line line = regress(gaugings, z);
    if (!(line.slope > 0)) {
        throw InputError("the gaugings' flows do not rise with their levels");
    }
    double n = static_cast<double>(gaugings.size());
    return {
        {z, std::exp(line.intercept), line.slope}, std::sqrt(line.squares / n), gaugings.size()};
}

std::vector<Gauging> read(const csv::Table& table) {
    std::size_t level = table.column("level");
    auto [flow, unit] = flows::flow_column(table);
    std::vector<Gauging> out;
    for (std::size_t r = 0; r < table.size(); ++r) {
        out.push_back(
            {table.number(r, level), units::held(table.number(r, flow), unit, units::Kind::flow)});
    }
    return out;
}

std::vector<Gauging> load(const std::string& path) {
    try {
        return read(csv::load(path));
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

double Weir::level(double q) const {
    return crest + hydraulics::weir_head(width, q, coefficient);
}

}  // namespace bw::rating
