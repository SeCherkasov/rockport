#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// UnlinkAfterMessage, zWorld.obj.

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

}  // namespace

// 0x0074B3F0. The same unlink, but the node is not named by the message: it
// stands at the next sixteen-byte boundary at or past eight bytes into it.
int UnlinkAfterMessage_74b3f0(void* message) {
    if (At<unsigned>(message, 0x0) != 0x34159u) {
        return 0;
    }
    void* const node = reinterpret_cast<void*>(
        (reinterpret_cast<unsigned>(message) + 0x17u) & 0xfffffff0u);
    void* const previous = At<void*>(node, 0x0);
    void* const following = At<void*>(node, 0x4);
    At<void*>(following, 0x0) = previous;
    At<void*>(previous, 0x4) = following;
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074b3f0, nfs::world::UnlinkAfterMessage_74b3f0);
NFS_DIAGNOSTIC_CODE(0x0074b3f0, nfs::world::UnlinkAfterMessage_74b3f0);
