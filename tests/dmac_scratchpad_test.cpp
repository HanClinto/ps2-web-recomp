#include "dmac.hpp"
#include "hw.hpp"
#include "ps2/memory.hpp"

#include <array>
#include <cstdio>

namespace {

using Quadword = std::array<std::uint32_t, 4>;

void store(std::uint32_t address, const Quadword &words) {
    for (auto word : words) {
        ps2::st32(address, word);
        address += 4;
    }
}

bool matches(std::uint32_t address, const Quadword &words) {
    for (auto word : words) {
        if (ps2::ld32(address) != word) return false;
        address += 4;
    }
    return true;
}

bool test_chain(bool tte) {
    constexpr std::uint32_t channel = 0x1000D400;
    constexpr std::uint32_t tags = 0x1000, data = 0x2000;
    constexpr auto spr = ps2::kScratchpadBase;
    constexpr Quadword ref{0x30000001, data, 0x11223344, 0x55667788};
    constexpr Quadword end{0x70000000, 0, 0x99AABBCC, 0xDDEEFF00};
    constexpr Quadword payload{1, 2, 3, 4};
    constexpr Quadword untouched{};

    ps2::hw::reset();
    store(tags, ref);
    store(tags + 16, end);
    store(data, payload);
    store(spr + 0x3FF0, untouched);
    store(spr, untouched);
    store(spr + 16, untouched);
    ps2::dmac::write(channel + 0x30, tags);
    ps2::dmac::write(channel + 0x80, 0x3FF0);
    ps2::dmac::write(channel, tte ? 0x144 : 0x104);

    return matches(spr + 0x3FF0, tte ? ref : payload)
        && matches(spr, tte ? payload : untouched)
        && matches(spr + 16, tte ? end : untouched)
        && ps2::dmac::read(channel + 0x80) == (tte ? 32u : 0u);
}

}

int main() {
    if (!test_chain(false)) {
        std::fputs("toSPR with TTE clear must copy payload only\n", stderr);
        return 1;
    }
    if (!test_chain(true)) {
        std::fputs("toSPR with TTE set must copy full tags before payload, including an empty END tag\n", stderr);
        return 1;
    }
    return 0;
}
