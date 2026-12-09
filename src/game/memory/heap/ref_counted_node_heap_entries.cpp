#include "game/memory/heap/ref_counted_node_heap.h"
#include "core/hook.h"

namespace nfs::memory {
#define REF_HEAP_ENTRY(Name, Arguments, Method) \
    extern "C" __attribute__((noipa, force_align_arg_pointer)) void Name##Incoming(volatile Arguments* arguments) { \
        RefCountedNodeHeap::Method(arguments); \
    } \
    __attribute__((naked, noipa)) void Name() { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t" \
                     ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
                     "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
                     :: "i"(&Name##Incoming) : "memory"); \
    }
REF_HEAP_ENTRY(RefHeapSwapEntry, RefHeapSwapArguments, SwapIncoming)
REF_HEAP_ENTRY(RefHeapMedianEntry, RefHeapMedianArguments, OrderMedianIncoming)
REF_HEAP_ENTRY(RefHeapRestoreEntry, RefHeapRestoreArguments, RestoreIncoming)
REF_HEAP_ENTRY(RefHeapExtractEntry, RefHeapExtractArguments, ExtractToIncoming)
REF_HEAP_ENTRY(RefHeapLiftEntry, RefHeapLiftArguments, LiftIncoming)
REF_HEAP_ENTRY(RefHeapBuildEntry, RefHeapRangeArguments, BuildIncoming)
REF_HEAP_ENTRY(RefHeapPopEntry, RefHeapPopArguments, PopIncoming)
REF_HEAP_ENTRY(RefHeapSortEntry, RefHeapRangeArguments, SortIncoming)
#undef REF_HEAP_ENTRY
}  // namespace nfs::memory

NFS_BIND_CODE(0x005d1a30, nfs::memory::RefHeapSwapEntry);
NFS_DIAGNOSTIC_CODE(0x005d1a30, nfs::memory::RefHeapSwapEntry);
NFS_BIND_CODE(0x005d3860, nfs::memory::RefHeapSwapEntry);
NFS_DIAGNOSTIC_CODE(0x005d3860, nfs::memory::RefHeapSwapEntry);
NFS_BIND_CODE(0x005d39b0, nfs::memory::RefHeapMedianEntry);
NFS_DIAGNOSTIC_CODE(0x005d39b0, nfs::memory::RefHeapMedianEntry);
NFS_BIND_CODE(0x005d1d00, nfs::memory::RefHeapLiftEntry);
NFS_DIAGNOSTIC_CODE(0x005d1d00, nfs::memory::RefHeapLiftEntry);
NFS_BIND_CODE(0x005d3a40, nfs::memory::RefHeapRestoreEntry);
NFS_DIAGNOSTIC_CODE(0x005d3a40, nfs::memory::RefHeapRestoreEntry);
NFS_BIND_CODE(0x005d3b70, nfs::memory::RefHeapExtractEntry);
NFS_DIAGNOSTIC_CODE(0x005d3b70, nfs::memory::RefHeapExtractEntry);
NFS_BIND_CODE(0x005d5080, nfs::memory::RefHeapBuildEntry);
NFS_DIAGNOSTIC_CODE(0x005d5080, nfs::memory::RefHeapBuildEntry);
NFS_BIND_CODE(0x005d5180, nfs::memory::RefHeapPopEntry);
NFS_DIAGNOSTIC_CODE(0x005d5180, nfs::memory::RefHeapPopEntry);
NFS_BIND_CODE(0x005d5e90, nfs::memory::RefHeapSortEntry);
NFS_DIAGNOSTIC_CODE(0x005d5e90, nfs::memory::RefHeapSortEntry);
