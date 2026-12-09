#include "game/car/damage/damagevehicle.h"

#include "core/field.h"
#include "core/hook.h"
#include "game/sim/clock.h"
#include "game/stl/algorithms/sortedmap.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Query = void* NFS_THISCALL(void*);
using Reset = void NFS_THISCALL(void*);
using Post = void NFS_THISCALL(void*, unsigned, float, void*, unsigned);

template <class T>
T Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}
template <class Function>
Function* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Function*>(Read<Word>(Read<void*>(object, 0), offset));
}
void ClearWord(void* object, unsigned offset) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(object) + offset) = 0;
}
void* Find(void* owner, unsigned key) {
    return stl::SortedFindValue8(Read<void*>(owner, 4), key);
}
void ResetRenderable(void* owner) {
    void* const component = Find(owner, CodeAddress(0x404ff0));
    if (component != nullptr) {
        void* const held = Slot<Query>(component, 0x10)(component);
        if (held != nullptr) {
            Slot<Reset>(held, 0x64)(held);
        }
    }
}
void ResetNestedDamage(void* owner) {
    void* const articulated = Find(owner, CodeAddress(0x4040d0));
    if (articulated == nullptr) return;
    void* const inner = Slot<Query>(articulated, 4)(articulated);
    if (inner == nullptr) return;
    void* const damage = Find(inner, CodeAddress(0x405000));
    if (damage != nullptr) {
        Slot<Reset>(damage, 0x10)(damage);
    }
}
}  // namespace

// 0x69C660 enters at the +0x4C listener. No layout beyond DamageVehicle is added.
void DamageVehicle::ResetDamageComponents(DamageVehicle* vehicle) {
    ResetRenderable(Read<void*>(vehicle, 0x34));

    // Hold the refreshed owner before the four stores, as in the native body.
    void* const owner = Read<void*>(vehicle, 0x34);
    ClearWord(vehicle, offsetof(DamageVehicle, field_b4));
    ClearWord(vehicle, offsetof(DamageVehicle, field_98));
    ClearWord(vehicle, offsetof(DamageVehicle, field_68));
    ClearWord(vehicle, offsetof(DamageVehicle, field_88));

    void* const board = Slot<Query>(owner, 0x74)(owner);
    if (board != nullptr) {
        void* const adjusted = vehicle != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(vehicle) + 0x60u)
            : nullptr;
        void* const heldTable = Read<void*>(board, 0);
        const float elapsed = sim::SimulationClock::ElapsedSeconds();
        auto* const post = reinterpret_cast<Post*>(Read<Word>(heldTable, 0x34));
        post(board, 0x98c52567u, elapsed, adjusted, 2u);
    }

    void* const component = Find(Read<void*>(vehicle, 0x34), CodeAddress(0x604250));
    if (component != nullptr) {
        Slot<Reset>(component, 0x14)(component);
    }
    ResetNestedDamage(Read<void*>(vehicle, 0x34));
}

void NFS_THISCALL DamageVehicle::ResetDamageEntry(void* listener) {
    ResetDamageComponents(reinterpret_cast<DamageVehicle*>(
        reinterpret_cast<unsigned>(listener) - 0x4cu));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069c660, nfs::car::DamageVehicle::ResetDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0069c660, nfs::car::DamageVehicle::ResetDamageEntry);
