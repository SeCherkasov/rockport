#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// HandleContact, zPhysics.obj.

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

// 0x00676E20, 417 bytes. Contact handler in slot 2 of the table 0x008AA810,
// entered on the subobject 0x90 into its owner; a near-twin of 0x00677100
// with its own order. The other's flags (slot +0x20) need bit 0x2; when
// the owner's slot +0x24 answers and bit 0x4 is clear the contact is
// refused. When the owner's slot +0x88 answers 0 and the other's slot
// +0x14 names something 0x00634F00 (cdecl) finds, that object's slot +0x8
// hears the other and the owner (null for a null whole at -0xBC). The
// limit is [0x008A9A20] over the body's slot +0x18 (body from slot +0x54,
// rounded into the fourth argument's slot) times the other's slot +0x8,
// rounded again; the body's velocity at the second word (slot +0x58) is
// dotted with the normal (x, y, z order) and, strictly below the limit
// (0x00676F0D: mask 0x5 + jp), the shortfall along the normal (each axis
// rounded) times slot +0x18 over the third word (wide) goes to slot +0x88
// with the second word, each axis rounded. The listener at +0x54, when
// there is one, is told slot +0x34 with 0xAB556D39 and Sim::GetTime
// (0x006E8DE0), and with 0xFFCD8A63 when the other's slot +0x1C answers.
// Thiscall, four words, `ret 0x10`; answers 1 unless refused.
using Contact676e20FlagsFn = unsigned NFS_THISCALL(void* self);
using Contact676e20TestFn = unsigned char NFS_THISCALL(void* self);
using Contact676e20GetFn = void* NFS_THISCALL(void* self);
using Contact676e20ValueFn = long double NFS_THISCALL(void* self);
using Contact676e20VelocityFn = void NFS_THISCALL(void* self, void* at,
                                                  float* out);
using Contact676e20ApplyFn = void NFS_THISCALL(void* self, const float* push,
                                               void* at);
using Contact676e20ClockFn = float();
using Contact676e20TellFn = void NFS_THISCALL(void* self, unsigned key,
                                              float time, unsigned zero,
                                              unsigned two);
using Contact676e20CountFn = unsigned NFS_THISCALL(void* self);
using Contact676e20FindFn = void*(unsigned key);
using Contact676e20HearFn = void NFS_THISCALL(void* self, void* other,
                                              void* us);

unsigned char NFS_THISCALL HandleContact_676e20(void* self,
                                                const float* normal,
                                                void* at, float scale,
                                                void* other) {
    unsigned char* const here = static_cast<unsigned char*>(self);
    const unsigned flags = Slot<Contact676e20FlagsFn>(other, 0x20)(other);
    if ((flags & 2u) == 0) {
        return 0;
    }
    void* const object = here - 0x90;
    if (Slot<Contact676e20TestFn>(object, 0x24)(object) != 0 &&
        (flags & 4u) == 0) {
        return 0;
    }
    if (Slot<Contact676e20CountFn>(object, 0x88)(object) == 0 &&
        Slot<Contact676e20CountFn>(other, 0x14)(other) != 0) {
        void* const found = CodeAt<Contact676e20FindFn>(0x00634f00u)(
            Slot<Contact676e20CountFn>(other, 0x14)(other));
        if (found != nullptr) {
            void* const whole = here - 0xbc;
            Slot<Contact676e20HearFn>(found, 0x8)(
                found, other, whole != nullptr ? object : nullptr);
        }
    }
    void* const body = Slot<Contact676e20GetFn>(object, 0x54)(object);
    volatile float inverse = static_cast<float>(
        NFS_OBJ(rdata_008A9A20) /
        Slot<Contact676e20ValueFn>(body, 0x18)(body));
    volatile float reach = static_cast<float>(
        Slot<Contact676e20ValueFn>(other, 0x8)(other) * inverse);
    float velocity[3];
    Slot<Contact676e20VelocityFn>(body, 0x58)(body, at, velocity);
    const long double dot =
        (static_cast<long double>(velocity[0]) * normal[0] +
         static_cast<long double>(velocity[1]) * normal[1]) +
        static_cast<long double>(velocity[2]) * normal[2];
    // 0x00676F0D: mask 0x5 + jp, pushes only when strictly below.
    if (dot < reach) {
        const long double shortfall = reach - dot;
        volatile float along[3];
        along[0] = static_cast<float>(shortfall * normal[0]);
        along[1] = static_cast<float>(shortfall * normal[1]);
        along[2] = static_cast<float>(shortfall * normal[2]);
        const long double factor =
            Slot<Contact676e20ValueFn>(body, 0x18)(body) / scale;
        volatile float push[3];
        push[0] = static_cast<float>(along[0] * factor);
        push[1] = static_cast<float>(along[1] * factor);
        push[2] = static_cast<float>(along[2] * factor);
        Slot<Contact676e20ApplyFn>(body, 0x88)(
            body, const_cast<const float*>(push), at);
    }
    if (At<void*>(here, 0x54) != nullptr) {
        void* listener = At<void*>(here, 0x54);
        Slot<Contact676e20TellFn>(listener, 0x34)(
            listener, 0xab556d39u,
            ::nfs::sim::SimulationClock::ElapsedSeconds(), 0, 2);
        if (Slot<Contact676e20TestFn>(other, 0x1c)(other) != 0) {
            listener = At<void*>(here, 0x54);
            Slot<Contact676e20TellFn>(listener, 0x34)(
                listener, 0xffcd8a63u,
                ::nfs::sim::SimulationClock::ElapsedSeconds(), 0, 2);
        }
    }
    return 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00676e20, nfs::car::HandleContact_676e20);
NFS_DIAGNOSTIC_CODE(0x00676e20, nfs::car::HandleContact_676e20);
