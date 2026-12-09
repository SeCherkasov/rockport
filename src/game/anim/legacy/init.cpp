#include "game/anim/legacy/canimplayer.h"
#include "game/world/spatial/spacenode.h"
#include "game/anim/directory/directory.h"
#include "game/anim/world_scene/world_scene.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::anim {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0044EB80. Cdecl (key, id, position, moving), answering a byte: where
// the scene actor `id` of the record under `key` stands. The node table at
// 0x0090DB50 is asked for the key first (answer unused); without the scene
// at 0x0090DAD0 or its record (0x0044B3E0) the answer is no. The record's
// main actor (+0x10) is taken when its slot +0x0C names `id`, otherwise the
// first actor of the ring at +0x14 (next +0x00, actor +0x08) that does; none
// answers no. The actor's space node (slot +0x10) is brought up to date
// when it has a parent (+0xF4), and its three words at +0x50 are the
// position. `moving`, when given, is set when the actor's mover (+0x14)
// answers yes to either 0x004480A0 or 0x004480F0.
using ActorIdFn = int NFS_THISCALL(void* self);
using ActorNodeFn = void* NFS_THISCALL(void* self);
using MoverAskFn = unsigned char NFS_THISCALL(void* self);

unsigned char ActorPosition_44eb80(unsigned key, int id, unsigned* position,
                                   unsigned char* moving) {
    WorldAnimInstanceDirectory::Shared().FindTreeDefinition(reinterpret_cast<const void*>(key));
    void* const scene = ::nfs::anim::WorldAnimationPlayer().field_0C;
    if (scene == nullptr) {
        return 0;
    }
    unsigned char* const record = reinterpret_cast<unsigned char*>(
        static_cast<CAnimWorldScene*>(scene)->FindByOwner(reinterpret_cast<const void*>(key)));
    if (record == nullptr) {
        return 0;
    }
    void* actor = nullptr;
    void* const main = At<void*>(record, 0x10);
    if (Slot<ActorIdFn>(main, 0xc)(main) == id) {
        actor = At<void*>(record, 0x10);
    } else {
        unsigned char* const ring = record + 0x14;
        for (unsigned char* node = At<unsigned char*>(ring, 0x0);
             node != ring && actor == nullptr;
             node = At<unsigned char*>(node, 0x0)) {
            void* const candidate = At<void*>(node, 0x8);
            if (Slot<ActorIdFn>(candidate, 0xc)(candidate) == id) {
                actor = candidate;
            }
        }
    }
    if (actor == nullptr) {
        return 0;
    }
    void* const space = Slot<ActorNodeFn>(actor, 0x10)(actor);
    if (At<void*>(space, 0xf4) != nullptr) {
        ::nfs::world::SpaceNode::UpdateWorldPlacement(reinterpret_cast<::nfs::world::SpaceNode*>(space));
    }
    position[0] = At<unsigned>(space, 0x50);
    position[1] = At<unsigned>(space, 0x54);
    position[2] = At<unsigned>(space, 0x58);
    if (moving != nullptr) {
        *moving = 0;
        void* const mover = At<void*>(actor, 0x14);
        if (mover != nullptr) {
            *moving =
                (CodeAt<MoverAskFn>(0x004480a0u)(mover) != 0 ||
                 CodeAt<MoverAskFn>(0x004480f0u)(mover) != 0) ? 1 : 0;
        }
    }
    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044eb80, nfs::anim::ActorPosition_44eb80);
NFS_DIAGNOSTIC_CODE(0x0044eb80, nfs::anim::ActorPosition_44eb80);
