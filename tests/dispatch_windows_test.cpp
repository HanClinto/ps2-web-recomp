#include "ps2/generated.hpp"
#include "ps2/system.hpp"

#include <cstdio>

namespace {

bool check(bool result, const char *description) {
    if (!result) std::fprintf(stderr, "%s\n", description);
    return result;
}

void run(ps2::Cpu &cpu, std::uint32_t entry, std::uint32_t) {
    cpu.pc = entry;
}

}

int main() {
    constexpr std::uint32_t window = 0x10000, relocatable = 0x20000;
    constexpr std::uint32_t first = 0x24020001, second = 0x24030002;
    const std::uint32_t fixed_checks[]{0, first, 4, second};
    const std::uint32_t relocatable_checks[]{0x40, first};
    const std::uint16_t entries[]{1, 0};
    const ps2::UnitInfo fixed_units[]{{0, 8, run, entries}};
    const ps2::UnitInfo relocatable_units[]{{0x40, 8, run, entries}};
    const ps2::ModuleInfo modules[]{
        {"window", window, 8, fixed_checks, 2, fixed_units, 1},
        {"relocatable", 0, 0x50, relocatable_checks, 1, relocatable_units, 1},
    };

    ps2::register_modules(modules, 1);
    ps2::st32(window, 0);
    ps2::st32(window + 4, second);
    if (!check(!ps2::has_code(window) && !ps2::has_code(window), "A mismatching window must not dispatch")) return 1;
    ps2::st32(window, first);
    ps2::st32(window + 4, 0);
    if (!check(!ps2::has_code(window), "Restoring one word must not bypass the remaining checks")) return 1;
    ps2::st32(window + 4, second);
    if (!check(ps2::has_code(window) && !ps2::has_code(window + 4), "A restored window must serve only its compiled entries")) return 1;
    ps2::Cpu cpu{};
    cpu.pc = window;
    ps2::dispatch(cpu, 0, 0);
    if (!check(cpu.pc == 1, "The restored window must run its compiled entry")) return 1;

    ps2::register_modules(modules, 2);
    ps2::st32(relocatable, 0x32524E53u);
    ps2::st32(relocatable + 0x2C, 0x50);
    ps2::st32(relocatable + 0x40, first);
    return check(ps2::has_code(relocatable + 0x40), "Mixed tables must still find relocated modules by header") ? 0 : 1;
}
