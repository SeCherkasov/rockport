#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/physics/smackable_physics_object.h"

#include "core/hook.h"
#include "game/attrib/instances/default_value.h"
#include "game/car/damage/damage_zone_catalog.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/sim/clock.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::car {
namespace {

template <class T>
using CollisionWord [[gnu::may_alias]] = T;

template <class T>
T Read(const void* record, unsigned offset) {
    return *reinterpret_cast<const CollisionWord<T>*>(
        static_cast<const unsigned char*>(record) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(const void* face, unsigned offset) {
    return Read<Fn*>(Read<const void*>(face, 0), offset);
}

SmackablePhysicsObject* Owner(void* face, unsigned offset) {
    return reinterpret_cast<SmackablePhysicsObject*>(
        static_cast<unsigned char*>(face) - offset);
}

using GetObject = void* NFS_THISCALL(void*);
using TestFlag = unsigned char NFS_THISCALL(void*);
using GetWord = unsigned NFS_THISCALL(void*);
using GetScalar = long double NFS_THISCALL(void*);
using PointVelocity = void NFS_THISCALL(void*, void*, float*);
using ApplyPush = void NFS_THISCALL(void*, const float*, void*);
using NotifyContact = void NFS_THISCALL(void*, unsigned, float, unsigned, unsigned);
using FindObject = void*(unsigned);
using NotifyPair = void NFS_THISCALL(void*, void*, void*);
using FindSystem = void* NFS_THISCALL(void*, unsigned);
using ProcessStimulus = void NFS_THISCALL(void*, unsigned, float, void*, int);

} // namespace

// 0x68877A installs the contact face at +C0. The dispatcher at 0x66FEFB
// calls slot +4 of that face with four stack words.
unsigned char NFS_THISCALL SmackablePhysicsObject::HandleContactEntry(
    void* contactFace, const float* normal, void* point, unsigned rawScale, void* other) {
    return Owner(contactFace, offsetof(SmackablePhysicsObject, field_c0))
        ->HandleContact(normal, point, rawScale, other);
}

unsigned char SmackablePhysicsObject::HandleContact(
    const float* normal, void* point, unsigned rawScale, void* other) {
    if ((Slot<TestFlag>(other, 0x20)(other) & 1) == 0) {
        return 0;
    }

    void* const physics = &field_2c;
    void* const body = Slot<GetObject>(physics, 0x54)(physics);
    const float* limit = static_cast<const float*>(::nfs::attrib::GetValuePtr(
        reinterpret_cast<unsigned char*>(this) + 0xd0, 0x360552dau, 0));
    if (limit == nullptr) {
        limit = static_cast<const float*>(attrib::DefaultValuePtr(4));
    }
    const float rawLimit = *limit;
    volatile float roundedLimit = rawLimit;
    if (rawLimit <= NFS_OBJ(sharedFloatZero)) {
        return 0;
    }

    volatile float reach = static_cast<float>(Slot<GetScalar>(other, 0x8)(other) * roundedLimit);
    float velocity[3];
    Slot<PointVelocity>(body, 0x58)(body, point, velocity);
    const long double dot =
        (static_cast<long double>(velocity[2]) * normal[2] +
         static_cast<long double>(velocity[0]) * normal[0]) +
        static_cast<long double>(velocity[1]) * normal[1];
    if (dot < reach) {
        const long double shortfall = reach - dot;
        volatile float along[3];
        along[0] = static_cast<float>(shortfall * normal[0]);
        along[1] = static_cast<float>(shortfall * normal[1]);
        along[2] = static_cast<float>(shortfall * normal[2]);
        // The native entry transports the bits without loading the float before this branch.
        const long double factor =
            Slot<GetScalar>(body, 0x18)(body) / std::bit_cast<float>(rawScale);
        volatile float push[3];
        push[0] = static_cast<float>(along[0] * factor);
        push[1] = static_cast<float>(along[1] * factor);
        push[2] = static_cast<float>(along[2] * factor);
        Slot<ApplyPush>(body, 0x88)(body, const_cast<const float*>(push), point);
    }

    void* const listener = Slot<GetObject>(physics, 0x74)(physics);
    if (listener != nullptr) {
        Slot<NotifyContact>(listener, 0x34)(
            listener, 0xab556d39u, sim::SimulationClock::ElapsedSeconds(), 0, 2);
        if (Slot<TestFlag>(other, 0x1c)(other) != 0) {
            Slot<NotifyContact>(listener, 0x34)(
                listener, 0xffcd8a63u, sim::SimulationClock::ElapsedSeconds(), 0, 2);
        }
    }
    if (Slot<GetWord>(physics, 0x88)(physics) == 0 && Slot<GetWord>(other, 0x14)(other) != 0) {
        void* const found = CodeAt<FindObject>(0x00634f00u)(Slot<GetWord>(other, 0x14)(other));
        if (found != nullptr) {
            Slot<NotifyPair>(found, 0x8)(found, other, physics);
        }
    }
    return 1;
}

// 0x688E72 registers the +BC face installed at 0x6887BD. The impact
// dispatcher at 0x6F7FC0 calls slot 0 with the original record pointer.
void NFS_THISCALL SmackablePhysicsObject::TakeImpactEntry(void* impactFace, const void* record) {
    Owner(impactFace, offsetof(SmackablePhysicsObject, field_bc))->TakeImpact(record);
}

void SmackablePhysicsObject::TakeImpact(const void* record) {
    void* const physics = &field_2c;
    if (Slot<GetObject>(physics, 0x74)(physics) == nullptr) {
        return;
    }

    const float x = Read<float>(record, 0x20);
    const float y = Read<float>(record, 0x24);
    const float z = Read<float>(record, 0x28);
    const float squared = static_cast<float>(
        (static_cast<long double>(x) * x + static_cast<long double>(y) * y) +
        static_cast<long double>(z) * z);
    const long double root = Named<math::SquareRootRawFn>(&math::SquareRootRaw)(squared);
    volatile float length = static_cast<float>(root);
    if (root < NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        return;
    }

    const unsigned pointX = Read<unsigned>(record, 0x0);
    const unsigned pointY = Read<unsigned>(record, 0x4);
    const unsigned pointZ = Read<unsigned>(record, 0x8);
    field_13c = pointX;
    field_140 = pointY;
    field_144 = pointZ;
    const auto owner = reinterpret_cast<unsigned>(field_34);
    field_148 = std::bit_cast<unsigned>(1.0f);

    unsigned vectorOffset;
    unsigned subjectOffset;
    if (Read<unsigned>(record, 0x3c) == owner) {
        vectorOffset = 0x50;
        subjectOffset = 0x4c;
    } else if (Read<unsigned>(record, 0x4c) == owner) {
        vectorOffset = 0x60;
        subjectOffset = 0x3c;
    } else {
        return;
    }

    field_11c = Read<unsigned>(record, vectorOffset);
    field_120 = Read<unsigned>(record, vectorOffset + 4);
    field_124 = Read<unsigned>(record, vectorOffset + 8);
    const int kind = static_cast<int>(Read<unsigned>(record, 0x1c) << 29) >> 29;
    const unsigned strength = Read<unsigned>(record, vectorOffset + 0xc);
    void* const subject = CodeAt<FindObject>(0x0041ad40u)(Read<unsigned>(record, subjectOffset));
    PostImpactSamples(strength, length, kind, subject);
}

// 0x6773B4 and 0x67740B pass impact face minus BC: the complete object.
void NFS_THISCALL SmackablePhysicsObject::PostImpactSamplesEntry(
    SmackablePhysicsObject* object, unsigned strength, float speed, int kind, void* subject) {
    object->PostImpactSamples(strength, speed, kind, subject);
}

void SmackablePhysicsObject::PostImpactSamples(
    unsigned strength, float speed, int kind, void* subject) {
    void* const physics = &field_2c;
    if (Slot<GetObject>(physics, 0x74)(physics) == nullptr) {
        return;
    }

    if (kind == 1 && subject != nullptr) {
        const float value = std::bit_cast<float>(strength) * NFS_OBJ(rdata_008A94B4);
        SendImpactStimuli(0xd59062c8u, value);
        if (Slot<TestFlag>(subject, 0x24)(subject) != 0) {
            SendImpactStimuli(0x2f698829u, value);
        }
        if (Slot<GetWord>(subject, 0x4)(subject) == 1) {
            SendImpactStimuli(0x80b88c1du, value);
        }
    } else if (kind == 2) {
        SendImpactStimuli(0x7ebe81c0u, speed * NFS_OBJ(rdata_008A94B4));
    } else if (kind == 3) {
        SendImpactStimuli(0x2bf74e61u, speed * NFS_OBJ(earlySharedFloat0p1));
    }
}

void NFS_THISCALL SmackablePhysicsObject::SendImpactStimuliEntry(
    SmackablePhysicsObject* object, unsigned key, float strength) {
    object->SendImpactStimuli(key, strength);
}

void SmackablePhysicsObject::SendImpactStimuli(unsigned key, float strength) {
    volatile float time = sim::SimulationClock::ElapsedSeconds();
    void* const physics = &field_2c;
    void* const sequencer = Slot<GetObject>(physics, 0x74)(physics);
    if (sequencer == nullptr) {
        return;
    }
    void* const system = Slot<FindSystem>(sequencer, 0x28)(sequencer, key);
    if (system == nullptr) {
        return;
    }

    const float one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    const float zero = NFS_OBJ(sharedFloatZero);
    // Unordered strength selects the upper limit, just like the original x87 test.
    const long double level = strength < one ? (zero > strength ? zero : strength) : one;
    const unsigned count = static_cast<unsigned>(
        math::IntegerConversion::ToInt32(level * NFS_OBJ(sharedFloat6))) + 1u;
    for (unsigned index = 0; index < count; ++index) {
        unsigned slot;
        const unsigned stimulus = *DamageZoneCatalog::ReadImpactStimulus(&slot, index);
        CodeAt<ProcessStimulus>(0x00645a40u)(system, stimulus, time, &field_c8, 2);
    }
}

unsigned NFS_THISCALL SmackablePhysicsObject::QueryRenderMember(void* face) {
    // The render table at +0xb4 reaches the borrowed member at +0x104.
    const auto* const self = Owner(face, offsetof(SmackablePhysicsObject, field_b4));
    void* const member = self->field_104;
    return member != nullptr ? Slot<GetWord>(member, 0x2c)(member) : 0u;
}

long double NFS_THISCALL SmackablePhysicsObject::MeasureRenderMember(void* face) {
    const auto* const self = Owner(face, offsetof(SmackablePhysicsObject, field_b4));
    void* const member = self->field_104;
    if (member != nullptr) {
        return Slot<GetScalar>(member, 0x30)(member);
    }
    return NFS_OBJ(sharedFloatZero);
}
} // namespace nfs::car

NFS_BIND_CODE(0x00669f00, nfs::car::SmackablePhysicsObject::QueryRenderMember);
NFS_DIAGNOSTIC_CODE(0x00669f00, nfs::car::SmackablePhysicsObject::QueryRenderMember);
NFS_BIND_CODE(0x00669f30, nfs::car::SmackablePhysicsObject::MeasureRenderMember);
NFS_DIAGNOSTIC_CODE(0x00669f30, nfs::car::SmackablePhysicsObject::MeasureRenderMember);
NFS_BIND_CODE(0x00677100, nfs::car::SmackablePhysicsObject::HandleContactEntry);
NFS_DIAGNOSTIC_CODE(0x00677100, nfs::car::SmackablePhysicsObject::HandleContactEntry);
NFS_BIND_CODE(0x006772c0, nfs::car::SmackablePhysicsObject::TakeImpactEntry);
NFS_DIAGNOSTIC_CODE(0x006772c0, nfs::car::SmackablePhysicsObject::TakeImpactEntry);
NFS_BIND_CODE(0x00669e30, nfs::car::SmackablePhysicsObject::PostImpactSamplesEntry);
NFS_DIAGNOSTIC_CODE(0x00669e30, nfs::car::SmackablePhysicsObject::PostImpactSamplesEntry);
NFS_BIND_CODE(0x00669d70, nfs::car::SmackablePhysicsObject::SendImpactStimuliEntry);
NFS_DIAGNOSTIC_CODE(0x00669d70, nfs::car::SmackablePhysicsObject::SendImpactStimuliEntry);
