#include "bafflewright/svg.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "bafflewright/error.hpp"

namespace bw::svg {
namespace {

constexpr double width = 720;
constexpr double height = 480;
constexpr double left = 70;
constexpr double right = 170;
constexpr double top = 40;
constexpr double bottom = 55;

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f", v);
    return buf;
}

std::string label(double v) {
    char buf[32];
    if (std::abs(v) >= 1000 || v == std::floor(v)) {
        std::snprintf(buf, sizeof buf, "%.0f", v);
    } else if (std::abs(v) >= 1) {
        std::snprintf(buf, sizeof buf, "%.1f", v);
    } else {
        std::snprintf(buf, sizeof buf, "%.2g", v);
    }
    return buf;
}

}  // namespace

std::vector<double> ticks(double low, double high, int wanted) {
    if (!(high > low) || wanted < 2) {
        return {low};
    }
    double raw = (high - low) / wanted;
    double power = std::pow(10.0, std::floor(std::log10(raw)));
    double step = power;
    for (double m : {1.0, 2.0, 5.0, 10.0}) {
        if (raw <= m * power) {
            step = m * power;
            break;
        }
    }
    std::vector<double> out;
    // whole multiples of the step, so no error builds up from one tick to the next
    auto first = static_cast<long long>(std::ceil(low / step - 1e-9));
    auto last = static_cast<long long>(std::floor(high / step + 1e-9));
    for (long long k = first; k <= last; ++k) {
        out.push_back(static_cast<double>(k) * step);
    }
    return out;
}

std::string colour(std::size_t i) {
    constexpr const char* palette[] = {"#1f6f8b", "#b0413e", "#d9822b", "#3c8d2f", "#7b4f9d",
                                       "#8c6d31", "#d45d9b", "#4d4d4d", "#2a9d8f", "#a0a032"};
    return palette[i % 10];
}

std::string escape(const std::string& text) {
    std::string out;
    for (char c : text) {
        switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            default:
                out += c;
        }
    }
    return out;
}

