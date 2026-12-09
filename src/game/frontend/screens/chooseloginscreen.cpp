#include "game/net/link/network_link_runtime.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned NFS_THISCALL SelectionOrNone_78b380(void* self);;
using SelectionOrNone_78b380Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::stl {
}  // namespace nfs::stl



// ChooseLoginScreen, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0056E300 -- thiscall, one stack argument, `ret 4`.
using SetScreenModeFn = void NFS_THISCALL(void* self, int mode);
// 0x00794790 -- cdecl, no arguments, bare `ret`, answer in eax.
using OnlineSessionFn = void*();
// 0x0078B350 and 0x0078B380 -- thiscall, no stack arguments, bare `ret`. The
// first answers in al, the second in eax.
using SessionOpenFn = unsigned char NFS_THISCALL(void* session);
using SessionStateFn = unsigned NFS_THISCALL (void* session);

}  // namespace

// 0x005128B0 -- choose which front-end screen file the login flow should push
// next. thiscall, no stack arguments, bare `ret`, answer in eax.
//
// The answer is a pointer read out of the table of screen names at 0x008F325C:
// 0x008F3288 is "UI_PC_LAN_ServerSelect.fng", 0x008F3284 "MainMenu.fng",
// 0x008F327C "OL_UseExisting.fng", 0x008F3268 "OL_Create_Account.fng",
// 0x008F3264 "OL_SelectPersona.fng" and 0x008F325C "OLEALogin.fng". They are
// read at their addresses, not spelled out again, because a literal of ours
// would live somewhere else and the caller compares pointers.
//
// Bit 6 of the word at +0x12C of the application object 0x0091CF90 selects the
// LAN path, which reports and puts the screen stack into mode 0 on the object
// at +0x134 of that same application -- reloaded from the global rather than
// carried in a register, because the report between them can move it.
//
// Otherwise the online session decides. A session that is not open sends the
// player back to the main menu. An open one answers a state: 1 is the login
// screen; 2 asks the caller's own kind at +0x04, where 1 means an existing
// account, 0 means creating one and anything else falls back to the login
// screen; 3 also creates; 5 and 6 both pick the persona screen and clear the
// byte at +0x0D on the way; anything else is the main menu.
const char* NFS_THISCALL ChooseLoginScreen_5128b0(void* self) {
    void* const application = NFS_OBJ(bss_0091CF90, .field_00);
    if (((At<unsigned>(application, 0x12c) >> 6) & 1u) != 0) {
        ::nfs::net::NetworkLinkRuntime::StopLobbyServices();
        ::nfs::CodeAt<SetScreenModeFn>(0x0056e300u)(
            static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134, 0);
        return Global<const char*>(NFS_AT(data_008F3288));
    }

    void* const session = ::nfs::Named<OnlineSessionFn>(&::nfs::net::OnceObject_794790)();
    if (::nfs::CodeAt<SessionOpenFn>(0x0078b350u)(session) != 1)
        return Global<const char*>(NFS_AT(data_008F3284));

    const int state = ::nfs::Named<::nfs::net::SelectionOrNone_78b380Fn>(&::nfs::net::SelectionOrNone_78b380)(session);
    if (state == 1) return Global<const char*>(NFS_AT(data_008F325C));
    if (state == 2) {
        const int kind = At<int>(self, 0x04);
        if (kind == 1) return Global<const char*>(NFS_AT(data_008F327C));
        if (kind != 0) return Global<const char*>(NFS_AT(data_008F325C));
        return Global<const char*>(NFS_AT(data_008F3268));
    }
    if (state == 3) return Global<const char*>(NFS_AT(data_008F3268));
    if (state == 5 || state == 6) {
        At<unsigned char>(self, 0x0d) = 0;
        return Global<const char*>(NFS_AT(data_008F3264));
    }
    return Global<const char*>(NFS_AT(data_008F3284));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005128b0, nfs::frontend::ChooseLoginScreen_5128b0);
NFS_DIAGNOSTIC_CODE(0x005128b0, nfs::frontend::ChooseLoginScreen_5128b0);
