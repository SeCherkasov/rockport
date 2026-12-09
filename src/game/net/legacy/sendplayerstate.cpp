#include "game/net/original_data/lan_server_slots.h"
#include "core/field.h"
#include "platform/imports.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world


namespace nfs::net {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// Server DLL: module handle and its three entry points.
constexpr auto kServerModule_741e20 = NFS_DATA_LOCATION(lanServerModuleHandle);
constexpr auto kStartServer_741e20 = NFS_DATA_LOCATION(lanServerStartEntry);
constexpr auto kStopServer_741e20 = NFS_DATA_LOCATION(lanServerStopEntry);
constexpr auto kIsRunning_741e20 = NFS_DATA_LOCATION(lanServerIsRunningEntry);
// Import slots 0x00890098 LoadLibraryA, 0x00890094 GetProcAddress.
using LoadLibrary741e20Fn = void* NFS_STDCALL(const char* name);
using GetProc741e20Fn = void* NFS_STDCALL(void* module, const char* name);
// The DLL's own exports, both cdecl (`add esp,0x10` after the pair).
using IsRunning741e20Fn = bool();
using StartServer741e20Fn = bool(unsigned argument, int flag);
// 0x007361A0: unloads the DLL; bare ret, never reads ecx.
using Unload741e20Fn = void NFS_THISCALL(void* self);
// 0x00649F00: cdecl, two words, answers 0 or 1.
using Flag741e20Fn = int(int first, int second);

// 0x00741E20, 172 bytes. Loads "server" once, resolves StartServer,
// StopServer and IsServerRunning; a missing one unloads it again and
// answers false. Running already answers true, otherwise StartServer's
// answer. thiscall, ret 0x4.
bool NFS_THISCALL StartServer_741e20(void* self, unsigned argument) {
    if (Global<void*>(NFS_LOCATION_ADDRESS(kServerModule_741e20)) == nullptr) {
        void* const module = Global<LoadLibrary741e20Fn*>(NFS_IMPORT_AT(LoadLibraryA))(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B4B5C)));
        Global<void*>(NFS_LOCATION_ADDRESS(kServerModule_741e20)) = module;
        if (module == nullptr) {
            return false;
        }
        GetProc741e20Fn* const find = Global<GetProc741e20Fn*>(NFS_IMPORT_AT(GetProcAddress));
        Global<void*>(NFS_LOCATION_ADDRESS(kStartServer_741e20)) = find(
            module, reinterpret_cast<const char*>(NFS_AT(rdata_008B4B50)));
        Global<void*>(NFS_LOCATION_ADDRESS(kStopServer_741e20)) =
            find(Global<void*>(NFS_LOCATION_ADDRESS(kServerModule_741e20)),
                 reinterpret_cast<const char*>(NFS_AT(rdata_008B4B44)));
        Global<void*>(NFS_LOCATION_ADDRESS(kIsRunning_741e20)) =
            find(Global<void*>(NFS_LOCATION_ADDRESS(kServerModule_741e20)),
                 reinterpret_cast<const char*>(NFS_AT(rdata_008B4B34)));
        if (Global<void*>(NFS_LOCATION_ADDRESS(kStartServer_741e20)) == nullptr ||
            Global<void*>(NFS_LOCATION_ADDRESS(kStopServer_741e20)) == nullptr ||
            Global<void*>(NFS_LOCATION_ADDRESS(kIsRunning_741e20)) == nullptr) {
            ::nfs::CodeAt<Unload741e20Fn>(0x007361a0u)(self);
            return false;
        }
    }
    if (Global<IsRunning741e20Fn*>(NFS_LOCATION_ADDRESS(kIsRunning_741e20))()) {
        return true;
    }
    const int flag = ::nfs::CodeAt<Flag741e20Fn>(0x00649f00u)(0, 0);
    return Global<StartServer741e20Fn*>(NFS_LOCATION_ADDRESS(kStartServer_741e20))(argument, flag);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00741e20, nfs::net::StartServer_741e20);
NFS_DIAGNOSTIC_CODE(0x00741e20, nfs::net::StartServer_741e20);
