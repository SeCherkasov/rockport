#include "game/file/archives/stream_pack_entry_residency.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/archives/stream_pack_loader_state.h"

namespace nfs::render {
// 0x00501050, 71 bytes. Find the loaded pack by name (0x00500B00,
// thiscall, `ret 0x4`); for each of its entries (records of 0x18 bytes
// from +0x24, count at +0x28) that has +0x14 set, mark +0x12 with 1 and
// unload it (0x00500F40, thiscall, `ret 0x8`: the entry's first word,
// then the pack). thiscall, `ret 0x4`.
void NFS_THISCALL UnloadAll_501050(void* self, const char* name) {
    ::nfs::file::StreamPackEntryResidency::ReleasePackEntries(self, name);
}

// 0x005033C0: native callers may retain EAX after unloading entries
// (0x00510A9A overwrites AL only). The typed archive API returns void.
__attribute__((naked, noipa)) unsigned ReleaseTexturePackEntriesNative(const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "movl 8(%%ebp),%%edx\n\tpushl %%edx\n\t"
        "movl $%c[manager],%%ecx\n\tmovl $%c[entry],%%eax\n\tcall *%%eax\n\t"
        "leave\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [manager] "i"(file::StreamPackLoaderState::TextureAddressOperand()),
            [entry] "i"(&UnloadAll_501050)
        : "eax", "ecx", "edx", "cc", "memory");
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00501050, nfs::render::UnloadAll_501050);
NFS_DIAGNOSTIC_CODE(0x00501050, nfs::render::UnloadAll_501050);
NFS_BIND_CODE(0x005033c0, nfs::render::ReleaseTexturePackEntriesNative);
NFS_DIAGNOSTIC_CODE(0x005033c0, nfs::render::ReleaseTexturePackEntriesNative);
