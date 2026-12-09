#include "game/containers/record_range32.h"
#include "core/hook.h"

namespace nfs::containers {
#define NFS_RECORD_HEAP_FRONT(operation) \
    asm volatile( \
        ".cfi_def_cfa %%esp, 4\n\t" \
        "leal 4(%%esp), %%eax\n\t" \
        "pushl %%eax\n\t" \
        ".cfi_adjust_cfa_offset 4\n\t" \
        "call %c[target]\n\t" \
        "addl $4, %%esp\n\t" \
        ".cfi_adjust_cfa_offset -4\n\t" \
        "ret\n\t" \
        : : [target] "i"(&RecordRange32::operation) \
        : "eax", "ecx", "edx", "memory")

__attribute__((naked, noipa))
void RecordRange32Entries::SiftUp([[maybe_unused]] void* first,
    [[maybe_unused]] int hole, [[maybe_unused]] int top,
    [[maybe_unused]] RawRecord32 value) {
    NFS_RECORD_HEAP_FRONT(SiftUpIncoming);
}
__attribute__((naked, noipa))
void RecordRange32Entries::AdjustHeap([[maybe_unused]] void* first,
    [[maybe_unused]] int hole, [[maybe_unused]] int limit,
    [[maybe_unused]] RawRecord32 value) {
    NFS_RECORD_HEAP_FRONT(AdjustHeapIncoming);
}
__attribute__((naked, noipa))
void RecordRange32Entries::MakeHeap([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    NFS_RECORD_HEAP_FRONT(MakeHeapIncoming);
}
#undef NFS_RECORD_HEAP_FRONT
}  // namespace nfs::containers

NFS_BIND_CODE(0x0041e8b0, nfs::containers::RecordRange32Entries::SiftUp);
NFS_DIAGNOSTIC_CODE(0x0041e8b0, nfs::containers::RecordRange32Entries::SiftUp);
NFS_BIND_CODE(0x004260d0, nfs::containers::RecordRange32Entries::AdjustHeap);
NFS_DIAGNOSTIC_CODE(0x004260d0, nfs::containers::RecordRange32Entries::AdjustHeap);
NFS_BIND_CODE(0x0042dfc0, nfs::containers::RecordRange32Entries::MakeHeap);
NFS_DIAGNOSTIC_CODE(0x0042dfc0, nfs::containers::RecordRange32Entries::MakeHeap);
NFS_BIND_CODE(0x0042e090, nfs::containers::RecordRange32::PopHeap);
NFS_DIAGNOSTIC_CODE(0x0042e090, nfs::containers::RecordRange32::PopHeap);
NFS_BIND_CODE(0x00432ce0, nfs::containers::RecordRange32::SortHeap);
NFS_DIAGNOSTIC_CODE(0x00432ce0, nfs::containers::RecordRange32::SortHeap);
