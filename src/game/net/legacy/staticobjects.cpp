#include "game/string/string.h"
#include "game/runtime/exit_registry.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/stats/reporting_players.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Static initialisers and destructors of the network library's globals.
// Each initialiser registers its destructor through 0x007C5DF0 (the atexit
// wrapper of msvc/crtwrap.cpp, cdecl, one word, answers 0 or -1) and hands
// that answer back.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// 0x0088D9C0, 37 bytes. Clears the first byte of the four 16-byte entries
// from 0x009B475C (the cursor steps by 0x10 while below 0x009B479C) and the
// byte at 0x009B479C, then registers 0x0088EF70. cdecl, no words, `ret`.
int Initialise_88d9c0() {
    ClearReportingPlayerNames();
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ef70u));
}

// 0x0088DA00, 29 bytes. Empties the text at 0x009B45A8 (bStrCpy, cdecl,
// two words, from the empty text at 0x00890978) and registers 0x0088EF80.
// cdecl, no words, `ret`.
int Initialise_88da00() {
    ::nfs::str::Copy(
        &NFS_OBJ(bss_009B45A8, .name[0]),
        reinterpret_cast<const char*>(&NFS_OBJ(sharedZeroSentinel)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ef80u));
}

// 0x0088DA20, 29 bytes. The same for the text at 0x009B42D8 and the
// destructor 0x0088EF90. cdecl, no words, `ret`.
int Initialise_88da20() {
    ::nfs::str::Copy(
        &NFS_OBJ(bss_009B42D8, .name[0]),
        reinterpret_cast<const char*>(&NFS_OBJ(sharedZeroSentinel)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088ef90u));
}

// 0x0088DA40, 29 bytes. The same for the text at 0x009B4440 and the
// destructor 0x0088EFA0. cdecl, no words, `ret`.
int Initialise_88da40() {
    ::nfs::str::Copy(
        &NFS_OBJ(bss_009B4440, .name[0]),
        reinterpret_cast<const char*>(&NFS_OBJ(sharedZeroSentinel)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088efa0u));
}

// 0x0088F110, 10 bytes. Destructor registered by 0x0079F090 and
// 0x0079FCB0: the request at 0x009B9D14 is dropped (0x0079E100, thiscall,
// no stack words), reached by a tail jump. cdecl, no words.
void Destroy_88f110() {
    NetworkLinkRuntime::StopReporting(
        reinterpret_cast<ReportingRuntimePrefix*>(NFS_AT(bss_009B9D14)));
}

// 0x00866C50, 14 bytes. The first word of the handle, or 0 for a null
// handle. Called from 0x00864C30. cdecl, one word, `ret`.
unsigned First_866c50(const unsigned* handle) {
    if (handle == nullptr) {
        return 0;
    }
    return *handle;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0088d9c0, nfs::net::Initialise_88d9c0);
NFS_DIAGNOSTIC_CODE(0x0088d9c0, nfs::net::Initialise_88d9c0);
NFS_BIND_CODE(0x0088da00, nfs::net::Initialise_88da00);
NFS_DIAGNOSTIC_CODE(0x0088da00, nfs::net::Initialise_88da00);
NFS_BIND_CODE(0x0088da20, nfs::net::Initialise_88da20);
NFS_DIAGNOSTIC_CODE(0x0088da20, nfs::net::Initialise_88da20);
NFS_BIND_CODE(0x0088da40, nfs::net::Initialise_88da40);
NFS_DIAGNOSTIC_CODE(0x0088da40, nfs::net::Initialise_88da40);
NFS_BIND_CODE(0x0088f110, nfs::net::Destroy_88f110);
NFS_DIAGNOSTIC_CODE(0x0088f110, nfs::net::Destroy_88f110);
NFS_BIND_CODE(0x00866c50, nfs::net::First_866c50);
NFS_DIAGNOSTIC_CODE(0x00866c50, nfs::net::First_866c50);
