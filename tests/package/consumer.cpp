// Works a fish pass through the installed headers and library alone, checking the answers, so a
// package that installs but cannot be used fails CI: a fish found and its burst worked out, the
// flow through a slot, and the power the pool below it takes in.
#include <cmath>
#include <cstdio>
#include <string>

#include "bafflewright/hydraulics.hpp"
#include "bafflewright/species.hpp"
#include "bafflewright/swim.hpp"
#include "bafflewright/units.hpp"
#include "bafflewright/version.hpp"

namespace {

int failures = 0;

void expect(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++failures;
    }
}

}  // namespace

int main() {
    const auto& salmon = bw::species::find("salmon");
    expect(salmon.leaps, "a salmon leaps");
    double burst = bw::swim::burst_speed(salmon, 10);
    expect(std::abs(burst - 5.72) < 0.01, "a salmon bursts at 5.72 m/s in water at 10 C");

    double flow = bw::hydraulics::slot_flow(0.3, 1.0, 0.15);
    expect(std::abs(flow - 0.386) < 0.001, "a 0.3 m slot passes 0.386 m3/s");
    double power = bw::hydraulics::dissipation(flow, 0.15, 2.6 * 2.1 * 1.0);
    expect(power < salmon.dissipation, "the pool is calm enough for a salmon");
    expect(bw::units::parse("250 l/s", bw::units::Kind::flow) == 0.25, "250 l/s is 0.25 m3/s");

    std::printf("bafflewright %s: burst %.2f m/s, slot %.3f m3/s, pool %.0f W/m3\n", bw::version,
                burst, flow, power);
    return failures == 0 ? 0 : 1;
}
