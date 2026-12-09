#include "game/frontend/career/career_counters.h"

#include "core/hook.h"

namespace nfs::frontend {
namespace {
volatile unsigned& Word(void* base, unsigned offset) {
    typedef unsigned Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}

// Cases 0..8 hold both output pointers before the first output store.
__attribute__((always_inline)) inline void ReadMultiplied(
        CareerCounters* owner, const volatile unsigned* arguments,
        unsigned offset, unsigned multiplier) {
    const unsigned count = Word(owner, offset);
    void* const countOutput = reinterpret_cast<void*>(arguments[1]);
    void* const worthOutput = reinterpret_cast<void*>(arguments[2]);
    Word(countOutput, 0) = count;
    Word(worthOutput, 0) = count * multiplier;
}

__attribute__((used, noinline)) void NFS_THISCALL ReadBorrowed(
        CareerCounters* owner, const volatile unsigned* arguments) {
    const unsigned which = arguments[0];
    switch (which) {
    case 0: ReadMultiplied(owner, arguments, 0xb5c, 0x7d0); return;
    case 1: ReadMultiplied(owner, arguments, 0xbc8, 0x1c2); return;
    case 2: ReadMultiplied(owner, arguments, 0xbc4, 0xfa); return;
    case 3: ReadMultiplied(owner, arguments, 0xb50, 0x1388); return;
    case 4: ReadMultiplied(owner, arguments, 0xb4c, 0xfa); return;
    case 5: ReadMultiplied(owner, arguments, 0xbb4, 0x1f4); return;
    case 6: ReadMultiplied(owner, arguments, 0xbbc, 0xfa); return;
    case 7: ReadMultiplied(owner, arguments, 0xbc0, 0xe1); return;
    case 8: ReadMultiplied(owner, arguments, 0xbb8, 0x1f4); return;
    case 9: {
        const unsigned count = Word(owner, 0xbd0);
        void* const countOutput = reinterpret_cast<void*>(arguments[1]);
        Word(countOutput, 0) = count;
        // Unlike the multiplied cases, both reads follow the count store.
        const unsigned worth = Word(owner, 0xbcc);
        void* const worthOutput = reinterpret_cast<void*>(arguments[2]);
        Word(worthOutput, 0) = worth;
        return;
    }
    default: return;
    }
}
}  // namespace

// Borrow the incoming words before adding a helper frame. In particular,
// countOutput may address the still-pending worthOutput argument cell.
__attribute__((naked, noinline)) void NFS_THISCALL CareerCounters::Read(
        unsigned, int*, int*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $12"
                 :: "i"(&ReadBorrowed) : "memory");
}

__attribute__((naked, noinline)) void NFS_THISCALL ReadCareerCounterEntry(
        CareerCounters*, unsigned, int*, int*) {
#if defined(_WIN32)
    asm volatile("jmp __ZN3nfs8frontend14CareerCounters4ReadEjPiS2_");
#else
    asm volatile("jmp _ZN3nfs8frontend14CareerCounters4ReadEjPiS2_");
#endif
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a3f10, nfs::frontend::ReadCareerCounterEntry);
NFS_DIAGNOSTIC_CODE(0x005a3f10, nfs::frontend::ReadCareerCounterEntry);