std::string Chart::str() const {
    double x0 = x_min;
    double x1 = x_max;
    double y0 = y_min;
    double y1 = y_max;
    bool any = false;
    for (const Series& s : series) {
        for (std::size_t i = 0; i < std::min(s.x.size(), s.y.size()); ++i) {
            if (!std::isfinite(s.x[i]) || !std::isfinite(s.y[i])) {
                continue;
            }
            any = true;
            if (std::isnan(x_min))
                x0 = std::isnan(x0) ? s.x[i] : std::min(x0, s.x[i]);
            if (std::isnan(x_max))
                x1 = std::isnan(x1) ? s.x[i] : std::max(x1, s.x[i]);
            if (std::isnan(y_min))
                y0 = std::isnan(y0) ? s.y[i] : std::min(y0, s.y[i]);
            if (std::isnan(y_max))
                y1 = std::isnan(y1) ? s.y[i] : std::max(y1, s.y[i]);
        }
    }
    if (!any) {
        throw InputError("a chart needs something to draw");
    }
    // bars stand on nothing, and need half a step of room at each end
    int bar_series = 0;
    for (const Series& s : series) {
        bar_series += s.bars ? 1 : 0;
    }
    if (bar_series > 0) {
        y0 = std::min(y0, 0.0);
        y1 = std::max(y1, 0.0);
        if (std::isnan(x_min)) {
            x0 -= 0.5;
        }
        if (std::isnan(x_max)) {
            x1 += 0.5;
        }
    }
    if (!(x1 > x0)) {
        x1 = x0 + 1;
    }
    if (!(y1 > y0)) {
        y1 = y0 + 1;
    }
    double plot_w = width - left - right;
    double plot_h = height - top - bottom;
    auto px = [&](double x) { return left + (x - x0) / (x1 - x0) * plot_w; };
    auto py = [&](double y) { return top + (1 - (y - y0) / (y1 - y0)) * plot_h; };
    std::string out =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"720\" height=\"480\" "
        "viewBox=\"0 0 720 480\" font-family=\"sans-serif\" font-size=\"12\">\n";
    out += "<rect width=\"720\" height=\"480\" fill=\"white\"/>\n";
    out += "<text x=\"" + num(left) + "\" y=\"24\" font-size=\"15\">" + escape(title) + "</text>\n";
    // the grid and its labels
    std::vector<double> xs;
    if (x_names.empty()) {
        xs = ticks(x0, x1);
    } else {
        for (std::size_t i = 0; i < x_names.size(); ++i) {
            xs.push_back(static_cast<double>(i + 1));
        }
    }
    for (double t : xs) {
        if (t < x0 || t > x1) {
            continue;
        }
        std::string name =
            x_names.empty() ? label(t) : escape(x_names[static_cast<std::size_t>(t) - 1]);
        out += "<line x1=\"" + num(px(t)) + "\" y1=\"" + num(top) + "\" x2=\"" + num(px(t)) +
               "\" y2=\"" + num(top + plot_h) + "\" stroke=\"#e4e4e4\"/>\n";
        out += "<text x=\"" + num(px(t)) + "\" y=\"" + num(top + plot_h + 18) +
               "\" text-anchor=\"middle\">" + name + "</text>\n";
    }
    for (double t : ticks(y0, y1)) {
        out += "<line x1=\"" + num(left) + "\" y1=\"" + num(py(t)) + "\" x2=\"" +
               num(left + plot_w) + "\" y2=\"" + num(py(t)) + "\" stroke=\"#e4e4e4\"/>\n";
        out += "<text x=\"" + num(left - 8) + "\" y=\"" + num(py(t) + 4) +
               "\" text-anchor=\"end\">" + label(t) + "</text>\n";
    }
    out += "<rect x=\"" + num(left) + "\" y=\"" + num(top) + "\" width=\"" + num(plot_w) +
           "\" height=\"" + num(plot_h) + "\" fill=\"none\" stroke=\"#555\"/>\n";
    out += "<text x=\"" + num(left + plot_w / 2) + "\" y=\"" + num(height - 12) +
           "\" text-anchor=\"middle\">" + escape(x_label) + "</text>\n";
    out += "<text transform=\"translate(18 " + num(top + plot_h / 2) +
           ") rotate(-90)\" text-anchor=\"middle\">" + escape(y_label) + "</text>\n";
    for (const Level& l : levels) {
        if (l.y < y0 || l.y > y1) {
            continue;
        }
        out += "<line x1=\"" + num(left) + "\" y1=\"" + num(py(l.y)) + "\" x2=\"" +
               num(left + plot_w) + "\" y2=\"" + num(py(l.y)) +
               "\" stroke=\"#b0413e\" stroke-dasharray=\"2 4\"/>\n";
        out += "<text x=\"" + num(left + plot_w - 4) + "\" y=\"" + num(py(l.y) - 4) +
               "\" text-anchor=\"end\" fill=\"#b0413e\">" + escape(l.name) + "</text>\n";
    }
    // each series, clipped to the plot, and its line in the legend
    double legend_y = top + 10;
    int bar = 0;
    // the bars of each x share the space between it and the next, side by side
    double slot = bar_series > 0 ? 0.8 / bar_series : 0;
    for (const Series& s : series) {
        if (s.bars) {
            for (std::size_t i = 0; i < std::min(s.x.size(), s.y.size()); ++i) {
                if (!std::isfinite(s.x[i]) || !std::isfinite(s.y[i])) {
                    continue;
                }
                double a = s.x[i] - 0.4 + bar * slot;
                double y = std::clamp(s.y[i], y0, y1);
                double top_y = std::min(py(y), py(0));
                out += "<rect x=\"" + num(px(a)) + "\" y=\"" + num(top_y) + "\" width=\"" +
                       num(px(a + slot) - px(a)) + "\" height=\"" + num(std::abs(py(y) - py(0))) +
                       "\" fill=\"" + escape(s.colour) + "\"/>\n";
            }
            ++bar;
            double lx = left + plot_w + 15;
            out += "<rect x=\"" + num(lx) + "\" y=\"" + num(legend_y - 6) +
                   "\" width=\"24\" height=\"12\" fill=\"" + escape(s.colour) + "\"/>\n";
            out += "<text x=\"" + num(lx + 30) + "\" y=\"" + num(legend_y + 4) + "\">" +
                   escape(s.name) + "</text>\n";
            legend_y += 20;
            continue;
        }
        std::string points;
        for (std::size_t i = 0; i < std::min(s.x.size(), s.y.size()); ++i) {
            double x = s.x[i];
            double y = s.y[i];
            if (!std::isfinite(x) || !std::isfinite(y) || x < x0 || x > x1) {
                continue;
            }
            y = std::clamp(y, y0, y1);
            points += (points.empty() ? "" : " ") + num(px(x)) + "," + num(py(y));
        }
        out += "<polyline fill=\"none\" stroke=\"" + escape(s.colour) + "\" stroke-width=\"2\"" +
               (s.dashed ? std::string(" stroke-dasharray=\"6 4\"") : std::string()) +
               " points=\"" + points + "\"/>\n";
        double lx = left + plot_w + 15;
        out += "<line x1=\"" + num(lx) + "\" y1=\"" + num(legend_y) + "\" x2=\"" + num(lx + 24) +
               "\" y2=\"" + num(legend_y) + "\" stroke=\"" + escape(s.colour) +
               "\" stroke-width=\"2\"" +
               (s.dashed ? std::string(" stroke-dasharray=\"6 4\"") : std::string()) + "/>\n";
        out += "<text x=\"" + num(lx + 30) + "\" y=\"" + num(legend_y + 4) + "\">" +
               escape(s.name) + "</text>\n";
        legend_y += 20;
    }
    return out + "</svg>\n";
}

