#include "game/sim/attachments.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim {
}  // namespace nfs::sim



// PhysicsObject, zPhysics.obj.

namespace nfs::car {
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

}  // namespace

// PhysicsObject velocity getters: the three words the rigid body at +0x4C
// answers through the given slot, or those at 0x008A2FB4 (the zero
// vector) without a body.
template <unsigned kSlot>
void CopyBodyVector669590(void* self, unsigned* out) {
    using GetFn = const unsigned* NFS_THISCALL(void* self);
    void* const body = At<void*>(self, 0x4c);
    if (body != nullptr) {
        const unsigned* const value = Slot<GetFn>(body, kSlot)(body);
        out[0] = value[0];
        out[1] = value[1];
        out[2] = value[2];
        return;
    }
    out[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    out[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    out[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}

// 0x00669590, 69 bytes. PhysicsObject::GetLinearVelocity, slot +0x24.
// thiscall, `ret 0x4`.
void NFS_THISCALL GetLinearVelocity_669590(void* self, unsigned* out) {
    CopyBodyVector669590<0x24>(self, out);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006695E0, 69 bytes. PhysicsObject::GetAngularVelocity, slot +0x28.
// thiscall, `ret 0x4`.
void NFS_THISCALL GetAngularVelocity_6695e0(void* self, unsigned* out) {
    CopyBodyVector669590<0x28>(self, out);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006697C0, 81 bytes. PhysicsObject::Detach, slot 4 of vtable
// 0x008AA518 and kin. Without attachments (+0x7C) answers 0; otherwise the
// link +0x54/+0x58 is cleared when both it and object are set and name
// the same +0x4, or when both are null, and the answer is that of
// Sim::Attachments::Detach (0x006FC060, thiscall on +0x7C, `ret 0x4`).
// thiscall, `ret 0x4`.

bool NFS_THISCALL Detach_6697c0(void* self, void* object) {
    // self is the subobject at +0x2C: this body is slot 4 of table
    // 0x008AA518, which the constructor 0x00686790 lays at +0x2C.
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    ::nfs::sim::SimAttachments* const attachments = physicsObject->field_a8;
    if (attachments == nullptr) {
        return false;
    }
    void* const linked = physicsObject->field_80;
    bool clear;
    if (linked != nullptr) {
        clear = object != nullptr &&
                At<void*>(linked, 0x4) == At<void*>(object, 0x4);
    } else {
        clear = object == nullptr;
    }
    if (clear) {
        physicsObject->field_80 = nullptr;
        physicsObject->field_84 = nullptr;
    }
    return attachments->Detach(object);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00669820, 32 bytes. With an entity at +0x54 the object's slot +0x10
// (thiscall, one word: the entity) lets it go, then +0x58 and +0x54 are
// cleared. thiscall with no stack words, `ret`.
using Detach669820SlotFn = void NFS_THISCALL(void* self, void* entity);

void NFS_THISCALL Detach_669820(void* self) {
    // self is the subobject at +0x2C: this body is slot 7 of table
    // 0x008AA518, which the constructor 0x00686790 lays at +0x2C.
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    void* const entity = physicsObject->field_80;
    if (entity == nullptr) {
        return;
    }
    Slot<Detach669820SlotFn>(self, 0x10)(self, entity);
    physicsObject->field_84 = nullptr;
    physicsObject->field_80 = nullptr;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00669860, 52 bytes. When slot +0x74 answers an object, asks for it
// again and hands it the argument, the simulation time rounded to float
// (Sim::GetTime, 0x006E8DE0, cdecl, st(0); fstp at 0x00669886), 0 and 2
// through its slot +0x34 (thiscall, four words). thiscall, `ret 0x4`.
using Stimulus669860TargetFn = void* NFS_THISCALL(void* self);
using Stimulus669860TimeFn = float();
using Stimulus669860SendFn = void NFS_THISCALL(void* self, void* stimulus,
                                               float time, int a, int b);

void NFS_THISCALL ProcessStimulus_669860(void* self, void* stimulus) {
    if (Slot<Stimulus669860TargetFn>(self, 0x74)(self) == nullptr) {
        return;
    }
    void* const target = Slot<Stimulus669860TargetFn>(self, 0x74)(self);
    const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
    Slot<Stimulus669860SendFn>(target, 0x34)(
        target, stimulus, static_cast<float>(now), 0, 2);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00670800. The word at +0x34 taken from +0x08 of the record handed in, and
// cleared when there is no record.
void NFS_THISCALL PhysicsObject_SetOwnerObject(void* self, const void* record) {
    // self is the subobject at +0x2C: this body is slot 16 of table
    // 0x008AA518, which the constructor 0x00686790 lays at +0x2C.
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    if (record == nullptr) {
        physicsObject->field_60 = 0u;
        return;
    }
    physicsObject->field_60 = At<unsigned>(record, 0x8);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
// The map providers remain opaque; both receive the same writable key copy.
using FindBehavior = void** NFS_THISCALL(void* tree, void** out,
                                        const unsigned* key);
using IndexBehavior = void** NFS_THISCALL(void* tree, const unsigned* key);
using ResetMappedBehavior = void NFS_THISCALL(void* self);
}

// Original 0x684A80 dereferences the incoming pointer once, then reuses its
// argument cell as the key for both providers. Keep one shared local copy.
bool PhysicsObject::ResetBehavior(const unsigned* key) {
    unsigned copy = *key;
    void* const tree = reinterpret_cast<unsigned char*>(this) + 0x90;
    void* found;
    void** const it =
        CodeAt<FindBehavior>(0x0067d200u)(tree, &found, &copy);
    if (*it == field_94) {
        return false;
    }
    void* const object =
        *CodeAt<IndexBehavior>(0x00684710u)(tree, &copy);
    if (object == nullptr) {
        return false;
    }
    Slot<ResetMappedBehavior>(object, 0x8)(object);
    return true;
}

unsigned NFS_THISCALL PhysicsObjectHasPlayer(const void* face) {
    constexpr unsigned faceOffset = 0x2c;
    static_assert(offsetof(PhysicsObject, field_84) - faceOffset == 0x58);
    const auto* const owner = reinterpret_cast<const PhysicsObject*>(
        static_cast<const unsigned char*>(face) - faceOffset);
    return owner->field_84 != nullptr;
}

// The canonical address keeps the native thiscall/RET4 and AL-only reply.
// Domain clients call the method directly rather than this ABI entry.
bool NFS_THISCALL PhysicsObjectResetBehaviorEntry(void* self,
                                                  const unsigned* key) {
    return static_cast<PhysicsObject*>(self)->ResetBehavior(key);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669590, nfs::car::GetLinearVelocity_669590);
NFS_DIAGNOSTIC_CODE(0x00669590, nfs::car::GetLinearVelocity_669590);
NFS_BIND_CODE(0x006695e0, nfs::car::GetAngularVelocity_6695e0);
NFS_DIAGNOSTIC_CODE(0x006695e0, nfs::car::GetAngularVelocity_6695e0);
NFS_BIND_CODE(0x006697c0, nfs::car::Detach_6697c0);
NFS_DIAGNOSTIC_CODE(0x006697c0, nfs::car::Detach_6697c0);
NFS_BIND_CODE(0x00669820, nfs::car::Detach_669820);
NFS_DIAGNOSTIC_CODE(0x00669820, nfs::car::Detach_669820);
NFS_BIND_CODE(0x00669860, nfs::car::ProcessStimulus_669860);
NFS_DIAGNOSTIC_CODE(0x00669860, nfs::car::ProcessStimulus_669860);
NFS_BIND_CODE(0x00670800, nfs::car::PhysicsObject_SetOwnerObject);
NFS_DIAGNOSTIC_CODE(0x00670800, nfs::car::PhysicsObject_SetOwnerObject);
NFS_BIND_CODE(0x00684a80, nfs::car::PhysicsObjectResetBehaviorEntry);
NFS_DIAGNOSTIC_CODE(0x00684a80, nfs::car::PhysicsObjectResetBehaviorEntry);
NFS_BIND_CODE(0x00686a10, nfs::car::PhysicsObjectHasPlayer);
NFS_DIAGNOSTIC_CODE(0x00686a10, nfs::car::PhysicsObjectHasPlayer);

namespace nfs::car {

void NFS_THISCALL GetPhysicsLinearVelocityFromInterface(void* face, unsigned* output) {
    GetLinearVelocity_669590(static_cast<char*>(face) - 0x0c, output);
}

void NFS_THISCALL GetPhysicsAngularVelocityFromInterface(void* face, unsigned* output) {
    GetAngularVelocity_6695e0(static_cast<char*>(face) - 0x0c, output);
}

bool NFS_THISCALL DetachPhysicsObjectFromInterface(void* face, void* object) {
    return Detach_6697c0(static_cast<char*>(face) - 0x14, object);
}

attrib::CollectionHandle* NFS_THISCALL PhysicsObject::AttributesEntry(void*) {
    constexpr unsigned offset = offsetof(PhysicsObject, attributes) - 0x2cu;
    static_assert(offset == 0x38);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

attrib::CollectionHandle* NFS_THISCALL PhysicsObject::AttributesFromSecondaryEntry(void*) {
    // The +0x38 face moves back to the +0x2c attachments address point.
    asm volatile("sub $0xc,%%ecx\n\tjmp %P0" :: "i"(&PhysicsObject::AttributesEntry));
}

unsigned NFS_THISCALL PhysicsWord60FromInterface(const void* face) {
    auto* const object = reinterpret_cast<const PhysicsObject*>(
        static_cast<const char*>(face) - 0xc);
    return object->field_60;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00686b70, nfs::car::GetPhysicsLinearVelocityFromInterface);
NFS_DIAGNOSTIC_CODE(0x00686b70, nfs::car::GetPhysicsLinearVelocityFromInterface);
NFS_BIND_CODE(0x00686b80, nfs::car::GetPhysicsAngularVelocityFromInterface);
NFS_DIAGNOSTIC_CODE(0x00686b80, nfs::car::GetPhysicsAngularVelocityFromInterface);
NFS_BIND_CODE(0x00686bc0, nfs::car::DetachPhysicsObjectFromInterface);
NFS_DIAGNOSTIC_CODE(0x00686bc0, nfs::car::DetachPhysicsObjectFromInterface);

NFS_BIND_CODE(0x00686b90, nfs::car::PhysicsObject::AttributesFromSecondaryEntry);
NFS_DIAGNOSTIC_CODE(0x00686b90, nfs::car::PhysicsObject::AttributesFromSecondaryEntry);
NFS_BIND_CODE(0x00686ba0, nfs::car::PhysicsWord60FromInterface);
NFS_DIAGNOSTIC_CODE(0x00686ba0, nfs::car::PhysicsWord60FromInterface);
NFS_BIND_CODE(0x00686a40, nfs::car::PhysicsObject::AttributesEntry);
NFS_DIAGNOSTIC_CODE(0x00686a40, nfs::car::PhysicsObject::AttributesEntry);
