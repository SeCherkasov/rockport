#include "game/save/requests.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::save {
namespace {
template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}
}

// 0x007F6310 resets the borrowed listener only while finding entries.
void SaveRequestQueue::ResetFindListener() {
    if (Field<unsigned>(this, offsetof(SaveRequestQueue, mode)) == 0x40) {
        void* const heldListener = Field<void*>(
            this, offsetof(SaveRequestQueue, listener));
        void* const table = Field<void*>(heldListener, 0);
        using Reset = void NFS_THISCALL(void*);
        Field<Reset*>(table, 0x24)(heldListener);
    }
}
}  // namespace nfs::save

namespace nfs::frontend {
void NFS_THISCALL Reset_7f6310(void* self) {
    static_cast<save::SaveRequestQueue*>(self)->ResetFindListener();
}
void NFS_THISCALL ClearState_7f6322(void* self) {
    static_cast<save::SaveRequestQueue*>(self)->ClearOperationFlags();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007f6310, nfs::frontend::Reset_7f6310);
NFS_DIAGNOSTIC_CODE(0x007f6310, nfs::frontend::Reset_7f6310);
NFS_BIND_CODE(0x007f6322, nfs::frontend::ClearState_7f6322);
NFS_DIAGNOSTIC_CODE(0x007f6322, nfs::frontend::ClearState_7f6322);
