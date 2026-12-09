#include "game/render/geometry/render_pools.h"
#include "game/world/render/world_model_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/memory/pools/slotpool.h"
#include "game/render/models/scene_model.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ConstructInstance, zWorld.obj.

namespace nfs::memory {
}  // namespace nfs::memory

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0075A330. A part instance built around a block from the pool at
// 0x00915FB4: the block gets its two words cleared and is handed to
// 0x00506AF0, then the instance's own thirty-odd bytes are laid out and it is
// pushed on the tail of the global ring at 0x009B0F90. An owner, if given,
// gains a reference. Answers `this`.
void* NFS_THISCALL ConstructInstance_75a330(void* self, void* owner,
                                            void* source,
                                            unsigned char flag) {
    void* item = reinterpret_cast<::nfs::memory::SlotPool*>(Global<void*>(::nfs::render::kModelPool.Address()))->Allocate();
    if (item != nullptr) {
        At<unsigned>(item, 0x8) = 0u;
        At<unsigned>(item, 0xc) = 0u;
        reinterpret_cast<::nfs::render::SceneModel*>(item)->Initialize(reinterpret_cast<unsigned>(source));
    } else {
        item = nullptr;
    }
    At<unsigned char>(self, 0x28) = 1u;
    At<unsigned char>(self, 0x29) = 1u;
    At<unsigned char>(self, 0x2d) = 1u;
    At<void*>(self, 0x8) = item;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x80) = 0u;
    At<unsigned>(self, 0x84) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned char>(self, 0x2a) = 0u;
    At<void*>(self, 0x30) = owner;
    if (owner != nullptr) {
        ++At<unsigned>(owner, 0xe8);
    }
    void* const tail = ::nfs::world::WorldModelRing().previous;
    At<void*>(tail, 0x0) = self;
    ::nfs::world::WorldModelRing().previous = self;
    At<void*>(self, 0x4) = tail;
    At<void*>(self, 0x0) = &::nfs::world::WorldModelRing();
    At<unsigned char>(self, 0x2b) = flag;
    return self;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0075a330, nfs::sweep19::ConstructInstance_75a330);
NFS_DIAGNOSTIC_CODE(0x0075a330, nfs::sweep19::ConstructInstance_75a330);
