#include "game/render/lighting/sun_resources.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math { void NormaliseThree(float* result, const float* source); }

namespace nfs::render {

constinit float SunResources::position_[3]{};

// Only the selection prefix and the table stride are established here.
struct __attribute__((may_alias)) SunRecord {
    volatile unsigned kind;
    volatile unsigned key;
    unsigned char unk_08[0x18];
    volatile unsigned position[3];
    unsigned char unk_2c[0xe4];
};
static_assert(sizeof(SunRecord) == SunResources::PositionRecordBytes);
static_assert(offsetof(SunRecord, key) == 4);
static_assert(offsetof(SunRecord, position) == 0x20);

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

}  // namespace

void SunResources::SetPositionWord(unsigned index, unsigned bits) {
    Global<unsigned>(reinterpret_cast<unsigned>(Position()) + index * 4u) = bits;
}

void SunResources::ClearPosition() {
    SetPositionWord(0, 0);
    SetPositionWord(1, 0);
    SetPositionWord(2, 0);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long SunResources::PrepareCurrentSelection(
        unsigned key, unsigned incomingReply) {
    static_cast<SunRecord* volatile&>(CurrentRecordSlot()) = nullptr;
    SunRecord* found = nullptr;
    unsigned reply = incomingReply;
    if (key != 0u) {
        int remaining = Global<int>(NFS_AT(bss_00916050));
        if (remaining > 0) {
            unsigned cursor = Global<unsigned>(NFS_AT(bss_0091604C));
            do {
                auto* const record = reinterpret_cast<SunRecord*>(cursor);
                if (record->key == key) {
                    found = record;
                    static_cast<SunRecord* volatile&>(CurrentRecordSlot()) = record;
                }
                cursor += PositionRecordBytes;
                --remaining;
            } while (remaining != 0);
            reply = cursor;
        }
    }
    if (found == nullptr) {
        ClearPosition();
        return reply;
    }
    if (found->kind == 2u) {
        reply = found->position[0];
        SetPositionWord(0, reply);
        const unsigned y = found->position[1];
        SetPositionWord(1, y);
        reply = found->position[2];
        SetPositionWord(2, reply);
    } else {
        static_cast<SunRecord* volatile&>(CurrentRecordSlot()) = nullptr;
        ClearPosition();
    }
    // Low word is the exact pre-provider EAX; high word requests the call.
    return (1ull << 32) | reply;
}

unsigned SunResources::SelectCurrent(unsigned) {
    asm volatile(
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "mov 8(%%esp),%%esi\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "test %%edx,%%edx\n\t"
        "jz 1f\n\t"
        // The accepted void provider uses the original two-word packet.
        // Its physical EAX flows through without inventing a semantic return.
        "push %[position]\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %[direction]\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[normalise]\n\t"
        "add $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "movl $0,%[directionState]\n\t"
        "1:\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "ret\n\t"
        : : [prepare] "i"(&SunResources::PrepareCurrentSelection),
            [position] "i"(position_),
            [direction] "i"(NFS_AT(data_008F2404)),
            [normalise] "i"(&nfs::math::NormaliseThree),
            [directionState] "m"(*reinterpret_cast<volatile unsigned*>(NFS_AT(data_008F2410)))
        : "memory");
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004FD370, nfs::render::SunResources::SelectCurrent);
NFS_DIAGNOSTIC_CODE(0x004FD370, nfs::render::SunResources::SelectCurrent);
