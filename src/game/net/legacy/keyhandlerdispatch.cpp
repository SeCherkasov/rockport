#include "core/hook.h"
#include "core/original_data/copy.h"
#include "game/net/sessions/session_channel_slots.h"

namespace nfs::net {
namespace {

struct SessionKeyHandlerEntry {
    std::uint32_t key;
    NfsCodePtr handler;
};
static_assert(offsetof(SessionKeyHandlerEntry, handler) == 4);
static_assert(sizeof(SessionKeyHandlerEntry) == 8);

NFS_COPY_CODE(8729056);
NFS_COPY_CODE(8729376);
NFS_COPY_CODE(8729424);
NFS_COPY_CODE(8729728);
NFS_COPY_CODE(8729776);
NFS_COPY_CODE(8729824);
NFS_COPY_CODE(8729872);
NFS_COPY_CODE(8729936);
NFS_COPY_CODE(8730736);
NFS_COPY_CODE(8730784);
NFS_COPY_CODE(8731024);
NFS_COPY_CODE(8732112);
NFS_COPY_CODE(8732320);
NFS_COPY_CODE(8732528);

// The terminating key is tested before the corresponding callback is read.
const SessionKeyHandlerEntry kSessionKeyHandlers[] = {
    {0x2b736573u, &nfs_code_8730736},
    {0x2b6d676du, &nfs_code_8729776},
    {0x2b6d7367u, &nfs_code_8729872},
    {0x2b77686fu, &nfs_code_8732528},
    {0x2b726f6du, reinterpret_cast<NfsCodePtr>(&::nfs::net::SessionChannelSlots::ApplyRoomDirectory)},
    {0x2b706f70u, &nfs_code_8729936},
    {0x2b757372u, reinterpret_cast<NfsCodePtr>(&::nfs::net::SessionChannelSlots::ApplyLobbyMembership)},
    {0x2b757373u, &nfs_code_8732112},
    {0x2b757374u, &nfs_code_8732320},
    {0x2b75736du, reinterpret_cast<NfsCodePtr>(&::nfs::net::SessionChannelSlots::ApplyRoomMembership)},
    {0x2b736e70u, &nfs_code_8730784},
    {0x2b61676du, &nfs_code_8729056},
    {0x2b67616du, &nfs_code_8729424},
    {0x2b737374u, &nfs_code_8731024},
    {0x2b627564u, &nfs_code_8729376},
    {0x2b6d6c67u, &nfs_code_8729824},
    {0x2b6b6f68u, &nfs_code_8729728},
    {0x00000000u, nullptr},
};
static_assert(sizeof(kSessionKeyHandlers) == 0x90);

const SessionKeyHandlerEntry* SessionKeyHandlers() {
    return kSessionKeyHandlers;
}

}  // namespace

// 0x008541A0, 59 bytes. Dispatch by key through the table of eight-byte
// {key, handler} pairs at 0x0090D3E8, ended by a zero key: the handler
// of the matching key gets the first, second and fourth arguments (cdecl,
// three words) and its answer is returned; no match answers 0. The third
// argument is the key. cdecl, ret.
using Handler8541a0Fn = int(int first, int second, int fourth);

int Dispatch_8541a0(int first, int second, unsigned key, int fourth) {
    const auto* entry = SessionKeyHandlers();
    for (;; ++entry) {
        const auto entryKey = entry->key;
        if (entryKey == 0u) return 0;
        if (entryKey == key) {
            return reinterpret_cast<Handler8541a0Fn*>(entry->handler)(first, second, fourth);
        }
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008541a0, nfs::net::Dispatch_8541a0);
NFS_DIAGNOSTIC_CODE(0x008541a0, nfs::net::Dispatch_8541a0);
