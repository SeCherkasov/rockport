#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"
#include "core/original_data/shared/objects.h"

// PhysicsObject, zPhysics.obj: slots of the tables 0x008AA518, 0x008AA638
// and 0x008AA940 that hand the question to another object. Belongs next
// to car/physicsobject.cpp.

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

// 0x00669680, 23 bytes. Slot 35. The object's slot +0x7C answers a
// partner; with one, its slot +0x18 answers the float (tail jump), else
// the float at 0x00890968 (0.0). Thiscall, bare `ret`.
using Get669680Fn = void* NFS_THISCALL(void* self);
using Time669680Fn = float NFS_THISCALL(void* self);

float NFS_THISCALL GetCausalityTime_669680(void* self) {
    void* const partner = Slot<Get669680Fn>(self, 0x7c)(self);
    if (partner != nullptr) {
        return Slot<Time669680Fn>(partner, 0x18)(partner);
    }
    return NFS_OBJ(sharedFloatZero);
}

// 0x006696A0, 22 bytes. Slot 33. The partner from slot +0x80 takes both
// stack words through its slot +0x10 (tail jump); without one nothing
// happens. Thiscall, `ret 8`.
using Get6696a0Fn = void* NFS_THISCALL(void* self);
using Set6696a0Fn = void NFS_THISCALL(void* self, unsigned first,
                                      unsigned second);

void NFS_THISCALL SetCausality_6696a0(void* self, unsigned first,
                                      unsigned second) {
    void* const partner = Slot<Get6696a0Fn>(self, 0x80)(self);
    if (partner != nullptr) {
        Slot<Set6696a0Fn>(partner, 0x10)(partner, first, second);
    }
}

// 0x006696C0, 19 bytes. Slot 34. The partner from slot +0x7C answers
// through its slot +0x14 (tail jump), else 0. Thiscall, bare `ret`.
using Get6696c0Fn = void* NFS_THISCALL(void* self);
using Word6696c0Fn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL GetCausality_6696c0(void* self) {
    void* const partner = Slot<Get6696c0Fn>(self, 0x7c)(self);
    if (partner != nullptr) {
        return Slot<Word6696c0Fn>(partner, 0x14)(partner);
    }
    return 0u;
}

// 0x00669840, 25 bytes. Slot 6. A null entity goes to the object's own
// slot +0x1C (detach, no stack words), anything else to slot +0x0C with
// the entity (tail jump). Either way eax is what the slot left there.
// Thiscall, `ret 4`.
using Detach669840Fn = unsigned NFS_THISCALL(void* self);
using Attach669840Fn = unsigned NFS_THISCALL(void* self, void* entity);

unsigned NFS_THISCALL AttachEntity_669840(void* self, void* entity) {
    if (entity == nullptr) {
        return Slot<Detach669840Fn>(self, 0x1c)(self);
    }
    return Slot<Attach669840Fn>(self, 0x0c)(self, entity);
}

// 0x00686A50, 17 bytes. Slot 22. The rigid body at +0x4C answers through
// its slot +0x08 (tail jump); without one, 0 (eax is the null pointer, al
// cleared). Thiscall, bare `ret`.
using Simple686a50Fn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL IsRigidBodySimple_686a50(void* self) {
    // self is the subobject at +0x2C: this body is slot 22 of table
    // 0x008AA518, which the constructor 0x00686790 lays at +0x2C.
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    void* const body = physicsObject->field_78;
    if (body == nullptr) {
        return 0u;
    }
    return Slot<Simple686a50Fn>(body, 0x08)(body);
}

// 0x00686A70, 11 bytes. Slot 23. 1 when the object's own slot +0x58
// answers al = 0, else 0 (neg al; sbb; inc). Thiscall, bare `ret`.
using Simple686a70Fn = unsigned char NFS_THISCALL(void* self);

unsigned NFS_THISCALL IsRigidBodyComplex_686a70(void* self) {
    return Slot<Simple686a70Fn>(self, 0x58)(self) == 0u ? 1u : 0u;
}

// 0x00686B20, 14 bytes. Slot 5. The list at +0x7C plus 4, or null.
// Thiscall, bare `ret`.
void* NFS_THISCALL GetAttachments_686b20(void* self) {
    auto* const physicsObject = reinterpret_cast<::nfs::car::PhysicsObject*>(
        static_cast<unsigned char*>(self) - 0x2c);
    auto* const list = reinterpret_cast<unsigned char*>(physicsObject->field_a8);
    if (list == nullptr) {
        return nullptr;
    }
    return list + 4;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669680, nfs::car::GetCausalityTime_669680);
NFS_DIAGNOSTIC_CODE(0x00669680, nfs::car::GetCausalityTime_669680);
NFS_BIND_CODE(0x006696a0, nfs::car::SetCausality_6696a0);
NFS_DIAGNOSTIC_CODE(0x006696a0, nfs::car::SetCausality_6696a0);
NFS_BIND_CODE(0x006696c0, nfs::car::GetCausality_6696c0);
NFS_DIAGNOSTIC_CODE(0x006696c0, nfs::car::GetCausality_6696c0);
NFS_BIND_CODE(0x00669840, nfs::car::AttachEntity_669840);
NFS_DIAGNOSTIC_CODE(0x00669840, nfs::car::AttachEntity_669840);
NFS_BIND_CODE(0x00686a50, nfs::car::IsRigidBodySimple_686a50);
NFS_DIAGNOSTIC_CODE(0x00686a50, nfs::car::IsRigidBodySimple_686a50);
NFS_BIND_CODE(0x00686a70, nfs::car::IsRigidBodyComplex_686a70);
NFS_DIAGNOSTIC_CODE(0x00686a70, nfs::car::IsRigidBodyComplex_686a70);
NFS_BIND_CODE(0x00686b20, nfs::car::GetAttachments_686b20);
NFS_DIAGNOSTIC_CODE(0x00686b20, nfs::car::GetAttachments_686b20);

namespace nfs::car {

void* NFS_THISCALL GetPhysicsAttachmentsFromInterface(void* face) {
    return GetAttachments_686b20(static_cast<char*>(face) - 0x14);
}


unsigned NFS_THISCALL PhysicsObjectWorldIdEntry(const void* face) {
    static_assert(offsetof(PhysicsObject, field_8c) - 0x2c == 0x60);
    const auto* owner = reinterpret_cast<const PhysicsObject*>(
        static_cast<const unsigned char*>(face) - 0x2c);
    return owner->field_8c;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00686bd0, nfs::car::GetPhysicsAttachmentsFromInterface);
NFS_DIAGNOSTIC_CODE(0x00686bd0, nfs::car::GetPhysicsAttachmentsFromInterface);

NFS_BIND_CODE(0x00686af0, nfs::car::PhysicsObjectWorldIdEntry);
NFS_DIAGNOSTIC_CODE(0x00686af0, nfs::car::PhysicsObjectWorldIdEntry);
