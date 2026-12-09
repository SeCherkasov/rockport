#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/physics/rigidbody.h"
#include "game/sim/clock.h"
#include "game/sim/registered_interface.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/collidewatch.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/physics/body_vector_words.h"
#include "game/car/physics/collision_frame.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float Clamp_401d70(float value, float low, float high);;
using Clamp_401d70Fn = float(float value, float low, float high);;
}  // namespace nfs::math


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// RBVehicle, zPhysicsBehaviors.obj.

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



}  // namespace nfs::car

// 0x0069ABF0, 790 bytes, thiscall -- `ret 0xc` at 0x0069AF03, the object in
// ecx (`mov ebp,ecx` at 0x0069AC06) and three stack words: the owner read as
// `mov ebx,[esp+0x2c]` at 0x0069ABF8, the sample read as `mov eax,[esp+0x2c]`
// at 0x0069ABF3 and the placement read as `mov esi,[esp+0x3c]` at 0x0069ABFE.
//
// Slot 14 of four vtables -- 0x008AC938, 0x008AD230, 0x008ACBA8 and
// 0x008ACDE0 -- and the last two of those hold 0x0069B330 and 0x0069B670,
// which are nothing but this body plus one extra test.
//
// It settles the placement of the third argument. The kind the owner's
// sub-object at +0x48 answers (slot +0x10) picks one of three ways; whatever
// the way decided, the tail always publishes the direction scaled by the
// object's own +0x16C and the position offset by its +0x160 triple.
//
// The subsystem is not proved and the file says so. The four vtables it
// stands in are shared with bodies of ours that live in msvc/ (0x006B9590,
// 0x00406600, 0x00410520, 0x0068BA20, 0x006A7650, 0x006B7D60, 0x006B7C60) and
// in unknown/ (0x0069AF10, 0x0069AB90, 0x0069AB60, 0x0069B030, 0x0069AF50,
// 0x00699F30); msvc/ is one of the four measured concentrators and its verdict
// is not evidence, and unknown/ is debt rather than a subsystem. Of the
// callees only 0x00696180 sits in a named directory (attrib/), and it is a
// leaf that reads one attribute byte. So unknown/ it is.
//
// The comparisons are all `fnstsw`/`test ah,0x41` with `jne` over the skipped
// block: mask 0x41 takes C3 and C0, both of which are clear only on "greater",
// so each of them is a plain `>` and an unordered pair takes the same way as
// "less" -- which is what `>` does in C++ as well.
//
// 0x0089096C is one, 0x00890968 is nought, 0x00890F14 is 0.125 and
// 0x008AABE0 is 1e-6. 0x004040E0 is a code address used as a key: the two
// bytes there are `mov eax,0x4040e0`, the original pushes it as an immediate
// and never calls through it, so it is written here as an immediate too.
//

