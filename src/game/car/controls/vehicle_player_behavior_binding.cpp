#include "game/car/physics/smackable_physics_object.h"
#include "game/car/physics/physicsobject.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
void* NFS_THISCALL FindEntryByKey_66a6a0(void*, const void*, int);
void NFS_THISCALL Drop_684ae0(void*, unsigned*);
}
namespace nfs::init {
void NFS_THISCALL ExpandThreeShorts(void*, float*);
}

namespace nfs::car {
namespace {
template <class T>
const volatile T& Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(object) + offset);
}
template <class Function>
Function* Slot(void* object, unsigned offset) {
    auto* const table = *static_cast<unsigned char**>(object);
    return *reinterpret_cast<Function**>(table + offset);
}
using SetLevel = void NFS_THISCALL(void*, unsigned, float);
using SetRecord = void NFS_THISCALL(void*, const float*);
using ClearRecord = void NFS_THISCALL(void*);
using SetTrack = void NFS_THISCALL(void*, unsigned, unsigned);
}

void* SmackablePhysicsObject::BindPlayerBehavior() {
    auto& fields = *static_cast<volatile SmackablePhysicsObject*>(this);
    void* const player = stl::SortedFindValue8(fields.field_30,
                                              CodeAddress(0x004039c0u));
    fields.field_114 = reinterpret_cast<unsigned>(player);
    return player;
}

void SmackablePhysicsObject::PublishPlayerLevel(void* player) {
    auto& fields = *static_cast<volatile SmackablePhysicsObject*>(this);
    // The level is read even when the following enable byte is clear.
    const float level = Read<float>(fields.field_d8, 0x18);
    if (fields.field_100 != 0 && level != 0.0f) {
        // Unordered reaches the callback and supplies zero, as before.
        Slot<SetLevel>(player, 0x60)(player, 1u,
                                      (level > 0.0f) ? level : 0.0f);
    }
}

void SmackablePhysicsObject::PublishPlayerRecord() {
    auto& fields = *static_cast<volatile SmackablePhysicsObject*>(this);
    void* const holder = fields.field_108;
    void* const record = FindEntryByKey_66a6a0(
        Read<void*>(holder, 0x2c), holder, 0x28b0bb8d);
    // The level callback and lookup can both replace the cached receiver.
    void* const player = reinterpret_cast<void*>(fields.field_114);
    if (record != nullptr) {
        float unpacked[3] = {0.0f, 0.0f, 0.0f};
        init::ExpandThreeShorts(record, unpacked);
        Slot<SetRecord>(player, 0x38)(player, unpacked);
    } else {
        Slot<ClearRecord>(player, 0x50)(player);
    }
}

void SmackablePhysicsObject::BindTrackBehavior() {
    auto& fields = *static_cast<volatile SmackablePhysicsObject*>(this);
    void* const track = stl::SortedFindValue8(fields.field_30,
                                             CodeAddress(0x00668400u));
    fields.field_118 = reinterpret_cast<unsigned>(track);
    if (track == nullptr) return;
    Slot<SetTrack>(track, 0x4)(track, 0u, 0x20bu);

    // Read the handle after the track callback and retain its writable cell.
    unsigned handle = *reinterpret_cast<const unsigned*>(
        NFS_AT_INT(bss_0092C5D0));
    Drop_684ae0(this, &handle);
}

void SmackablePhysicsObject::RefreshBehaviorBindings(const void* message) {
    reinterpret_cast<PhysicsObject*>(this)->OnBehaviorChanged(message);
    if (*static_cast<const unsigned*>(message) !=
        *reinterpret_cast<const unsigned*>(NFS_AT_INT(bss_0092C5E0))) {
        return;
    }
    void* const player = BindPlayerBehavior();
    if (player != nullptr) {
        PublishPlayerLevel(player);
        PublishPlayerRecord();
    }
    BindTrackBehavior();
}

__attribute__((force_align_arg_pointer))
void NFS_THISCALL SmackablePhysicsObject::RefreshBehaviorBindingsEntry(
    void* self, const void* message) {
    static_cast<SmackablePhysicsObject*>(self)->RefreshBehaviorBindings(message);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00684df0, nfs::car::SmackablePhysicsObject::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x00684df0, nfs::car::SmackablePhysicsObject::RefreshBehaviorBindingsEntry);
