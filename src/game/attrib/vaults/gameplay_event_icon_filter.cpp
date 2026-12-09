#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"

namespace nfs::attrib {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x005EBE70: cdecl event/key callback, always true. The walker/context
// transport remains opaque; only its existing code-word target changes.
// The point is copied before the manager lookup/CreateIcon callback; publish
// only the original low flag byte after CreateIcon returns. No null-manager guard.
bool GameplayManager::CreateMatchingEventIcon(void* event, unsigned key) {
    if (At<unsigned>(event, 0x8) == key) {
        unsigned point[3];
        point[0] = At<unsigned>(event, 0x10);
        point[1] = At<unsigned>(event, 0x14);
        point[2] = At<unsigned>(event, 0x18);
        void* const record = Current()->CreateIcon(0xcu, point, 0u, 1u);
        if (record != nullptr) {
            At<unsigned char>(record, 0x2) |= 3u;
        }
    }
    return true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005ebe70, nfs::attrib::GameplayManager::CreateMatchingEventIcon);
NFS_DIAGNOSTIC_CODE(0x005ebe70, nfs::attrib::GameplayManager::CreateMatchingEventIcon);