namespace nfs::car {
namespace {

// The original keeps this quotient on the register stack across three
// multiplications (`fld st(0)` at 0x0069AE81 and `fld st(1)` at 0x0069AE89),
// so it is never rounded on the way. Naming the type is not enough to keep a
// float expression wide; widening the first operand is.
inline long double Wide(float value) { return value; }

// A real vtable: the table is read out of the object's first word and the
// object goes to the callee in ecx.

using KindFn = int NFS_THISCALL(void*);      // +0x10 of the owner's +0x48
using ChildFn = void* NFS_THISCALL(void*);   // +0x04 of the same
using ReadyFn = bool NFS_THISCALL(void*);    // +0x24
using GateFn = bool NFS_THISCALL(void*);     // +0xbc of the object at +0x138
using LevelFn = int NFS_THISCALL(void*);     // +0x4c
using AnchorFn = void* NFS_THISCALL(void*);  // +0x20
using BusyFn = bool NFS_THISCALL(void*);     // +0x34 of the owner's +0x60
using StateFn = int NFS_THISCALL(void*);     // +0x58
using HolderFn = void* NFS_THISCALL(void*);  // +0x44

// 0x0040E4E0, thiscall, `ret 0x4`: writes what it found through the pointer
// and answers whether it found anything.
using ResolveFn = bool NFS_THISCALL(void*, void**);
// 0x005D59F0, thiscall, `ret 0x4`: the lookup by code-address key.
using LookupFn = void* NFS_THISCALL(void*, const void*);
// 0x00696180, thiscall, `ret 0x8`: one attribute byte through a cursor.
using ReadByteFn = bool NFS_THISCALL(void*, unsigned char*, int);
// 0x00401D70, cdecl: max(low, min(value, high)), and the answer is whatever
// `fld` left in st(0) -- eighty bits, not thirty-two.
using ClampFn = float(float, float, float);
// 0x00444E80, cdecl: out[i] = scale * source[i], and the answer is out.
using ScaleFn = float*(float*, const float*, float);

}  // namespace

void NFS_THISCALL RBVehicle_ModifyCollision(void* self, void* owner, void* sample,
                                         void* placement) {
    auto* const rbvehicle = static_cast<::nfs::car::RBVehicle*>(self);
    static_cast<RigidBody*>(self)->PublishCollisionState(
        owner, *static_cast<CollisionFrame*>(placement));

    void* const track = &At<unsigned char>(owner, 0x48);
    const int kind = Slot<KindFn>(track, 0x10)(track);

    void* const gate = At<void*>(self, 0x138);
    bool mark = Slot<GateFn>(gate, 0xbc)(gate);

    if (!mark) {
        if (kind == 1) {
            // 0x0069AC3F: this one asks the object's OWN +0x48, not the
            // owner's -- `lea ebx,[ebp+0x48]`, and ebx stops being the owner
            // from here on.
            void* const own = &rbvehicle->field_48;
            void* const child = Slot<ChildFn>(own, 0x4)(own);
            if (Slot<ReadyFn>(child, 0x24)(child)) {
                void* const watcher = At<void*>(self, 0x13c);
                if (watcher != nullptr &&
                    Slot<LevelFn>(watcher, 0x4c)(watcher) > 2) {
                    void* resolved = nullptr;
                    void* const source = Slot<ChildFn>(track, 0x4)(track);
                    if (::nfs::CodeAt<ResolveFn>(0x0040e4e0u)(source, &resolved) &&
                        Slot<LevelFn>(resolved, 0x4c)(resolved) > 2) {
                        float place[3];
                        place[0] = At<float>(placement, 0x8c);
                        place[1] = At<float>(placement, 0x90);
                        place[2] = At<float>(placement, 0x94);
                        const float* const anchor =
                            static_cast<const float*>(Slot<AnchorFn>(own, 0x20)(own));
                        // Only the middle component moves; the other two keep
                        // the position they were copied from.
                        place[1] = At<float>(sample, 0x4) - anchor[1] -
                                   Global<const float>(NFS_AT(earlySharedFloatOneEighth));
                        static_cast<CollisionFrame*>(placement)->SetLocalCenter(place);
                    }
                }
            } else if (rbvehicle->field_184 != nullptr) {
                void* const holder = Slot<ChildFn>(track, 0x4)(track);
                void* const found = ::nfs::CodeAt<LookupFn>(0x005d59f0u)(
                    At<void*>(holder, 0x4),
                    CodeAddress<const void*>(0x004040e0u));
                if (found != nullptr) {
                    const int state = Slot<StateFn>(found, 0x58)(found);
                    if (state == 3 || state == 0) {
                        const float* const record = RBVehicle::ChooseReactionEntry(
                            rbvehicle, static_cast<const float*>(sample));

                        At<float>(placement, 0x10c) =
                            static_cast<float>(::nfs::Named<::nfs::math::Clamp_401d70Fn>(&::nfs::math::Clamp_401d70)(
                                record[0] + At<float>(placement, 0x10c), 0.0f,
                                1.0f));

                        if (record[3] > Global<const float>(NFS_AT(sharedFloatZero))) {
                            float scaled[3];
                            static_cast<CollisionFrame*>(placement)->SetInertiaScale(
                                ::nfs::CodeAt<ScaleFn>(0x00444e80u)(
                                    scaled, &At<float>(placement, 0x80),
                                    record[3]));
                            static_cast<CollisionFrame*>(placement)->SetMass(
                                At<float>(placement, 0xd0) * record[3]);
                        }

                        float place[3];
                        place[0] = At<float>(placement, 0x8c);
                        place[1] = At<float>(placement, 0x90) + record[1];
                        place[2] = At<float>(placement, 0x94) + record[2];
                        static_cast<CollisionFrame*>(placement)->SetLocalCenter(place);
                    }
                }
            }
        } else if (kind == 2) {
            void* const busy = &At<unsigned char>(owner, 0x60);
            if (!Slot<BusyFn>(busy, 0x34)(busy)) {
                // The original spills the zero it has just tested into the
                // slot the second argument came in on and hands that slot to
                // the reader; here it is a local of its own.
                unsigned char flag = 0;
                void* const child = Slot<ChildFn>(track, 0x4)(track);
                void* const holder = Slot<HolderFn>(child, 0x44)(child);
                if (::nfs::CodeAt<ReadByteFn>(0x00696180u)(holder, &flag, 0) &&
                    flag != 0) {
                    mark = true;
                }
            }
        }
    }

    if (mark) {
        At<unsigned char>(placement, 0xc8) = 1;
        At<unsigned>(placement, 0xcc) = 0u;
    }

    if (At<float>(self, 0x16c) > Global<const float>(NFS_AT(sharedVehicleAndMathEpsilon)) &&
        At<unsigned char>(placement, 0xc8) == 0) {
        // 0x0069AE5E: nought when the span is not above nought, and the
        // multiplication by +0x16C happens on either arm, so a span of nought
        // gives 0.0 * t rather than a bare nought.
        const float span = At<float>(placement, 0xd0);
        const long double factor =
            span > Global<const float>(NFS_AT(sharedFloatZero))
                ? Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) / span
                : Wide(Global<const float>(NFS_AT(sharedFloatZero)));
        const long double scale = factor * Wide(At<float>(self, 0x16c));

        float aim[3];
        aim[2] = static_cast<float>(scale * At<float>(placement, 0x88));
        aim[0] = static_cast<float>(scale * At<float>(placement, 0x80));
        aim[1] = static_cast<float>(scale * At<float>(placement, 0x84));
        static_cast<CollisionFrame*>(placement)->SetInertiaScale(aim);
        static_cast<CollisionFrame*>(placement)->SetMass(At<float>(self, 0x16c));
    }

