#include "core/hook.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
bool FindEntryOfKey(const void* table, unsigned key, void** found);
}  // namespace nfs::world



namespace nfs::world {
namespace {

// 0x00627380 FindEntryOfKey (world/findentryofkey.cpp): cdecl (table, key,
// out), answers in al.
using Find784be0Fn = bool(const void* table, unsigned key, void** found);
// 0x00782710: push_back of one word, thiscall on the vector, the value by
// address, `ret 0x4`.
using Push784be0Fn = void NFS_THISCALL(void* vector, const unsigned* value);

}  // namespace

// 0x00784BE0, 102 bytes. Nothing in the image calls or names it. For every
// index below the count at +0x38 of the grid at 0x009B3890 (re-read each
// turn, unsigned), the word at index + 0x18 is taken as a table -- the
// index itself as the address, low absolute memory, which is why the body
// is dead: it faults on the first turn. A non-null table that holds `key`
// (0x00627380) has the index pushed onto `vector` (0x00782710). cdecl,
// two words, bare `ret`. The absolute read goes through Opaque so the
// compiler keeps it as written.
void Collect_784be0(unsigned key, void* vector) {
    for (unsigned index = 0;
         index < *reinterpret_cast<const unsigned*>(
                     static_cast<unsigned char*>(::nfs::world::CollisionWorld().root) +
                     0x38);
         ++index) {
        void* found = nullptr;
        const void* const table = *reinterpret_cast<void* const*>(
            ::nfs::Opaque(index) + 0x18u);
        if (table != nullptr &&
            ::nfs::Named<Find784be0Fn>(&::nfs::world::FindEntryOfKey)(table, key, &found)) {
            const unsigned value = index;
            ::nfs::CodeAt<Push784be0Fn>(0x00782710u)(vector, &value);
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00784be0, nfs::world::Collect_784be0);
NFS_DIAGNOSTIC_CODE(0x00784be0, nfs::world::Collect_784be0);
