#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
void NFS_THISCALL ParameterMapsManager_UnloadAllLayers(void* self);
void* GetParameterMapsManager();
}  // namespace nfs::sweep19



// UnloaderParameterMaps, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0075E810 and 0x007585B0, both cdecl with no arguments and a bare `ret`.
// Each answers its own singleton, building it on the first call -- the guard
// bytes are 0x009B37C0 and 0x009B37B4. The first is ours already, in
// src/game/world/parameters/getparametermapsmanager.cpp; the second is not.
using RegistryFn = void*();

// 0x0075C2B0, thiscall with no stack arguments; ours, in
// src/game/world/parameters/parametermapsmanager.cpp.
using RegistryStepFn = void NFS_THISCALL(void* registry);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0075EBB0 -- the handler for one kind of message.
//
// cdecl, one stack argument, bare `ret`. Slot 46 of the table at 0x008F7DD8;
// no direct caller in the image.
//
// The kind is the message's own first word against 0x8003B600. Anything else
// is not ours and the answer is nought.
int UnloaderParameterMaps(void* message) {
    if (At<unsigned>(message, 0x00) != 0x8003b600u) {
        return 0;
    }
    ::nfs::Named<RegistryStepFn>(&::nfs::sweep19::ParameterMapsManager_UnloadAllLayers)(
        ::nfs::Named<RegistryFn>(&::nfs::sweep19::GetParameterMapsManager)());
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075ebb0, nfs::world::UnloaderParameterMaps);
NFS_DIAGNOSTIC_CODE(0x0075ebb0, nfs::world::UnloaderParameterMaps);
