#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/wheel.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/legacy/class_008ab110.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);;
using TransformVector_401670Fn = void(const void* vector, const void* matrix, void* out);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
unsigned char NFS_THISCALL InitPosition_671730(void* self, void* body, unsigned tag);
}  // namespace nfs::car
namespace nfs::math {
void NFS_THISCALL Destroy_653c30(void* self);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep01 {
}  // namespace nfs::sweep01



// Bodies of zPhysicsBehaviors.obj that have no file of their own yet.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


// 0x0068B870, 56 bytes. Rotates the vector at +0x28 by the matrix at
// +0x70 of the argument into +0x38 (UMath::Rotate 0x00401670, cdecl,
// three words) and adds the argument's +0x10..+0x18 to it, each sum
// stored as a float. thiscall, `ret 0x4`.
using Place68b870RotateFn = void(void* vector, void* matrix, void* out);

void NFS_THISCALL Place_68b870(void* self, void* frame) {
    float* const out = &At<float>(self, 0x38);
    ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(&At<unsigned char>(self, 0x28),
                                             &At<unsigned char>(frame, 0x70),
                                             out);
    out[0] = At<float>(frame, 0x10) + out[0];
    out[1] = At<float>(frame, 0x14) + out[1];
    out[2] = At<float>(frame, 0x18) + out[2];
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0068BAF0, 55 bytes. Four own slots in a row, each thiscall with one
// word: +0x5C with the second argument, +0x70 with the first, then +0x64
// and +0x60 with the constant at 0x008A2FB4 (vtable 0x008AC448 slot 102).
// thiscall, `ret 0x8`.
using Set68baf0Fn = void NFS_THISCALL(void* self, const void* value);

void NFS_THISCALL SetState_68baf0(void* self, const void* first,
                                  const void* second) {
    Slot<Set68baf0Fn>(self, 0x5c)(self, second);
    Slot<Set68baf0Fn>(self, 0x70)(self, first);
    Slot<Set68baf0Fn>(self, 0x64)(self,
                                  ::nfs::math::vectorConstants.zeroVector);
    Slot<Set68baf0Fn>(self, 0x60)(self,
                                  ::nfs::math::vectorConstants.zeroVector);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0068C2E0, 114 bytes. Constructor: vtable 0x008AB110, +0x4 the hash of
// the name (bStringHash 0x00460BF0, cdecl), +0x8..+0x14 the next four
// stack words in order and the byte +0x18 the low byte of the sixth. The
// caller 0x006BBC70 builds it on its frame (`call 0x68c2e0` at 0x006BBDFE).
// Answers this. Thiscall, `ret 0x18`; FuncInfo 0x008DF320.
using Hash68c2e0Fn = unsigned(const char* text);

void* NFS_THISCALL Construct_68c2e0(void* self, const char* name,
                                    unsigned first, unsigned second,
                                    unsigned third, unsigned fourth,
                                    unsigned flag) {
    auto* const obj = static_cast<::nfs::car::Class_008AB110*>(self);
    obj->field_0 = NFS_AT(rdata_008AAF88, 0x188);
    const unsigned hash = ::nfs::Named<Hash68c2e0Fn>(&::nfs::str::Hash)(name);
    obj->field_8 = first;
    obj->field_4 = hash;
    obj->field_c = second;
    obj->field_14 = fourth;
    obj->field_10 = third;
    obj->field_18 = static_cast<unsigned char>(flag);
    return self;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The word `back` bytes below `base`: the body is entered on a subobject.
void* Below(void* base, unsigned back) {
    return *reinterpret_cast<void**>(static_cast<unsigned char*>(base) -
                                     back);
}

}  // namespace

// 0x0068D540, 160 bytes. Oversteer factor of a chassis entered on its
// subobject: zero unless the reading of slot +0x90 on the part at -0x4 is
// above 0.0 and the speed (slot +0x2C of what slot +0x54 of the body at
// -0x18 gives) is above 1.0; else half the sum of wheel slips 3 and 2
// (own slot +0x38, thiscall with one word, `ret 0x4` at 0x006A9501),
// made non-negative, over the speed and capped at 1.0. Thiscall, no stack
// words, bare `ret`; the answer stays wide in st(0).
using Oversteer68d540PartFn = void* NFS_THISCALL(void* self);
using Oversteer68d540WideFn = long double NFS_THISCALL(void* self);
using Oversteer68d540SlipFn = long double NFS_THISCALL(void* self, int wheel);

long double NFS_THISCALL Oversteer_68d540(void* self) {
    void* const body = Below(self, 0x18);
    void* const part = Slot<Oversteer68d540PartFn>(body, 0x54)(body);
    // fstp at 0x0068D555.
    volatile float speedSlot = Slot<Oversteer68d540WideFn>(part, 0x2c)(part);
    void* const other = Below(self, 0x4);
    const long double reading =
        Slot<Oversteer68d540WideFn>(other, 0x90)(other);
    // 0x0068D56C: mask 0x41 + jne, on only when strictly greater.
    if (!(reading > NFS_OBJ(sharedFloatZero))) {
        return 0.0L;
    }
    const float speed = speedSlot;
    // 0x0068D57D: mask 0x41 + jne, the same.
    if (!(speed > NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return 0.0L;
    }
    // fstp at 0x0068D593.
    volatile float rearSlot = Slot<Oversteer68d540SlipFn>(self, 0x38)(self, 3);
    const long double front = Slot<Oversteer68d540SlipFn>(self, 0x38)(self, 2);
    long double factor = (front + rearSlot) * NFS_OBJ(sharedGeneralHalf);
    // 0x0068D5AA: mask 0x5 + jp skips fchs unless less; NaN skips.
    if (factor < NFS_OBJ(sharedFloatZero)) {
        factor = -factor;
    }
    factor = factor / speed;
    // 0x0068D5BD: mask 0x5 + jnp keeps it only when less; NaN takes 1.0.
    if (!(factor < NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        factor = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    return factor;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0068E490, 77 bytes. Tears down the two average windows at +0x50 and
// +0x18 (0x00653C30, thiscall), in that order. The EH frame only unwinds.
// thiscall with no stack words, `ret`.
using Destroy68e490Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Destroy_68e490(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    ::nfs::Named<Destroy68e490Fn>(&::nfs::math::Destroy_653c30)(at + 0x50);
    ::nfs::Named<Destroy68e490Fn>(&::nfs::math::Destroy_653c30)(at + 0x18);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0068E800, 478 bytes. SuspensionRacer::Reset, the near-twin of
// 0x006916F0 with the wheels at +0x1B4 and their tag at +0xC4: +0xF8 is
// cleared first; each wheel i below the part's count (slot +0x8 of +0x4C,
// asked each round) is reset (0x00671460) and placed (InitPosition
// 0x00671730, thiscall, `ret 0x8`, answer in al). A placed wheel's dot with
// the body's up axis (z, y, x order, `fst` at 0x0068E897) picks the factor:
// 0x0089096C unless the wide dot is strictly below it (mask 0x5 + jp,
// 0x0068E8A6); below it, zero when 0x00890968 is strictly above the rounded
// dot (mask 0x41 + jne, 0x0068E8BB), else the rounded dot. Slot +0x64 of
// the part times the factor plus +0x48, kept wide, goes rounded to +0x78
// and counts the wheel only when strictly above 0x00890968 (mask 0x5 + jp
// at 0x0068E8ED, then mask 0x41 + jne at 0x0068E8D1 and 0x0068E90F; NaN
// and zero both land on the zero store); otherwise +0x78 takes 0x00890968.
// The count goes to +0xFC, then the steering and averaging state is reset
// (AverageWindow::Reset 0x00653CA0, thiscall, `ret 0x4`, on +0x134 and
// +0x16C). Thiscall, no stack words, bare `ret`.
using Reset68e800BodyFn = void* NFS_THISCALL(void* self);
using Reset68e800FillFn = void NFS_THISCALL(void* body, float* out);
using Reset68e800CountFn = unsigned NFS_THISCALL(void* part);
using Reset68e800PlaceFn = unsigned char NFS_THISCALL(void* wheel,
                                                      void* body,
                                                      unsigned tag);
using Reset68e800HeightFn = long double NFS_THISCALL(void* part,
                                                     unsigned wheel);
using Reset68e800WindowFn = void NFS_THISCALL(void* self, unsigned value);

void NFS_THISCALL Reset_68e800(void* self) {
    auto* const racer = static_cast<::nfs::car::SuspensionRacer*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const holder = racer->field_34;
    void* const body = Slot<Reset68e800BodyFn>(holder, 0x54)(holder);
    float up[3];
    Slot<Reset68e800FillFn>(body, 0x3c)(body, up);
    void* const part = at + 0x4c;
    At<unsigned>(at, 0xf8) = 0;
    int grounded = 0;
    void** wheels = reinterpret_cast<void**>(at + 0x1b4);
    for (unsigned i = 0; i < Slot<Reset68e800CountFn>(part, 0x8)(part);
         ++i) {
        void* const wheel = *wheels;
        static_cast<Wheel*>(wheel)->ResetContactState();
        if (::nfs::Named<Reset68e800PlaceFn>(&::nfs::car::InitPosition_671730)(
                wheel, body, At<unsigned>(wheel, 0xc4)) != 0) {
            const long double dot =
                static_cast<long double>(up[2]) * At<float>(wheel, 0x44) +
                static_cast<long double>(up[1]) * At<float>(wheel, 0x40) +
                static_cast<long double>(up[0]) * At<float>(wheel, 0x3c);
            volatile float rounded = static_cast<float>(dot);
            volatile float factor;
            if (dot < NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
                if (NFS_OBJ(sharedFloatZero) > rounded) {
                    factor = 0.0f;
                } else {
                    factor = rounded;
                }
            } else {
                factor = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
            }
            const long double height =
                Slot<Reset68e800HeightFn>(part, 0x64)(part, i) * factor +
                At<float>(wheel, 0x48);
            if (height > NFS_OBJ(sharedFloatZero)) {
                At<float>(wheel, 0x78) = static_cast<float>(height);
                ++grounded;
            } else {
                At<float>(wheel, 0x78) = NFS_OBJ(sharedFloatZero);
            }
        }
        ++wheels;
    }
    At<int>(at, 0xfc) = grounded;
    At<unsigned>(at, 0x11c) = 0;
    racer->field_124 = 0;
    racer->field_120 = 0;
    // 45.0f and 1.0f go in as the words the original writes.
    ::nfs::StoreWord(at, 0x128, 0x42340000u);
    ::nfs::StoreWord(at, 0x12c, 0x42340000u);
    At<unsigned>(at, 0x130) = 0;
    ::nfs::CodeAt<Reset68e800WindowFn>(0x00653ca0u)(at + 0x134, 0);
    ::nfs::CodeAt<Reset68e800WindowFn>(0x00653ca0u)(at + 0x16c, 0);
    At<unsigned>(at, 0x1a4) = 0;
    At<unsigned>(at, 0x1a8) = 0;
    At<unsigned>(at, 0x1ac) = 0;
    ::nfs::StoreWord(at, 0x1b0, 0x3f800000u);
    At<unsigned>(at, 0x10c) = 0;
    At<unsigned>(at, 0x110) = 0;
    At<unsigned>(at, 0x118) = 0;
    ::nfs::StoreWord(at, 0x114, 0x3f800000u);
    At<unsigned>(at, 0x104) = 0;
    At<unsigned>(at, 0x108) = 0;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006903C0, 247 bytes. Pushes a wheel's load along its up axis: when
// the load at +0x118 is not exactly zero, the part at +0x4C counts more
// than two (slot +0x4C, signed) and the wheel's +0x4C is above zero, the
// scale [wheel+0x8C] * [wheel+0x4C] * 0.125 is kept wide; unless load *
// scale is below zero, the vector (0, |load| * scale, 0) is rotated by the
// wheel matrix in place (UMath::Rotate 0x00401670, cdecl, three words),
// offset by the wheel's +0x60..+0x68 and handed to slot +0x64 of [+0xE8].
// Thiscall, one stack word, `ret 0x4`.
using Emit6903c0CountFn = int NFS_THISCALL(void* self);
using Emit6903c0RotateFn = void(const float* vector, const void* matrix,
                                float* result);
using Emit6903c0PushFn = void NFS_THISCALL(void* self, float* vector);

void NFS_THISCALL Emit_6903c0(void* self, void* wheel) {
    auto* const obj = static_cast<::nfs::car::SuspensionSimple*>(self);
    const float load = obj->field_118;
    // 0x006903DA: fucompp mask 0x44 + jnp leaves when equal; NaN goes on.
    if (load == NFS_OBJ(sharedFloatZero)) {
        return;
    }
    void* const part = static_cast<unsigned char*>(self) + 0x4c;
    if (Slot<Emit6903c0CountFn>(part, 0x4c)(part) <= 2) {
        return;
    }
    // 0x00690401: mask 0x41 + jne, on only when strictly greater.
    if (!(At<float>(wheel, 0x4c) > NFS_OBJ(sharedFloatZero))) {
        return;
    }
    const long double scale =
        static_cast<long double>(At<float>(wheel, 0x8c)) *
        At<float>(wheel, 0x4c) * NFS_OBJ(earlySharedFloatOneEighth);
    // 0x00690427: mask 0x5 + jnp leaves when less; NaN goes on.
    if (load * scale < NFS_OBJ(sharedFloatZero)) {
        return;
    }
    long double magnitude = load;
    // 0x00690438: mask 0x5 + jp skips fchs unless less.
    if (load < NFS_OBJ(sharedFloatZero)) {
        magnitude = -magnitude;
    }
    float vector[3];
    vector[1] = magnitude * scale;
    vector[0] = 0.0f;
    vector[2] = 0.0f;
    ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(vector, wheel, vector);
    vector[0] = vector[0] + At<float>(wheel, 0x60);
    vector[1] = vector[1] + At<float>(wheel, 0x64);
    vector[2] = vector[2] + At<float>(wheel, 0x68);
    void* const sink = obj->field_e8;
    Slot<Emit6903c0PushFn>(sink, 0x64)(sink, vector);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00690D70, 33 bytes. +0xD4 and +0xDC are cleared, and +0xD0 as well
// when the byte at +0xC4 is set. The stack word is not read. thiscall,
// `ret 0x4`.
void NFS_THISCALL Clear_690d70(void* self, unsigned /*unused*/) {
    const unsigned char armed = At<unsigned char>(self, 0xc4);
    At<unsigned>(self, 0xd4) = 0u;
    At<unsigned>(self, 0xdc) = 0u;
    if (armed != 0) {
        At<unsigned>(self, 0xd0) = 0u;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068b870, nfs::car::Place_68b870);
NFS_DIAGNOSTIC_CODE(0x0068b870, nfs::car::Place_68b870);
NFS_BIND_CODE(0x0068baf0, nfs::car::SetState_68baf0);
NFS_DIAGNOSTIC_CODE(0x0068baf0, nfs::car::SetState_68baf0);
NFS_BIND_CODE(0x0068c2e0, nfs::car::Construct_68c2e0);
NFS_DIAGNOSTIC_CODE(0x0068c2e0, nfs::car::Construct_68c2e0);
NFS_BIND_CODE(0x0068d540, nfs::car::Oversteer_68d540);
NFS_DIAGNOSTIC_CODE(0x0068d540, nfs::car::Oversteer_68d540);
NFS_BIND_CODE(0x0068e490, nfs::car::Destroy_68e490);
NFS_DIAGNOSTIC_CODE(0x0068e490, nfs::car::Destroy_68e490);
NFS_BIND_CODE(0x0068e800, nfs::car::Reset_68e800);
NFS_DIAGNOSTIC_CODE(0x0068e800, nfs::car::Reset_68e800);
NFS_BIND_CODE(0x006903c0, nfs::car::Emit_6903c0);
NFS_DIAGNOSTIC_CODE(0x006903c0, nfs::car::Emit_6903c0);
NFS_BIND_CODE(0x00690d70, nfs::car::Clear_690d70);
NFS_DIAGNOSTIC_CODE(0x00690d70, nfs::car::Clear_690d70);
