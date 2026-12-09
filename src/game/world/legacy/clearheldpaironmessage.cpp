#include "game/world/triggers/world_publication.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ClearHeldPairOnMessage, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

int ClearHeldPairOnMessage_767110(const void* message) {
    void* const held = NFS_OBJ(publishedWorldState);
    if (At<unsigned>(message, 0x0) != 0x3b800u) {
        return 0;
    }
    At<unsigned>(held, 0x18) = 0u;
    At<unsigned>(held, 0x1c) = 0u;
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00767110, nfs::world::ClearHeldPairOnMessage_767110);
NFS_DIAGNOSTIC_CODE(0x00767110, nfs::world::ClearHeldPairOnMessage_767110);
