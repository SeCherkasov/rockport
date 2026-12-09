#include "game/world/collision/collision_world_state.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
// Byte representation access keeps a slot publication visible to a subsequent
// count/slot read even when wrapped offsets alias another part of the context.
unsigned ReadWord(const void* context, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(context) + offset,
                     sizeof value);
    return value;
}
void WriteWord(void* context, unsigned offset, unsigned value) {
    __builtin_memcpy(static_cast<unsigned char*>(context) + offset, &value,
                     sizeof value);
}
}

// 763840: refuse a full four-slot list; the increment reads count after the write.
void NFS_THISCALL CollisionWorldState::AppendRegisteredWord(void* context, unsigned value) {
    const unsigned count = ReadWord(context, 0x20);
    if (count < 4u) {
        WriteWord(context, 0x24 + count * 4u, value);
        WriteWord(context, 0x20, ReadWord(context, 0x20) + 1u);
    }
}

// 763860: erase every matching word by moving the last slot into the hole.
// Recheck the replacement instead of skipping adjacent or repeated matches.
void NFS_THISCALL CollisionWorldState::RemoveRegisteredWord(void* context, const void* value) {
    const unsigned wanted = reinterpret_cast<unsigned>(value);
    if (ReadWord(context, 0x20) == 0u) { return; }
    unsigned index = 0u;
    do {
        const unsigned offset = 0x24 + index * 4u;
        if (ReadWord(context, offset) != wanted) {
            ++index;
            continue;
        }
        const unsigned count = ReadWord(context, 0x20);
        WriteWord(context, offset, index >= count - 1u ? 0u : ReadWord(context, 0x20 + count * 4u));
        WriteWord(context, 0x20, count - 1u);
    } while (index < ReadWord(context, 0x20));
}
} // namespace nfs::world

NFS_BIND_CODE(0x00763840, nfs::world::CollisionWorldState::AppendRegisteredWord);
NFS_DIAGNOSTIC_CODE(0x00763840, nfs::world::CollisionWorldState::AppendRegisteredWord);
NFS_BIND_CODE(0x00763860, nfs::world::CollisionWorldState::RemoveRegisteredWord);
NFS_DIAGNOSTIC_CODE(0x00763860, nfs::world::CollisionWorldState::RemoveRegisteredWord);
