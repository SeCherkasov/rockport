#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) CpuIdRegisters {
    unsigned eax, ebx, ecx, edx;
};
static_assert(sizeof(CpuIdRegisters) == 16 && offsetof(CpuIdRegisters, edx) == 12);

// CPUID transport and the flag-register probes required by the older libraries.
class CpuId final {
public:
    static CpuIdRegisters Query(unsigned leaf, unsigned subleaf);
    // Leaves ID toggled; the full reply includes the changed mask and AL boolean.
    static unsigned ProbeLeavingIdToggled();
    static unsigned ProbeRestoringFlags();
    static unsigned ProbeSavedRegisters();
    static int HasCyrixFlags();
    // This native entry reads its subleaf from incoming ECX.
    static void ReadRegisterOrder(CpuIdRegisters* record, unsigned leaf);
};

class ProcessorFeatures final {
public:
    static int Initialize();
private:
    struct Identity { unsigned signature; unsigned features; unsigned vendor[3]; };
    static Identity ReadIdentity();
    static bool IsAmdFamily15(const Identity& identity);
};
} // namespace nfs::runtime
