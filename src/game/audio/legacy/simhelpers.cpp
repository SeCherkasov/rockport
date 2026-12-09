#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Bodies of zSim.obj that have no file of their own yet.

namespace nfs::audio {
namespace {
// 0x0083196B (Csis::FunctionHandle::Set in the reference map): thiscall,
// `ret 0x4`.
unsigned SetHandle(unsigned handle, unsigned name) {
    using SetFn = unsigned NFS_THISCALL(void* self, const void* name);
    return ::nfs::audio::MessageBankDirectoryLookup::FindFunctionLocked(
        reinterpret_cast<void*>(handle), reinterpret_cast<const void*>(name));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x006FDFF0, 71 bytes. cdecl, bare `ret`. The handles at 0x00914864,
// 0x00914A54, 0x00914834 and 0x009148C4 are set, in that order, to the
// names at 0x008F0360, 0x008F0368, 0x008F0370 and 0x008F0378; the answer
// is the four answers or'ed together.
unsigned Bind_6fdff0() {
    unsigned result = SetHandle(NFS_AT(bss_00914864), NFS_AT(data_008F0360));
    result |= SetHandle(NFS_AT(bss_00914A54), NFS_AT(data_008F0368));
    result |= SetHandle(NFS_AT(bss_00914834), NFS_AT(data_008F0370));
    return SetHandle(NFS_AT(bss_009148C4), NFS_AT(data_008F0378)) | result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006fdff0, nfs::audio::Bind_6fdff0);
NFS_DIAGNOSTIC_CODE(0x006fdff0, nfs::audio::Bind_6fdff0);