    float place[3];
    place[0] = rbvehicle->field_160 + At<float>(placement, 0x8c);
    place[1] = At<float>(placement, 0x90) + rbvehicle->field_164;
    place[2] = At<float>(placement, 0x94) + rbvehicle->field_168;
    static_cast<CollisionFrame*>(placement)->SetLocalCenter(place);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006A77A0, 34 bytes. The two words go on in order to 0x006A6FB0
// (thiscall, `ret 0x8`) on the same object, then +0x10C is cleared.
// thiscall, `ret 0x8`.
void NFS_THISCALL Place_6a77a0(void* self, void* subject,
                               const unsigned* vector) {
    auto* const rbvehicle = static_cast<::nfs::car::RBVehicle*>(self);
    RigidBody::PlaceObjectFromMotion(self, subject, vector);
    rbvehicle->field_10c = 0u;
}

}  // namespace nfs::car

namespace nfs::car {
void NFS_THISCALL RBVehicle::EnableObjectCollisionsEntry(void*, unsigned) {
    // All five body variants publish the same field relative to this face.
    constexpr auto offset = offsetof(RBVehicle, objectCollisionsEnabled)
                            - offsetof(RBVehicle, listenerTable);
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offset) : "eax", "memory");
}

unsigned NFS_THISCALL SetVehiclePlacementOffset(sim::RegisteredInterface* listener,
                                                const unsigned* source) {
    constexpr auto faceOffset = offsetof(RBVehicle, listenerTable);
    static_assert(offsetof(RBVehicle, placementOffset) - faceOffset == 0x30);
    auto* const owner = reinterpret_cast<RBVehicle*>(
        reinterpret_cast<unsigned char*>(listener) - faceOffset);
    return CopyBodyVectorWords(owner->placementOffset, source).last;
}

