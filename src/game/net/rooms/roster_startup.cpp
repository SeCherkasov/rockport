#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "core/fill.h"
#include "core/hook.h"

namespace nfs::net {
int NFS_THISCALL InsertInBucket_78ffb0(void*, int, void*, void*);
}
namespace nfs::sweep13 {
void NFS_THISCALL RemoveTaggedNode_79c410(void*);
}

namespace nfs::net {
void RosterOwnerPrefix::ClearForOpen(RosterOwnerPrefix* self) {
    sweep13::RemoveTaggedNode_79c410(self);
    FillWords(&self->member_08, 0u, 0x19du);
    *static_cast<volatile unsigned*>(&self->member_08.field_00) = 0xffffffffu;
}

void NFS_THISCALL RosterOwnerPrefix::Listen(RosterOwnerPrefix* self) {
    if (static_cast<volatile LobbyCore*>(LobbyCore::Global())->field_38 == nullptr)
        return;

    // Listening preserves the current roster unless registration fails.
    const int answer = InsertInBucket_78ffb0(
        LobbyCore::Global(), 4, CodeAddress<void*>(0x0079bde0u), self);
    if (answer < 0)
        ClearForOpen(self);
}

int NFS_THISCALL RosterOwnerPrefix::Open(RosterOwnerPrefix* self) {
    if (static_cast<volatile LobbyCore*>(LobbyCore::Global())->field_38 == nullptr)
        return -1;

    ClearForOpen(self);
    // Registration obtains the singleton again after the initial reset.
    const int answer = InsertInBucket_78ffb0(
        LobbyCore::Global(), 4, CodeAddress<void*>(0x0079bde0u), self);
    if (answer >= 0)
        return 0;

    ClearForOpen(self);
    return -1;
}
} // namespace nfs::net

NFS_BIND_CODE(0x0079c9c0, nfs::net::RosterOwnerPrefix::Open);
NFS_DIAGNOSTIC_CODE(0x0079c9c0, nfs::net::RosterOwnerPrefix::Open);

NFS_BIND_CODE(0x0079c910, nfs::net::RosterOwnerPrefix::Listen);
NFS_DIAGNOSTIC_CODE(0x0079c910, nfs::net::RosterOwnerPrefix::Listen);