std::string Diagram::str() const {
    if (boxes.empty()) {
        throw InputError("a diagram needs a box to draw");
    }
    constexpr double box_w = 120;
    constexpr double box_h = 44;
    constexpr double gap_x = 50;
    constexpr double gap_y = 22;
    constexpr double margin = 30;
    int columns = 0;
    int rows = 0;
    for (const Box& b : boxes) {
        columns = std::max(columns, b.column + 1);
        rows = std::max(rows, b.row + 1);
    }
    double w = 2 * margin + columns * box_w + (columns - 1) * gap_x;
    double h = 2 * margin + 30 + rows * box_h + (rows - 1) * gap_y;
    auto x_of = [&](const Box& b) { return margin + b.column * (box_w + gap_x); };
    auto y_of = [&](const Box& b) { return margin + 30 + b.row * (box_h + gap_y); };
    std::string out = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + num(w) +
                      "\" height=\"" + num(h) + "\" viewBox=\"0 0 " + num(w) + " " + num(h) +
                      "\" font-family=\"sans-serif\" font-size=\"12\">\n";
    out +=
        "<defs><marker id=\"head\" markerWidth=\"8\" markerHeight=\"8\" refX=\"7\" "
        "refY=\"4\" orient=\"auto\"><path d=\"M0,0 L8,4 L0,8 z\" fill=\"#555\"/>"
        "</marker></defs>\n";
    out += "<rect width=\"" + num(w) + "\" height=\"" + num(h) + "\" fill=\"white\"/>\n";
    out +=
        "<text x=\"" + num(margin) + "\" y=\"24\" font-size=\"15\">" + escape(title) + "</text>\n";
    for (const auto& [from, to] : arrows) {
        if (from >= boxes.size() || to >= boxes.size()) {
            throw InputError("an arrow runs to a box the diagram does not have");
        }
        const Box& a = boxes[from];
        const Box& b = boxes[to];
        out += "<line x1=\"" + num(x_of(a) + box_w) + "\" y1=\"" + num(y_of(a) + box_h / 2) +
               "\" x2=\"" + num(x_of(b) - 2) + "\" y2=\"" + num(y_of(b) + box_h / 2) +
               "\" stroke=\"#555\" marker-end=\"url(#head)\"/>\n";
    }
    for (const Box& b : boxes) {
        out += "<rect x=\"" + num(x_of(b)) + "\" y=\"" + num(y_of(b)) + "\" width=\"" + num(box_w) +
               "\" height=\"" + num(box_h) + "\" rx=\"6\" fill=\"" + escape(b.colour) +
               "\" fill-opacity=\"0.15\" stroke=\"" + escape(b.colour) + "\"/>\n";
        out += "<text x=\"" + num(x_of(b) + 8) + "\" y=\"" + num(y_of(b) + 18) +
               "\" font-weight=\"bold\">" + escape(b.name) + "</text>\n";
        out += "<text x=\"" + num(x_of(b) + 8) + "\" y=\"" + num(y_of(b) + 34) +
               "\" font-size=\"10\">" + escape(b.note) + "</text>\n";
    }
    return out + "</svg>\n";
}

}  // namespace bw::svg
