#include "game/car/physics/collision_geometry.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
// The native dispatch forwards three raw pointers and the complete EAX.
// Consumers interpret AL; no bool canonicalization belongs at this boundary.
using IntersectionHandler = unsigned(void*, void*, void*);
}

void DynamicsCollisionGeometry::ClearIntersectionRecord() {
    unk_8c = 0;
    unk_7c = 0;
    unk_ac = 0xc7c35000u;
    unk_9e = 0;
}

unsigned DynamicsCollisionGeometry::QueryIncoming(
    DynamicsCollisionGeometry* heldFirst, DynamicsCollisionGeometry* heldRecord,
    volatile unsigned* incoming) {
    heldRecord->ClearIntersectionRecord();

    // The first pointer is held before clearing; its kind is read afterwards.
    const unsigned row = heldFirst->shape;
    // Native S+8 is read only after the first kind. It may alias the record.
    auto* const second = reinterpret_cast<DynamicsCollisionGeometry*>(incoming[1]);
    const unsigned column = second->shape;
    const unsigned slot = row * 3u + column;
    auto* const table = reinterpret_cast<IntersectionHandler* const volatile*>(
        NFS_AT(rdata_00895408));
    IntersectionHandler* const handler = table[slot];
    if (handler == nullptr) {
        // XOR AL,AL leaves the upper bytes of the held output pointer in EAX.
        return reinterpret_cast<unsigned>(heldRecord) & 0xffffff00u;
    }
    return handler(heldFirst, second, heldRecord);
}

struct DynamicsCollisionQueryEntries {
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned Run(DynamicsCollisionGeometry* first,
                        DynamicsCollisionGeometry* record,
                        volatile unsigned* incoming) {
        return DynamicsCollisionGeometry::QueryIncoming(first, record, incoming);
    }
};

// Capture the native held pointers before any record write. Only the second
// pointer remains borrowed from the original cdecl packet for its late read.
__attribute__((naked))
unsigned char DynamicsCollisionGeometry::FindIntersection(void*, void*, void*) {
    asm volatile(
        "movl 12(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%edx\n\t"
        "leal 4(%%esp), %%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "ret"
        : : [run] "i"(&DynamicsCollisionQueryEntries::Run) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048c100, nfs::car::DynamicsCollisionGeometry::FindIntersection);
NFS_DIAGNOSTIC_CODE(0x0048c100, nfs::car::DynamicsCollisionGeometry::FindIntersection);
