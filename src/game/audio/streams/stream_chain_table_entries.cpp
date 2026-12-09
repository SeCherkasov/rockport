#include "game/audio/streams/stream_chain_table.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void StreamChainTable::ReleaseSlot(int, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReleaseSlotIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00821537, nfs::audio::StreamChainTable::Open);
NFS_DIAGNOSTIC_CODE(0x00821537, nfs::audio::StreamChainTable::Open);
NFS_BIND_CODE(0x008215a1, nfs::audio::StreamChainTable::Release);
NFS_DIAGNOSTIC_CODE(0x008215a1, nfs::audio::StreamChainTable::Release);
NFS_BIND_CODE(0x0082102a, nfs::audio::StreamChainTable::ReleaseSlot);
NFS_DIAGNOSTIC_CODE(0x0082102a, nfs::audio::StreamChainTable::ReleaseSlot);
NFS_BIND_CODE(0x0082175f, nfs::audio::StreamChainTable::Unlink);
NFS_DIAGNOSTIC_CODE(0x0082175f, nfs::audio::StreamChainTable::Unlink);
