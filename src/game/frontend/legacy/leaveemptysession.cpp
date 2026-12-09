#include "core/field.h"
#include "game/net/sessions/sessionrecords.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Reset_79dec0(void* self);
void* NFS_THISCALL SlotAt1c_78bcc0(void* self);
void* NFS_THISCALL SlotAt8_78bbe0(void* self);
}  // namespace nfs::frontend
namespace nfs::net {
void NFS_THISCALL PublishLocked_799fe0(void* self);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



// LeaveEmptySession, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0079CA30 / 0x0079BAC0 -- cdecl, answer singletons of the online layer.
using Singleton_513390Fn = void*();
// 0x0078BBE0 / 0x0078BCC0 -- thiscall, bare `ret`: the first entry of a
// list (+0x8) and LobbyGameSessions::GetMySession (+0x1C).
using Head_513390Fn = void* NFS_THISCALL(void* object);
// 0x00790920 -- session member by index, thiscall `ret 0x4`.
using Member_513390Fn = void* NFS_THISCALL(void* lobby, int index);
// 0x0079DEC0 / 0x00799FE0 -- thiscall, no stack words.
using Step_513390Fn = void NFS_THISCALL(void* lobby);

// 0x00513390, 145 bytes. While the flag 0x0091CA7C is up, the player has
// a session, the first entry of the list is absent or negative and the
// frontend has nothing at +0x13C: unless some member of the session has
// a positive +0x18, drops the flag and runs 0x0079DEC0 and 0x00799FE0 on
// the lobby. Cdecl, bare `ret`.
void LeaveEmptySession_513390() {
    void* const owner = ::nfs::net::RosterOwnerPrefix::Instance();
    int* const first =
        static_cast<int*>(::nfs::Named<Head_513390Fn>(&::nfs::frontend::SlotAt8_78bbe0)(owner));
    void* const lobby = ::nfs::Named<Singleton_513390Fn>(&::nfs::sweep13::GetSingleton_79bac0)();
    void* const session =
        ::nfs::Named<Head_513390Fn>(&::nfs::frontend::SlotAt1c_78bcc0)(lobby);
    if (Global<unsigned char>(NFS_AT(bss_0091CA7C)) == 0 || session == nullptr) {
        return;
    }
    if (first != nullptr && *first >= 0) {
        return;
    }
    if (At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x13cu) != nullptr) {
        return;
    }
    bool busy = false;
    for (int index = 0; index < At<int>(session, 0x24u); ++index) {
        void* const member =
            ::nfs::CodeAt<Member_513390Fn>(0x00790920u)(lobby, index);
        if (member != nullptr && At<int>(member, 0x18u) > 0) {
            busy = true;
        }
    }
    if (busy) {
        return;
    }
    Global<unsigned char>(NFS_AT(bss_0091CA7C)) = 0;
    ::nfs::Named<Step_513390Fn>(&::nfs::frontend::Reset_79dec0)(lobby);
    ::nfs::Named<Step_513390Fn>(&::nfs::net::PublishLocked_799fe0)(lobby);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00513390, nfs::frontend::LeaveEmptySession_513390);
NFS_DIAGNOSTIC_CODE(0x00513390, nfs::frontend::LeaveEmptySession_513390);
