#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/net/sessions/onlinesessionprefix.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x00517110 -- which screen the front end opens with.
//
// The one caller is 0x00623F80, which calls it and jumps straight past the
// answer, so the body is void: what it produces is the three words of the
// pending screen request behind 0x0091CAE0 -- the file name at +0x0C, a word
// at +0x10 that is always cleared here, and the flag word at +0x14.
//
// Five questions have to answer yes before the online screen is offered, and
// any one of them saying no takes the whole thing to 0x0079F450 and
// "MainMenu.fng":
//
//   * 0x0078B260 on the session object at 0x009B42A4 -- the availability of
//     the online feature, and its answer is kept because two of the later
//     tests are against it (1 and 3 both send us to the menu);
//   * 0x0078B2F0 on the same object -- the byte at +0x04;
//   * the session at 0x0091CF90 has more than one of whatever +0x19C counts;
//   * 0x0078B010, which our restoration answers 1 to unconditionally;
//   * 0x00736190 on 0x009B0FA0 -- the byte at +0x118, and the test is against
//     1 rather than against zero.
//
// All five of those are ours already and are called by name; the declarations
// below are copied from the definitions word for word, because a convention
// that drifts apart between the two links in silence. The one thing on the
// path that goes back to the game is 0x0079F450, which is reached by address.
//
// On the way to the online screen four bytes of state are cleared (0x0091CA5C,
// 0x0091CA60 and the two flag bytes at 0x0091CA64 and 0x0091CA65) and the word
// at +0x12C of the session is folded: bit 6 already up leaves it as it is --
// the original still writes `or ecx,0x40` there, which changes nothing -- and
// bit 6 down raises bit 3 instead. The flag word of the request is then the
// answer 0x00573020 gives for the signed byte at +0x0C of the session, and the
// name is either the string a global names or "OL_MAIN.FNG", by whether +0x19C
// is two or more.

namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
}  // namespace nfs::net

namespace nfs::frontend {
unsigned BitOfIndex_573020(unsigned index);
}  // namespace nfs::frontend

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

void* Session() { return NFS_OBJ(bss_0091CF90, .field_00); }
FEManager* Request() { return FEManager::Current(); }


}  // namespace

// 0x00517110, 273 bytes, cdecl: the `ret` is bare and the body reads no frame
// slot at all.
void SelectOpeningScreen() {
    auto* const online =
        reinterpret_cast<net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress());
    const int availability = ::nfs::net::Availability_78b260(online);

    const bool offerOnline =
        net::OnlineSessionRuntimePrefix::ReadGateFlag(online) != 0 &&
        At<int>(Session(), 0x19c) > 1 && net::RetailOnlineReady(online) != 0 &&
        availability != 1 && availability != 3 &&
        net::OnlineManager::ReadKindFiveFlag(
            reinterpret_cast<const net::OnlineManager*>(NFS_AT(onlineManagerStorage))) != 1;

    if (!offerOnline) {
        ::nfs::net::NetworkLinkRuntime::StopLobbyServices();
        FEManager* const request = Request();
        request->requestArgument = 0u;
        request->requestPlayers = 0u;
        request->requestedPackage =
            reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54));  // "MainMenu.fng"
        return;
    }

    // One read of the session covers the four clears and the fold; the byte at
    // +0x0C and the count at +0x19C each get a read of their own below, which
    // is how the original spells it (0x00517178, 0x005171B9, 0x005171C9).
    void* const session = Session();
    ::nfs::frontend::ActiveInGameDialogSlot() = nullptr;
    NFS_OBJ(bss_0091CA64) = 0u;
    NFS_OBJ(bss_0091CA5C) = 0u;
    NFS_OBJ(bss_0091CA65, .field_00) = 0u;

    const unsigned flags = At<unsigned>(session, 0x12c);
    At<unsigned>(session, 0x12c) =
        ((flags >> 6) & 1u) != 0u ? flags | 0x40u : flags | 0x08u;

    const unsigned selected = ::nfs::frontend::BitOfIndex_573020(
        static_cast<unsigned>(static_cast<int>(
            At<signed char>(Session(), 0xc))));

    const int count = At<int>(Session(), 0x19c);
    FEManager* const request = Request();
    if (count >= 2) {
        const char* const name = Global<const char*>(NFS_AT(data_008F32B0));
        request->requestArgument = 0u;
        request->requestedPackage = name;
        request->requestPlayers = selected;
        return;
    }
    request->requestArgument = 0u;
    request->requestedPackage =
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B5D8));  // "OL_MAIN.FNG"
    request->requestPlayers = selected;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00517110, nfs::frontend::SelectOpeningScreen);
NFS_DIAGNOSTIC_CODE(0x00517110, nfs::frontend::SelectOpeningScreen);
