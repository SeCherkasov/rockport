#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vaults/gameplay_manager.h"

// LookupGlobalRegistry, zGameplay.obj.


namespace nfs::sweep09 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x005E29E0. Reads the object's own field at +0x0 and looks it up in the
// open-addressed table FindShifted_5dd930 already answers for the global
// registry object at 0x0091E00C -- the same object attrib/readers.cpp names
// as "the loader's own" when it reaches 0x005FA780.
void* NFS_THISCALL LookupGlobalRegistry_5e29e0(void* self) {
    return reinterpret_cast<void*>(attrib::GameplayManager::Current()->LookupEntry(
        At<unsigned>(self, 0x0)));
}

}  // namespace nfs::sweep09

NFS_BIND_CODE(0x005e29e0, nfs::sweep09::LookupGlobalRegistry_5e29e0);
NFS_DIAGNOSTIC_CODE(0x005e29e0, nfs::sweep09::LookupGlobalRegistry_5e29e0);
NFS_BIND_CODE(0x005e29d0, nfs::sweep09::LookupGlobalRegistry_5e29e0);
NFS_DIAGNOSTIC_CODE(0x005e29d0, nfs::sweep09::LookupGlobalRegistry_5e29e0);
