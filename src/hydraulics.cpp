#include "bafflewright/hydraulics.hpp"

#include <cmath>

#include "bafflewright/error.hpp"
#include "bafflewright/text.hpp"
#include "bafflewright/units.hpp"

namespace bw::hydraulics {
namespace {

using units::gravity;

void positive(double v, const char* what) {
    if (!(v > 0) || !std::isfinite(v)) {
        throw InputError(std::string(what) + " is more than nothing");
    }
}

void not_negative(double v, const char* what) {
    if (!(v >= 0) || !std::isfinite(v)) {
        throw InputError(std::string(what) + " is nothing or more");
    }
}

void coefficient_in_range(double c) {
    if (!(c > 0.2 && c <= 1.0)) {
        throw InputError("a discharge coefficient is from 0.2 to 1, not " + text::fixed(c, 3));
    }
}

}  // namespace

double weir_flow(double width, double head, double coefficient) {
    positive(width, "a weir's width");
    not_negative(head, "the head over a weir");
    coefficient_in_range(coefficient);
    return 2.0 / 3.0 * coefficient * width * std::sqrt(2 * gravity) * std::pow(head, 1.5);
}

double weir_head(double width, double flow, double coefficient) {
    positive(width, "a weir's width");
    not_negative(flow, "the flow over a weir");
    coefficient_in_range(coefficient);
    return std::pow(flow / (2.0 / 3.0 * coefficient * width * std::sqrt(2 * gravity)), 2.0 / 3.0);
}

double submergence(double upstream_head, double downstream_head) {
    positive(upstream_head, "the head above a weir");
    if (downstream_head <= 0) {
        return 1;
    }
    if (downstream_head >= upstream_head) {
        throw InputError("the water below a weir stands as high as the water above it");
    }
    return std::pow(1 - std::pow(downstream_head / upstream_head, 1.5), 0.385);
}

double orifice_flow(double area, double drop, double coefficient) {
    positive(area, "an opening's area");
    not_negative(drop, "the drop across an opening");
    coefficient_in_range(coefficient);
    return coefficient * area * std::sqrt(2 * gravity * drop);
}

double slot_flow(double width, double depth, double drop, double coefficient) {
    positive(width, "a slot's width");
    positive(depth, "the depth at a slot");
    not_negative(drop, "the drop across a slot");
    coefficient_in_range(coefficient);
    return coefficient * width * depth * std::sqrt(2 * gravity * drop);
}

double jet_speed(double drop) {
    not_negative(drop, "a drop");
    return std::sqrt(2 * gravity * drop);
}

double dissipation(double flow, double drop, double volume) {
    not_negative(flow, "a pool's flow");
    not_negative(drop, "the drop into a pool");
    positive(volume, "a pool's volume");
    return units::water * gravity * flow * drop / volume;
}

double froude(double speed, double depth) {
    not_negative(speed, "a speed");
    positive(depth, "a depth");
    return speed / std::sqrt(gravity * depth);
}

double parse_slope(std::string_view input) {
    std::string_view t = text::trim(input);
    double slope = 0;
    if (auto colon = t.find(':'); colon != std::string_view::npos) {
        auto rise = text::number(t.substr(0, colon));
        auto run = text::number(t.substr(colon + 1));
        if (!rise || !run || !(*run > 0)) {
            throw InputError("a slope of one in so many is written 1:20, not " + std::string(t));
        }
        slope = *rise / *run;
    } else if (!t.empty() && t.back() == '%') {
        auto p = text::number(t.substr(0, t.size() - 1));
        if (!p) {
            throw InputError("a slope in per cent is written 5%, not " + std::string(t));
        }
        slope = *p / 100;
    } else {
        auto v = text::number(t);
        if (!v) {
            throw InputError("a slope is written 0.05, 5% or 1:20, not " + std::string(t));
        }
        slope = *v;
    }
    if (!(slope > 0 && slope < 1)) {
        throw InputError("a slope is more than flat and less than one in one, not " +
                         std::string(t));
    }
    return slope;
}

std::string show_slope(double slope) {
    double run = 1 / slope;
    return "1:" + text::fixed(run, run < 10 ? 1 : 0) + " (" + text::fixed(100 * slope, 1) + "%)";
}

}  // namespace bw::hydraulics
