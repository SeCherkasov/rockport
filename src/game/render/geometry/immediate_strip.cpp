#include "game/render/geometry/immediate_strip.h"
#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
constinit ImmediateStrip::TransformStorage ImmediateStrip::transform_{};

namespace {
template<class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
}  // namespace

struct ImmediateStrip::Arguments {
    void* owner;
    unsigned count;
    const void* matrix;
};

void ImmediateStrip::Publish(void* record, void* owner) {
    Global<void*>(NFS_AT(bss_00982AC4)) = record;
    Global<unsigned>(NFS_AT(bss_00982AD0)) = 0;
    Global<unsigned>(NFS_AT(bss_00982AD4)) = 0;
    Global<unsigned>(NFS_AT(bss_00982AD8)) = 0;
    Global<void*>(NFS_AT(bss_00982ACC)) = owner;
}

void ImmediateStrip::CopyTransform(const void* matrix) {
    const auto* source = static_cast<const TransformWord*>(matrix);
    TransformWord* const destination = TransformWords();
    // Native REP MOVSD copies forwards, one word at a time, including overlaps.
    // Volatile words retain that order and prevent a library-copy replacement.
    for (unsigned word = 0; word != 16; ++word)
        destination[word].bits = source[word].bits;
}

void ImmediateStrip::SetIdentity() {
    TransformWord* const destination = TransformWords();
    for (unsigned word = 0; word != 16; ++word)
        destination[word].bits = (word % 5u == 0) ? 0x3f800000u : 0u;
}

unsigned ImmediateStrip::BeginBorrowed(const volatile Arguments* arguments) {
    static_assert(sizeof(Arguments) == 12);
    static_assert(offsetof(Arguments, owner) == 0);
    static_assert(offsetof(Arguments, matrix) == 8);
    auto* const pool = Global<memory::SlotPool*>(NFS_AT(bss_00982AC0));
    void* const record = pool->Allocate();
    // Native 006BEA9C/006BEAA0 read original S+12 then S+4 after Allocate.
    // A callback may alter those cells, so do not snapshot their values earlier.
    const void* const matrix = arguments->matrix;
    void* const owner = arguments->owner;
    Publish(record, owner);
    if (matrix != nullptr) CopyTransform(matrix);
    else SetIdentity();
    // Native XOR EAX,EAX followed by MOV AL,1 defines the full result as one.
    return 1u;
}

unsigned ImmediateStrip::Begin(void*, unsigned, const void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[entry]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [entry] "i"(&BeginBorrowed) : "memory");
}
unsigned ImmediateStrip::BeginRelay(void*, unsigned, const void*) {
    asm volatile("jmp %P[entry]" : : [entry] "i"(&Begin) : "memory");
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bea90, nfs::render::ImmediateStrip::Begin);
NFS_DIAGNOSTIC_CODE(0x006bea90, nfs::render::ImmediateStrip::Begin);
NFS_BIND_CODE(0x006bed50, nfs::render::ImmediateStrip::BeginRelay);
NFS_DIAGNOSTIC_CODE(0x006bed50, nfs::render::ImmediateStrip::BeginRelay);
