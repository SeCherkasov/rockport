#include "game/audio/streams/stream_callback_registry.h"
#include "core/hook.h"

namespace nfs::audio {
#define NFS_CALLBACK_INCOMING(body) \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %c[target]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
        : : [target] "i"(&body) : "memory")
__attribute__((naked, noipa)) unsigned StreamCallbackRegistry::StorageBytes(int) {
    NFS_CALLBACK_INCOMING(StorageBytesIncoming);
}
__attribute__((naked, noipa)) int StreamCallbackRegistry::Register(void*, void*, int, void*, int) {
    NFS_CALLBACK_INCOMING(RegisterIncoming);
}
__attribute__((naked, noipa)) int StreamCallbackRegistry::Drop(int) {
    NFS_CALLBACK_INCOMING(DropIncoming);
}
__attribute__((naked, noipa)) int StreamCallbackRegistry::Take(int, int, int*, int*) {
    NFS_CALLBACK_INCOMING(TakeIncoming);
}
#undef NFS_CALLBACK_INCOMING
}  // namespace nfs::audio
NFS_BIND_CODE(0x0081dafd, nfs::audio::StreamCallbackRegistry::StorageBytes);
NFS_DIAGNOSTIC_CODE(0x0081dafd, nfs::audio::StreamCallbackRegistry::StorageBytes);
NFS_BIND_CODE(0x0081db11, nfs::audio::StreamCallbackRegistry::Register);
NFS_DIAGNOSTIC_CODE(0x0081db11, nfs::audio::StreamCallbackRegistry::Register);
NFS_BIND_CODE(0x0081deee, nfs::audio::StreamCallbackRegistry::Append);
NFS_DIAGNOSTIC_CODE(0x0081deee, nfs::audio::StreamCallbackRegistry::Append);
NFS_BIND_CODE(0x0081dfe1, nfs::audio::StreamCallbackRegistry::Headroom);
NFS_DIAGNOSTIC_CODE(0x0081dfe1, nfs::audio::StreamCallbackRegistry::Headroom);
NFS_BIND_CODE(0x0081e022, nfs::audio::StreamCallbackRegistry::Total);
NFS_DIAGNOSTIC_CODE(0x0081e022, nfs::audio::StreamCallbackRegistry::Total);
NFS_BIND_CODE(0x0081e063, nfs::audio::StreamCallbackRegistry::Drop);
NFS_DIAGNOSTIC_CODE(0x0081e063, nfs::audio::StreamCallbackRegistry::Drop);
NFS_BIND_CODE(0x0081e092, nfs::audio::StreamCallbackRegistry::Take);
NFS_DIAGNOSTIC_CODE(0x0081e092, nfs::audio::StreamCallbackRegistry::Take);
NFS_BIND_CODE(0x0081e1e8, nfs::audio::StreamCallbackRegistry::Refund);
NFS_DIAGNOSTIC_CODE(0x0081e1e8, nfs::audio::StreamCallbackRegistry::Refund);
NFS_BIND_CODE(0x0081e228, nfs::audio::StreamCallbackRegistry::DispatchPending);
NFS_DIAGNOSTIC_CODE(0x0081e228, nfs::audio::StreamCallbackRegistry::DispatchPending);
NFS_BIND_CODE(0x0081e274, nfs::audio::StreamCallbackRegistry::Reset);
NFS_DIAGNOSTIC_CODE(0x0081e274, nfs::audio::StreamCallbackRegistry::Reset);
