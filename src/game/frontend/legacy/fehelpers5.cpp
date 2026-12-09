#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/base_screen.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

void NFS_THISCALL Destroy_52c450(void* self);
}  // namespace nfs::frontend
namespace nfs::net {
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
void* NFS_THISCALL SetCallbacks_790970(void* self, void* callback, void* context);
}  // namespace nfs::sweep13
namespace nfs::sweep52 {
void NFS_THISCALL PickRandom_521c40(void* self);
}  // namespace nfs::sweep52



// Construct, Destroy, Fill, Handle and others, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00534F30, 35 bytes. Slot 15 of 0x89C6A4. On message 0x0C407210 the
// package 0x89DC18 is pushed on the registry at 0x91CADC (0x5257F0,
// thiscall, four words; the other three zero). `this` is never read.
// Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL Notify_534f30(void* /*self*/, void* /*data*/,
                                unsigned message) {
    using PushFn = void NFS_THISCALL(void* self, void* name, void* payload,
                                     int extra, int quiet);
    if (message != 0x0c407210u) {
        return;
    }
    ::nfs::frontend::ScreenPackageStack::PushAs<PushFn>(NFS_OBJ(publishedFrontendController),
                                       reinterpret_cast<void*>(NFS_AT(rdata_0089DC18)),
                                       nullptr, 0, 0);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {using ThisFn_525740 = void NFS_THISCALL(void* self);

}  // namespace

// 0x00535A80, 17 bytes. With the first word equal to 2, tail-jumps into
// 0x00521C40 (thiscall, no stack words) with the third word as the object;
// the second word is never read. Cdecl, `ret`.
void Pick_535a80(unsigned kind, unsigned /*unused*/, void* flow) {
    if (kind == 2u) {
        ::nfs::Named<ThisFn_525740>(&::nfs::sweep52::PickRandom_521c40)(flow);
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00535D20, 167 bytes. Destructor: vtable 0x0089DCB0 goes back in; the
// session singleton (0x00794F80, cdecl) drops every handler 0x00522210
// (0x00793170, thiscall, `ret 0x8`, with 1); the lobby singleton
// (0x0079BAC0, cdecl) gets null callback and context (0x00790970,
// thiscall, `ret 0x8` -- the two zero pushes at 0x00535D5E belong to it,
// not to 0x0079BAC0). A dialog at +0x19C is dismissed (0x0056C6E0, cdecl)
// and cleared; the members at +0xE0 and +0x2C are destroyed (0x0052C450)
// and the base 0x00572360 finishes, all thiscall. Thiscall, bare `ret`;
// FuncInfo 0x008D1930.
using Single535d20Fn = void*();
using Remove535d20Fn = void NFS_THISCALL(void* self, unsigned key,
                                         unsigned every);
using Callbacks535d20Fn = void* NFS_THISCALL(void* self, void* callback,
                                             void* context);
using Dismiss535d20Fn = void(void* owner);
using Plain535d20Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Destroy_535d20(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(at, 0x0) = NFS_AT(rdata_0089DCAC, 0x4);
    void* const sessions = ::nfs::net::LobbyCore::Global();
    ::nfs::CodeAt<Remove535d20Fn>(0x00793170u)(sessions,
                                               CodeAddress(0x00522210u), 1u);
    void* const lobby = ::nfs::Named<Single535d20Fn>(&::nfs::sweep13::GetSingleton_79bac0)();
    ::nfs::Named<Callbacks535d20Fn>(&::nfs::sweep13::SetCallbacks_790970)(lobby, nullptr, nullptr);
    void* const dialog = At<void*>(at, 0x19c);
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        At<void*>(at, 0x19c) = nullptr;
    }
    ::nfs::Named<Plain535d20Fn>(&::nfs::frontend::Destroy_52c450)(at + 0xe0);
    ::nfs::Named<Plain535d20Fn>(&::nfs::frontend::Destroy_52c450)(at + 0x2c);
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00534f30, nfs::frontend::Notify_534f30);
NFS_DIAGNOSTIC_CODE(0x00534f30, nfs::frontend::Notify_534f30);
NFS_BIND_CODE(0x00535a80, nfs::frontend::Pick_535a80);
NFS_DIAGNOSTIC_CODE(0x00535a80, nfs::frontend::Pick_535a80);
NFS_BIND_CODE(0x00535d20, nfs::frontend::Destroy_535d20);
NFS_DIAGNOSTIC_CODE(0x00535d20, nfs::frontend::Destroy_535d20);
NFS_BIND_CODE(0x0054aae0,
            nfs::memory::DeleteOwnedStorage<0x0054aae0,
                &nfs::frontend::Destroy_535d20>);
NFS_DIAGNOSTIC_CODE(0x0054aae0,
            nfs::memory::DeleteOwnedStorage<0x0054aae0,
                &nfs::frontend::Destroy_535d20>);
