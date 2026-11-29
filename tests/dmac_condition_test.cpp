#include "dmac.hpp"
#include "hw.hpp"

#include <cstdio>
#include <cstdlib>

namespace {

void check(bool condition, const char *message) {
    if (condition) return;
    std::fprintf(stderr, "FAIL: %s\n", message);
    std::exit(1);
}

}

int main() {
    ps2::hw::reset();

    check(ps2::dmac::condition(), "no selected channels are complete");

    ps2::dmac::write(0x1000E020u, (1u << 0) | (1u << 2));
    check(!ps2::dmac::condition(), "selected channels start incomplete");

    ps2::hw::dmac_raise(0);
    check(!ps2::dmac::condition(), "one of two selected channels is incomplete");

    ps2::hw::dmac_raise(2);
    check(ps2::dmac::condition(), "all selected channels are complete");

    ps2::hw::dmac_ack(0);
    check(!ps2::dmac::condition(), "acknowledging a selected channel clears the condition");

    ps2::dmac::write(0x1000E020u, 1u << 2);
    check(ps2::dmac::condition(), "unselected incomplete channels do not affect the condition");

    return 0;
}
