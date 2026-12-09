#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/legacy/class_008ab6a0.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginedragster.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::math {
int StateOfBlock(const void* owner);
}  // namespace nfs::math



// EngineRacer (table 0x008AB6A0) and EngineDragster (table 0x008ABF34),
// zPhysicsBehaviors.obj: small slots of the two engines.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00691AA0, 15 bytes. EngineRacer slot 5, Repair: the word at +0x130
// and the byte at +0x12C cleared. Thiscall, bare `ret`.
void NFS_THISCALL Repair_691aa0(void* self) {
    auto* const obj = static_cast<Class_008AB6A0*>(self);
    // self is the subobject at +0x78; the object starts 0x78 below.
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(self) - 0x78);
    obj->field_130 = 0u;
    engine->field_1a4 = 0;
}

// 0x00692F60, 21 bytes. EngineDragster slot 10, Repair: as 0x00691AA0,
// and the word at +0x154 cleared too. Thiscall, bare `ret`.
void NFS_THISCALL Repair_692f60(void* self) {
    // self is the subobject at +0x78; the object starts 0x78 below.
    auto* const dragster = reinterpret_cast<EngineDragster*>(
        static_cast<unsigned char*>(self) - 0x78);
    dragster->field_1a8 = 0u;
    dragster->field_1a4 = 0;
    At<unsigned>(self, 0x154) = 0u;
}

// 0x006A0510, 16 bytes. Slot 11 / 16 of the two tables: the induction
// type of the block at +0xD0, through 0x0066BB30 (cdecl, one word).
// Thiscall, bare `ret`.
using Induction6a0510Fn = int(const void* owner);

int NFS_THISCALL InductionType_6a0510(void* self) {
    return ::nfs::Named<Induction6a0510Fn>(&::nfs::math::StateOfBlock)(
        static_cast<unsigned char*>(self) + 0xd0);
}

// 0x006A0660, 13 bytes. Slot 34 / 39: the length of the attribute array
// at +0x114 (0x00452940, thiscall) less one. Thiscall, bare `ret`.

unsigned NFS_THISCALL LastIndex_6a0660(void* self) {
    return ::nfs::attrib::ArrayGetCount(
               reinterpret_cast<const ::nfs::attrib::Array*>(At<void*>(self, 0x114))) -
           1u;
}

// 0x006AF440, 18 bytes. Slot 35 / 40, Shift: the gear change at
// 0x006A0AA0 (thiscall, `ret 8`) on this - 0x4C with the gear and 0; its
// answer stays in eax. Thiscall, `ret 4`.
using Change6af440Fn = unsigned char NFS_THISCALL(void* self, int gear, unsigned how);

bool NFS_THISCALL Shift_6af440(void* self, int gear) {
    return ::nfs::Named<Change6af440Fn>(&EngineRacer::CommitGearEntry)(
        static_cast<unsigned char*>(self) - 0x4c, gear, 0u);
}

// 0x006B0220, 13 bytes. EngineRacer slot 90: the length of the attribute
// array at +0xA8 (0x00452940) less one. Thiscall, bare `ret`.

unsigned NFS_THISCALL LastIndex_6b0220(void* self) {
    return ::nfs::attrib::ArrayGetCount(
               reinterpret_cast<const ::nfs::attrib::Array*>(At<void*>(self, 0xa8))) -
           1u;
}

// 0x006B3D20, 14 bytes. EngineDragster slot 64, UseRevLimiter: the object
// at +0x48 answers through its slot +0x20; al becomes 0 or 1 by that
// answer's low byte (test al; setne al), the upper bytes of eax stay as
// the slot left them. Thiscall, bare `ret`.
using Limit6b3d20Fn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL UseRevLimiter_6b3d20(void* self) {
    auto* const dragster = static_cast<EngineDragster*>(self);
    void* const part = dragster->field_48;
    const unsigned answer = Slot<Limit6b3d20Fn>(part, 0x20)(part);
    return (answer & 0xffffff00u) | ((answer & 0xffu) != 0u ? 1u : 0u);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00691aa0, nfs::car::Repair_691aa0);
NFS_DIAGNOSTIC_CODE(0x00691aa0, nfs::car::Repair_691aa0);
NFS_BIND_CODE(0x00692f60, nfs::car::Repair_692f60);
NFS_DIAGNOSTIC_CODE(0x00692f60, nfs::car::Repair_692f60);
NFS_BIND_CODE(0x006a0510, nfs::car::InductionType_6a0510);
NFS_DIAGNOSTIC_CODE(0x006a0510, nfs::car::InductionType_6a0510);
NFS_BIND_CODE(0x006a0660, nfs::car::LastIndex_6a0660);
NFS_DIAGNOSTIC_CODE(0x006a0660, nfs::car::LastIndex_6a0660);
NFS_BIND_CODE(0x006af440, nfs::car::Shift_6af440);
NFS_DIAGNOSTIC_CODE(0x006af440, nfs::car::Shift_6af440);
NFS_BIND_CODE(0x006b0220, nfs::car::LastIndex_6b0220);
NFS_DIAGNOSTIC_CODE(0x006b0220, nfs::car::LastIndex_6b0220);
NFS_BIND_CODE(0x006b3d20, nfs::car::UseRevLimiter_6b3d20);
NFS_DIAGNOSTIC_CODE(0x006b3d20, nfs::car::UseRevLimiter_6b3d20);