unsigned NFS_THISCALL SetPenetrationSource(sim::RegisteredInterface* listener,
                                          unsigned source, unsigned countdownBits) {
    constexpr auto faceOffset = offsetof(RBVehicle, listenerTable);
    static_assert(offsetof(RBVehicle, penetrationSourceWord) - faceOffset == 0x44);
    static_assert(offsetof(RBVehicle, field_178) - faceOffset == 0x48);
    auto& owner = *reinterpret_cast<RBVehicle*>(
        reinterpret_cast<unsigned char*>(listener) - faceOffset);
    using Word = unsigned __attribute__((may_alias));
    asm volatile("" : "+r"(source), "+r"(countdownBits) : : "memory");
    static_cast<volatile unsigned&>(owner.penetrationSourceWord) = source;
    *reinterpret_cast<volatile Word*>(&owner.field_178) = countdownBits;
    return source;
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadPenetrationSourceWord(const sim::RegisteredInterface* listener) {
    constexpr auto offset = offsetof(RBVehicle, penetrationSourceWord) - offsetof(RBVehicle, listenerTable);
    static_assert(offset == 0x44);
    // Each vehicle body variant shares this field relative to its listener.
    unsigned source;
    __builtin_memcpy(&source, reinterpret_cast<const unsigned char*>(listener) + offset, sizeof source);
    return source;
}

// 0x006B7CE0, 36 bytes. With nothing at +0x174 the answer is true;
// otherwise the simulation time (0x006E8DE0, cdecl, `fld` answer) is
// stored at +0x17C and the answer is false. The stack word is not read.
// thiscall, `ret 0x4`.
using Penetrate6b7ce0TimeFn = float();

bool NFS_THISCALL Penetrate_6b7ce0(void* self, unsigned /*unused*/) {
    auto* const obj = static_cast<RBVehicle*>(self);
    if (obj->penetrationSourceWord == 0) {
        return true;
    }
    obj->field_17c = ::nfs::sim::SimulationClock::ElapsedSeconds();
    return false;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069abf0, nfs::car::RBVehicle_ModifyCollision);
NFS_BIND_CODE(0x006b7ca0, nfs::car::RBVehicle::EnableObjectCollisionsEntry);
NFS_DIAGNOSTIC_CODE(0x006b7ca0, nfs::car::RBVehicle::EnableObjectCollisionsEntry);
NFS_DIAGNOSTIC_CODE(0x0069abf0, nfs::car::RBVehicle_ModifyCollision);
NFS_BIND_CODE(0x0069b6b0, nfs::car::RBVehicle_ModifyCollision);
NFS_DIAGNOSTIC_CODE(0x0069b6b0, nfs::car::RBVehicle_ModifyCollision);
NFS_BIND_CODE(0x006a77a0, nfs::car::Place_6a77a0);
NFS_DIAGNOSTIC_CODE(0x006a77a0, nfs::car::Place_6a77a0);
NFS_BIND_CODE(0x006b7ce0, nfs::car::Penetrate_6b7ce0);
NFS_DIAGNOSTIC_CODE(0x006b7ce0, nfs::car::Penetrate_6b7ce0);

namespace nfs::car {
// 0x0069B330 and 0x0069B670, 54 bytes each (vtables 0x008ACBA8 and
// 0x008ACDE0, slot 14), byte-for-byte copies. RBVehicle::ModifyCollision
// 0x0069ABF0 (thiscall, `ret 0xc`, this passed through in ecx) with the
// three words, then, when slot +0x34 of the interface +0x60 of the other
// body answers true, clears the byte +0xC8 and the word +0xCC of the
// placement. thiscall, `ret 0xc`.
using Modify69b330Fn = void NFS_THISCALL(void* self, void* other,
                                         void* sample, void* placement);
using Modify69b330TestFn = bool NFS_THISCALL(void* self);

static inline void ModifyBody_69b330(void* self, void* other, void* sample,
                                     void* placement) {
    ::nfs::Named<Modify69b330Fn>(&::nfs::car::RBVehicle_ModifyCollision)(self, other, sample, placement);
    void* const iface = &At<unsigned char>(other, 0x60);
    if (Slot<Modify69b330TestFn>(iface, 0x34)(iface)) {
        At<unsigned char>(placement, 0xc8) = 0;
        At<unsigned>(placement, 0xcc) = 0;
    }
}

void NFS_THISCALL ModifyCollision_69b330(void* self, void* other,
                                         void* sample, void* placement) {
    ModifyBody_69b330(self, other, sample, placement);
}

void NFS_THISCALL ModifyCollision_69b670(void* self, void* other,
                                         void* sample, void* placement) {
    ModifyBody_69b330(self, other, sample, placement);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069b330, nfs::car::ModifyCollision_69b330);
NFS_DIAGNOSTIC_CODE(0x0069b330, nfs::car::ModifyCollision_69b330);
NFS_BIND_CODE(0x0069b670, nfs::car::ModifyCollision_69b670);
NFS_DIAGNOSTIC_CODE(0x0069b670, nfs::car::ModifyCollision_69b670);

NFS_BIND_CODE(0x006b7cb0, nfs::car::SetPenetrationSource);
NFS_DIAGNOSTIC_CODE(0x006b7cb0, nfs::car::SetPenetrationSource);
NFS_BIND_CODE(0x006b7cd0, nfs::car::ReadPenetrationSourceWord);
NFS_DIAGNOSTIC_CODE(0x006b7cd0, nfs::car::ReadPenetrationSourceWord);

NFS_BIND_CODE(0x006b7c70, nfs::car::SetVehiclePlacementOffset);
NFS_DIAGNOSTIC_CODE(0x006b7c70, nfs::car::SetVehiclePlacementOffset);
