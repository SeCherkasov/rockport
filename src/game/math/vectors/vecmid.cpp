#include "game/math/vectors/vector_middle.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "game/world/weather/rain_settings_storage.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/attrib/original_data/objects.h"
#include "game/message/events/arena_storage.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "game/world/original_data/objects.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/vectors/cross.h"
#include "game/math/vectors/yiq_rgb_coefficients.h"
#include "game/math/legacy/eviewplatinterface.h"
#include "game/audio/legacy/sound_audioevent.h"
#include "game/math/original_data/objects.h"
#include "game/math/curves/shaker_presets.h"
#include "core/original_data/shared/objects.h"

// i686 entry bindings and game objects. Portable math lives in vector_middle.cpp.
// The middle of the vector library originally sits between the one-line copies in
// vecsmall.cpp and the matrix work in vecops.cpp. Cross products, the three
// axis rotations, the transforms that read a matrix by rows or by columns, the
// loops that run one of the small operations over an array, and the handful of
// box and sphere tests that are written in the same style.
//
// The same two conventions hold as in vecsmall.cpp: a destination pointer that
// survives in eax is returned. Input-read and output-store order follows
// each original body; not every shape supports overlapping buffers.
//
// One thing is new here and worth stating. Several of these take their
// arguments in registers with nothing on the stack at all — three pointers in
// eax, edx and ecx. That is not a convention MSVC has a name for; it is what
// its optimiser did to a static function with no other callers. The nearest
// thing GCC can be told is regparm(3), whose order is eax, edx, ecx, so the
// parameter lists below are written in that order and the bodies name the
// registers rather than the roles.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// ---------------------------------------------------------------- cross ----

// The cross product, in the three shapes the image has it: the destination
// first, the destination last, and the destination last with the two source
// reads the other way round. The three differ only in which register holds
// what; the subtraction order is kept as each one has it.
// 0x0045F7C0. Compute Y, Z and X at full x87 width before any store,
// with four temporary slots at peak and one DWORD rounding per component.
// Preserve the original input-read order and physical EAX/ECX/EDX replies.
// GAS FSUBRP below encodes Intel FSUBP st(1),st (DE E9).
void CrossIntoFirst(float* result, const float* left, const float* right) {
    asm volatile("movl 12(%%esp), %%ecx\n\t"
                 "movl 8(%%esp), %%eax\n\t"
                 "flds 0(%%ecx)\n\t"
                 "fmuls 8(%%eax)\n\t"
                 "flds 8(%%ecx)\n\t"
                 "fmuls 0(%%eax)\n\t"
                 "fsubrp %%st, %%st(1)\n\t"
                 "flds 4(%%ecx)\n\t"
                 "fmuls 0(%%eax)\n\t"
                 "flds 4(%%eax)\n\t"
                 "fmuls 0(%%ecx)\n\t"
                 "fsubrp %%st, %%st(1)\n\t"
                 "flds 8(%%ecx)\n\t"
                 "fmuls 4(%%eax)\n\t"
                 "flds 4(%%ecx)\n\t"
                 "fmuls 8(%%eax)\n\t"
                 "movl 4(%%esp), %%eax\n\t"
                 "fsubrp %%st, %%st(1)\n\t"
                 "fstps 0(%%eax)\n\t"
                 "fxch %%st(1)\n\t"
                 "fstps 4(%%eax)\n\t"
                 "fstps 8(%%eax)\n\t"
                 "ret"
                 :
                 : "m"(result), "m"(left), "m"(right)
                 : "eax", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

float* CrossIntoLast([[maybe_unused]] const float* left, [[maybe_unused]] const float* right, [[maybe_unused]] float* result) {
    // Retain the private float slots and interleaved raw publication order.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "fsubp st(1),st\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fmul DWORD PTR [ecx]\n\t"
        "fsubp st(1),st\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "mov eax,DWORD PTR [esp+0xc]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [eax]\n\t"
        "fxch st(1)\n\t"
        "fstp DWORD PTR [eax+0x4]\n\t"
        "fstp DWORD PTR [eax+0x8]\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

void CrossIntoLastSwapped([[maybe_unused]] const float* left, [[maybe_unused]] const float* right, [[maybe_unused]] float* result) {
    // Retain the private float slots and interleaved raw publication order.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "mov edx,DWORD PTR [esp+0xc]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [edx]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx+0x8]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [edx+0x4]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [edx+0x8]\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The same with the destination handed in as the second argument and the left
// operand in ecx, and with the destination given back.
float* NFS_THISCALL CrossOfSelf(const float* self, [[maybe_unused]] float* result, [[maybe_unused]] const float* right) {
    // Retain the private float slots and interleaved raw publication order.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0xc\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "mov edx,DWORD PTR [esp]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "mov eax,DWORD PTR [esp+0x10]\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [ecx],edx\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "mov DWORD PTR [ecx+0x4],edx\n\t"
        "fstp DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [ecx+0x8],edx\n\t"
        "add esp,0xc\n\t"
        "ret 0x8\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The three-argument cross with the destination handed in first and the
// operands read in the order the original reads them.
float* CrossThroughLocals([[maybe_unused]] float* result, [[maybe_unused]] const float* left, [[maybe_unused]] const float* right) {
    // Retain the private float slots and interleaved raw publication order.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0xc\n\t"
        "mov ecx,DWORD PTR [esp+0x18]\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "mov edx,DWORD PTR [esp]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx+0x4]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "mov eax,DWORD PTR [esp+0x10]\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [ecx],edx\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "fsubp st(1),st\n\t"
        "mov DWORD PTR [ecx+0x4],edx\n\t"
        "fstp DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [ecx+0x8],edx\n\t"
        "add esp,0xc\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The distance from a point to one the object keeps at a fixed offset behind
// a pointer of its own.
Calculation NFS_THISCALL DistanceToStoredPoint(void* self, const float* point) {
    return DistanceToPoint3(&At<float>(At<void*>(self, 0x1c), 0x40), point);
}

// Two packed angles read out through a global scale into two loose floats.
void NFS_THISCALL UnpackTwoAngles(const unsigned short* self, float* first,
                                  float* second) {
    UnpackTwoAnglesScaled(self, first, second, *reinterpret_cast<const float*>(NFS_AT_INT(bss_009117FC)));
}

// A point against the six planes of a frustum the object reaches through its
// first field. Two rather than one is what the caller reads as "inside".
int NFS_THISCALL eViewPlatInterface_GetVisibleStateSB(void* self, const float* point, int) {
    auto* const view = static_cast<eViewPlatInterface*>(self);
    const float* plane = reinterpret_cast<const float*>(
        static_cast<char*>(view->field_0) + 0x140);
    return VisibleStateForPlanes(plane, point);
}

// A value inside the object's own interval and the other one outside it, both
// intervals being symmetric about zero.
bool NFS_THISCALL InsideButNotInner(void* self, float bound) {
    const float lower = -bound;
    const float* const outer = At<const float*>(self, 0x0c);
    if (outer[0] < lower) {
        return false;
    }
    if (outer[0] > bound) {
        return false;
    }
    const float* const inner = At<const float*>(self, 0x08);
    if (inner[0] < lower) {
        return true;
    }
    return !(inner[0] <= bound);
}

// --------------------------------------------------------------- records ----

// A record filled from a pointer to a triple, negated, with two constants and
// two arguments beside it. The two shapes differ only in where the record is.
void StoreNegatedTripleInTable(unsigned index, const float* source) {
    void* const record = &camera::CameraImpactShakeBank::At(index);
    const float minusOne = Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
    const float x = source[0];
    const float y = source[1];
    const float z = source[2];
    At<unsigned>(record, 0x10) = reinterpret_cast<unsigned>(::nfs::math::DefaultShakerEnvelope());
    At<unsigned>(record, 0x14) = 0;
    At<unsigned>(record, 0x18) = 0x3f19999a;
    At<float>(record, 0x00) = x * minusOne;
    At<unsigned>(record, 0x1c) = 0x413be1e5;
    At<float>(record, 0x04) = y * minusOne;
    At<float>(record, 0x08) = z * minusOne;
}

// Three triples and a tag written into the object at fixed offsets. The first
// component of each triple moves as an integer and the other two through the
// x87 stack, which is what the original does and what a signalling NaN can
// tell apart.
void NFS_THISCALL StoreThreeTriplesAndTag(void* self, const float* first,
                                          const float* second,
                                          const float* third, unsigned tag) {
    auto* const obj = static_cast<::nfs::audio::Sound_AudioEvent*>(self);
    obj->field_10 = reinterpret_cast<const unsigned*>(first)[0];
    obj->field_14 = first[1];
    obj->field_18 = first[2];
    obj->field_20 = reinterpret_cast<const unsigned*>(second)[0];
    obj->field_24 = second[1];
    obj->field_28 = second[2];
    obj->field_30 = reinterpret_cast<const unsigned*>(third)[0];
    obj->field_34 = third[1];
    obj->field_38 = third[2];
    obj->field_40 = tag;
}

// The debug drawing queue: a bump pointer at a fixed address, a tag, a size
// and the fields of the request. The pointer is advanced before the null test,
// so a queue that has run out keeps counting past its end — that is what the
// original does and the caller relies on nothing after it.
template <auto Tag>
void QueueSevenFloats(const void* source) {
    char* const slot = *reinterpret_cast<char**>(::nfs::message::EventArenaCursorAddress());
    *reinterpret_cast<char**>(::nfs::message::EventArenaCursorAddress()) = slot + 0x30;
    if (slot == nullptr) {
        return;
    }
    const float a = At<float>(source, 0x08);
    const float b = At<float>(source, 0x0c);
    const float c = At<float>(source, 0x10);
    const float d = At<float>(source, 0x14);
    const float e = At<float>(source, 0x18);
    const float f = At<float>(source, 0x1c);
    const unsigned head = At<unsigned>(source, 0x04);
    At<float>(slot, 0x0c) = a;
    At<unsigned>(slot, 0x04) = 0x30;
    At<unsigned>(slot, 0x00) = Tag.Address();
    At<float>(slot, 0x10) = b;
    At<unsigned>(slot, 0x08) = head;
    At<float>(slot, 0x14) = c;
    At<float>(slot, 0x18) = d;
    At<float>(slot, 0x1c) = e;
    At<float>(slot, 0x20) = f;
}

template <auto Tag>
void QueueFourFloats(const void* source) {
    char* const slot = *reinterpret_cast<char**>(::nfs::message::EventArenaCursorAddress());
    *reinterpret_cast<char**>(::nfs::message::EventArenaCursorAddress()) = slot + 0x20;
    if (slot == nullptr) {
        return;
    }
    const float a = At<float>(source, 0x08);
    const float b = At<float>(source, 0x0c);
    const float c = At<float>(source, 0x10);
    const unsigned head = At<unsigned>(source, 0x04);
    At<unsigned>(slot, 0x04) = 0x20;
    At<unsigned>(slot, 0x08) = head;
    At<unsigned>(slot, 0x00) = Tag.Address();
    At<float>(slot, 0x0c) = a;
    At<float>(slot, 0x10) = b;
    At<float>(slot, 0x14) = c;
}

void ResolveNisTimeOfDay(const void* source) {
    if (::nfs::render::xbox360_environment::ActiveGraphicsProfile() !=
        GraphicsProfile::Xbox360) {
        QueueFourFloats<NFS_COPY_LOCATION(rdata_008A709C, 0x10)>(source);
        return;
    }
    // X360Stuff 4.2 installs this replacement at 0x0062ECB0
    // (ASI 0x10039BCB..0x10039BDB). Its callback 0x1003C570..0x1003C5AD
    // consumes the source immediately instead of enqueuing the retail event.
    ::nfs::render::ApplyXbox360NisTimeOfDay(source);
}

// Four floats written into a table of pairs the object points at, guarded by
// an unsigned bound. The pointer is reloaded before each store, which is what
// keeps this from being four stores through one base.
void NFS_THISCALL StoreFourInBoundedTable(void* self, unsigned index, float a,
                                          float b, float c, float d) {
    if (index >= 3u) {
        return;
    }
    At<float>(At<void*>(self, 0x2c), 0x54 + index * 8) = a;
    At<float>(At<void*>(self, 0x2c), 0x58 + index * 8) = b;
    At<float>(At<void*>(self, 0x2c), 0x6c + index * 8) = c;
    At<float>(At<void*>(self, 0x2c), 0x70 + index * 8) = d;
}

// One record of a sixteen-byte table copied over another, with the third field
// of the source set from two globals first. Both indices live in the object.
void NFS_THISCALL PublishRecord(void* self, char* base, unsigned, unsigned) {
    char* const source = base + At<unsigned>(self, 0x298) * 16u;
    At<float>(source, 0x08) = ::nfs::world::RainDropHeightSpan() +
                              *reinterpret_cast<const float*>(NFS_AT_INT(rainDropHeightBias));
    char* const destination = base + At<unsigned>(self, 0x29c) * 16u;
    const float second = At<float>(source, 0x04);
    const float third = At<float>(source, 0x08);
    const unsigned first = At<unsigned>(source, 0x00);
    At<float>(destination, 0x04) = second;
    At<unsigned>(destination, 0x00) = first;
    At<float>(destination, 0x08) = third;
}

// The two shifts of a fixed-point unit, and the mask that goes with them.


// An accumulator behind two pointers advanced by a scaled vector, guarded by a
// byte the owner keeps. The two differ in where the owner is and in whether
// the guard is a flag or a bit.
void NFS_THISCALL RigidBody_Accelerate(void* self, const float* direction,
                                      float scale) {
    void* const owner = *At<void**>(self, 0x30);
    if (At<unsigned char>(owner, 0x5d) != 0) {
        return;
    }
    ScaleAddTriple(&At<float>(owner, 0x20), direction, scale);
}

void NFS_THISCALL AccumulateWhenBitSet(void* self, const float* direction,
                                       float scale) {
    void* const owner = *At<void**>(self, 0x18);
    if ((At<unsigned char>(owner, 0x1e) & 8u) == 0) {
        return;
    }
    ScaleAddTriple(&At<float>(owner, 0x20), direction, scale);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045f7c0, nfs::math::CrossIntoFirst);
NFS_DIAGNOSTIC_CODE(0x0045f7c0, nfs::math::CrossIntoFirst);
NFS_BIND_CODE(0x005c6420, nfs::math::CrossIntoLast);
NFS_DIAGNOSTIC_CODE(0x005c6420, nfs::math::CrossIntoLast);
NFS_BIND_CODE(0x0048d9f0, nfs::math::CrossIntoLastSwapped);
NFS_DIAGNOSTIC_CODE(0x0048d9f0, nfs::math::CrossIntoLastSwapped);
NFS_BIND_CODE(0x00486aa0, nfs::math::CrossOfSelf);
NFS_DIAGNOSTIC_CODE(0x00486aa0, nfs::math::CrossOfSelf);
NFS_BIND_CODE(0x006bca40, nfs::math::CrossThroughLocals);
NFS_DIAGNOSTIC_CODE(0x006bca40, nfs::math::CrossThroughLocals);

NFS_BIND_CODE(0x007321a0, nfs::math::Add4IntoFirstArgument);
NFS_DIAGNOSTIC_CODE(0x007321a0, nfs::math::Add4IntoFirstArgument);
NFS_BIND_CODE(0x007321f0, nfs::math::Subtract4IntoFirstArgument);
NFS_DIAGNOSTIC_CODE(0x007321f0, nfs::math::Subtract4IntoFirstArgument);
NFS_BIND_CODE(0x005ad210, nfs::math::Add4Loose);
NFS_DIAGNOSTIC_CODE(0x005ad210, nfs::math::Add4Loose);
NFS_BIND_CODE(0x005ad270, nfs::math::Subtract4Loose);
NFS_DIAGNOSTIC_CODE(0x005ad270, nfs::math::Subtract4Loose);
NFS_BIND_CODE(0x00466940, nfs::math::Multiply4Loose);
NFS_DIAGNOSTIC_CODE(0x00466940, nfs::math::Multiply4Loose);
NFS_BIND_CODE(0x005ad1b0, nfs::math::Scale4Loose);
NFS_DIAGNOSTIC_CODE(0x005ad1b0, nfs::math::Scale4Loose);
NFS_BIND_CODE(0x0045c8f0, nfs::math::Scale4LooseTail);
NFS_DIAGNOSTIC_CODE(0x0045c8f0, nfs::math::Scale4LooseTail);
NFS_BIND_CODE(0x004669e0, nfs::math::Add4OfSelf);
NFS_DIAGNOSTIC_CODE(0x004669e0, nfs::math::Add4OfSelf);
NFS_BIND_CODE(0x00466a20, nfs::math::Subtract4OfSelf);
NFS_DIAGNOSTIC_CODE(0x00466a20, nfs::math::Subtract4OfSelf);
NFS_BIND_CODE(0x0073e050, nfs::math::ScaleAddInto4);
NFS_DIAGNOSTIC_CODE(0x0073e050, nfs::math::ScaleAddInto4);
NFS_BIND_CODE(0x005aeba0, nfs::math::MultiplyAddThrough);
NFS_DIAGNOSTIC_CODE(0x005aeba0, nfs::math::MultiplyAddThrough);
NFS_BIND_CODE(0x0045f680, nfs::math::MultiplyAdd4Through);
NFS_DIAGNOSTIC_CODE(0x0045f680, nfs::math::MultiplyAdd4Through);
NFS_BIND_CODE(0x004876a0, nfs::math::AddIntoPositionAndTotal);
NFS_DIAGNOSTIC_CODE(0x004876a0, nfs::math::AddIntoPositionAndTotal);

NFS_BIND_CODE(0x005cac50, nfs::math::TransformXZLessTranslation);
NFS_DIAGNOSTIC_CODE(0x005cac50, nfs::math::TransformXZLessTranslation);
NFS_BIND_CODE(0x006960c0, nfs::math::TransformByRows);
NFS_DIAGNOSTIC_CODE(0x006960c0, nfs::math::TransformByRows);
NFS_BIND_CODE(0x00696120, nfs::math::TransformByRows);
NFS_DIAGNOSTIC_CODE(0x00696120, nfs::math::TransformByRows);
NFS_BIND_CODE(0x00738ce0, nfs::math::bRotateVector);
NFS_DIAGNOSTIC_CODE(0x00738ce0, nfs::math::bRotateVector);
NFS_BIND_CODE(0x0068a1c0, nfs::math::ScaleMatrixRows);
NFS_DIAGNOSTIC_CODE(0x0068a1c0, nfs::math::ScaleMatrixRows);
NFS_BIND_CODE(0x00493910, nfs::math::TransposeInPlace);
NFS_DIAGNOSTIC_CODE(0x00493910, nfs::math::TransposeInPlace);

NFS_BIND_CODE(0x005c64d0, nfs::math::MakeRotationAboutZ);
NFS_DIAGNOSTIC_CODE(0x005c64d0, nfs::math::MakeRotationAboutZ);
NFS_BIND_CODE(0x005c6480, nfs::math::MakeRotationAboutY);
NFS_DIAGNOSTIC_CODE(0x005c6480, nfs::math::MakeRotationAboutY);
NFS_BIND_CODE(0x005c6520, nfs::math::MakeRotationAboutX);
NFS_DIAGNOSTIC_CODE(0x005c6520, nfs::math::MakeRotationAboutX);
NFS_BIND_CODE(0x0048dc20, nfs::math::AxisAngleToQuaternion);
NFS_DIAGNOSTIC_CODE(0x0048dc20, nfs::math::AxisAngleToQuaternion);
NFS_BIND_CODE(0x00487370, nfs::math::AxisAngleToUnitQuaternion);
NFS_DIAGNOSTIC_CODE(0x00487370, nfs::math::AxisAngleToUnitQuaternion);
NFS_BIND_CODE(0x00497b40, nfs::math::SpinProductForward);
NFS_DIAGNOSTIC_CODE(0x00497b40, nfs::math::SpinProductForward);
NFS_BIND_CODE(0x00497b00, nfs::math::SpinProductReverse);
NFS_DIAGNOSTIC_CODE(0x00497b00, nfs::math::SpinProductReverse);
NFS_BIND_CODE(0x006e7700, nfs::math::MixThreeInPlace);
NFS_DIAGNOSTIC_CODE(0x006e7700, nfs::math::MixThreeInPlace);

NFS_BIND_CODE(0x0045f380, nfs::math::Distance4);
NFS_DIAGNOSTIC_CODE(0x0045f380, nfs::math::Distance4);
NFS_BIND_CODE(0x004aab60, nfs::math::DistanceToStoredPoint);
NFS_DIAGNOSTIC_CODE(0x004aab60, nfs::math::DistanceToStoredPoint);
NFS_BIND_CODE(0x005c7280, nfs::math::ScaleToFourth);
NFS_DIAGNOSTIC_CODE(0x005c7280, nfs::math::ScaleToFourth);
NFS_BIND_CODE(0x0048dac0, nfs::math::NormaliseInto);
NFS_DIAGNOSTIC_CODE(0x0048dac0, nfs::math::NormaliseInto);
NFS_BIND_CODE(0x00763e30, nfs::math::DifferenceAndInverseSquare);
NFS_DIAGNOSTIC_CODE(0x00763e30, nfs::math::DifferenceAndInverseSquare);
NFS_BIND_CODE(0x00486cb0, nfs::math::StoreInertiaDiagonal);
NFS_DIAGNOSTIC_CODE(0x00486cb0, nfs::math::StoreInertiaDiagonal);
NFS_BIND_CODE(0x00667b50, nfs::math::StoreInertiaDiagonalTwelfth);
NFS_DIAGNOSTIC_CODE(0x00667b50, nfs::math::StoreInertiaDiagonalTwelfth);
NFS_BIND_CODE(0x006c8510, nfs::math::MidpointOfStoredPair);
NFS_DIAGNOSTIC_CODE(0x006c8510, nfs::math::MidpointOfStoredPair);
NFS_BIND_CODE(0x006c8570, nfs::math::SelectTripleByFlags);
NFS_DIAGNOSTIC_CODE(0x006c8570, nfs::math::SelectTripleByFlags);

NFS_BIND_CODE(0x00620ad0, nfs::math::UnpackFourShorts);
NFS_DIAGNOSTIC_CODE(0x00620ad0, nfs::math::UnpackFourShorts);
NFS_BIND_CODE(0x00620a80, nfs::math::UnpackThreeMillimetres);
NFS_DIAGNOSTIC_CODE(0x00620a80, nfs::math::UnpackThreeMillimetres);
NFS_BIND_CODE(0x0073d130, nfs::math::UnpackStridedShorts);
NFS_DIAGNOSTIC_CODE(0x0073d130, nfs::math::UnpackStridedShorts);
NFS_BIND_CODE(0x00495be0, nfs::math::UnpackBytesScaled);
NFS_DIAGNOSTIC_CODE(0x00495be0, nfs::math::UnpackBytesScaled);
NFS_BIND_CODE(0x00495b90, nfs::math::UnpackShortsScaled);
NFS_DIAGNOSTIC_CODE(0x00495b90, nfs::math::UnpackShortsScaled);
NFS_BIND_CODE(0x0048e340, nfs::math::UnpackSignedShortsScaled);
NFS_DIAGNOSTIC_CODE(0x0048e340, nfs::math::UnpackSignedShortsScaled);
NFS_BIND_CODE(0x00494b70, nfs::math::UnpackTwoAngles);
NFS_DIAGNOSTIC_CODE(0x00494b70, nfs::math::UnpackTwoAngles);

NFS_BIND_CODE(0x005c6860, nfs::math::SubtractFromEach);
NFS_DIAGNOSTIC_CODE(0x005c6860, nfs::math::SubtractFromEach);
NFS_BIND_CODE(0x005c6aa0, nfs::math::AddToEach);
NFS_DIAGNOSTIC_CODE(0x005c6aa0, nfs::math::AddToEach);
NFS_BIND_CODE(0x005c7210, nfs::math::ScaleEach);
NFS_DIAGNOSTIC_CODE(0x005c7210, nfs::math::ScaleEach);
NFS_BIND_CODE(0x005c7370, nfs::math::ScaleEachKeepingFourth);
NFS_DIAGNOSTIC_CODE(0x005c7370, nfs::math::ScaleEachKeepingFourth);
NFS_BIND_CODE(0x005c68a0, nfs::math::DotEachWith);
NFS_DIAGNOSTIC_CODE(0x005c68a0, nfs::math::DotEachWith);

NFS_BIND_CODE(0x00725150, nfs::math::PointInsideSphere);
NFS_DIAGNOSTIC_CODE(0x00725150, nfs::math::PointInsideSphere);
NFS_BIND_CODE(0x00762c10, nfs::math::PointsWithinRadius2D);
NFS_DIAGNOSTIC_CODE(0x00762c10, nfs::math::PointsWithinRadius2D);
NFS_BIND_CODE(0x0045f710, nfs::math::ComponentsWithinTolerance3);
NFS_DIAGNOSTIC_CODE(0x0045f710, nfs::math::ComponentsWithinTolerance3);
NFS_BIND_CODE(0x0045f6d0, nfs::math::ComponentsWithinTolerance2);
NFS_DIAGNOSTIC_CODE(0x0045f6d0, nfs::math::ComponentsWithinTolerance2);
NFS_BIND_CODE(0x00762c50, nfs::math::ComponentsUnderTolerance3);
NFS_DIAGNOSTIC_CODE(0x00762c50, nfs::math::ComponentsUnderTolerance3);
NFS_BIND_CODE(0x00650e70, nfs::math::PointInsideBox);
NFS_DIAGNOSTIC_CODE(0x00650e70, nfs::math::PointInsideBox);
NFS_BIND_CODE(0x00650ec0, nfs::math::BoxInsideBox);
NFS_DIAGNOSTIC_CODE(0x00650ec0, nfs::math::BoxInsideBox);
NFS_BIND_CODE(0x0045fa50, nfs::math::RangeContainsRange);
NFS_DIAGNOSTIC_CODE(0x0045fa50, nfs::math::RangeContainsRange);
NFS_BIND_CODE(0x0045faa0, nfs::math::RangesOverlap);
NFS_DIAGNOSTIC_CODE(0x0045faa0, nfs::math::RangesOverlap);
NFS_BIND_CODE(0x0045f9f0, nfs::math::PointInsideGrownRange);
NFS_DIAGNOSTIC_CODE(0x0045f9f0, nfs::math::PointInsideGrownRange);
NFS_BIND_CODE(0x00764300, nfs::math::RectangleOverlaps);
NFS_DIAGNOSTIC_CODE(0x00764300, nfs::math::RectangleOverlaps);
NFS_BIND_CODE(0x006be7c0, nfs::math::PlaneSideIsPositive);
NFS_DIAGNOSTIC_CODE(0x006be7c0, nfs::math::PlaneSideIsPositive);
NFS_BIND_CODE(0x00766990, nfs::math::SegmentNotOpposed);
NFS_DIAGNOSTIC_CODE(0x00766990, nfs::math::SegmentNotOpposed);
NFS_BIND_CODE(0x00738510, nfs::math::TurnIsNotLeft);
NFS_DIAGNOSTIC_CODE(0x00738510, nfs::math::TurnIsNotLeft);
NFS_BIND_CODE(0x006be8f0, nfs::math::eViewPlatInterface_GetVisibleStateSB);
NFS_DIAGNOSTIC_CODE(0x006be8f0, nfs::math::eViewPlatInterface_GetVisibleStateSB);
NFS_BIND_CODE(0x006270c0, nfs::math::InsideButNotInner);
NFS_DIAGNOSTIC_CODE(0x006270c0, nfs::math::InsideButNotInner);

NFS_BIND_CODE(0x0064c590, nfs::math::StoreNegatedTripleInTable);
NFS_DIAGNOSTIC_CODE(0x0064c590, nfs::math::StoreNegatedTripleInTable);
NFS_BIND_CODE(0x004aae70, nfs::math::StoreThreeTriplesAndTag);
NFS_DIAGNOSTIC_CODE(0x004aae70, nfs::math::StoreThreeTriplesAndTag);
NFS_BIND_CODE(0x0062e6e0, nfs::math::QueueSevenFloats<NFS_COPY_LOCATION(rdata_008A7000, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x0062e6e0, nfs::math::QueueSevenFloats<NFS_COPY_LOCATION(rdata_008A7000, 0x10)>);
NFS_BIND_CODE(0x0062e3f0, nfs::math::QueueFourFloats<NFS_COPY_LOCATION(rdata_008A6FB8, 0xc)>);
NFS_DIAGNOSTIC_CODE(0x0062e3f0, nfs::math::QueueFourFloats<NFS_COPY_LOCATION(rdata_008A6FB8, 0xc)>);
NFS_BIND_CODE(0x0062ecb0, nfs::math::ResolveNisTimeOfDay);
NFS_DIAGNOSTIC_CODE(0x0062ecb0, nfs::math::ResolveNisTimeOfDay);
NFS_BIND_CODE(0x005b3630, nfs::math::StoreFourInBoundedTable);
NFS_DIAGNOSTIC_CODE(0x005b3630, nfs::math::StoreFourInBoundedTable);
NFS_BIND_CODE(0x0073cc30, nfs::math::PublishRecord);
NFS_DIAGNOSTIC_CODE(0x0073cc30, nfs::math::PublishRecord);
NFS_BIND_CODE(0x005c5ca0, nfs::math::PublishUnitShift);
NFS_DIAGNOSTIC_CODE(0x005c5ca0, nfs::math::PublishUnitShift);
NFS_BIND_CODE(0x00824f3a, nfs::math::StoreRatioAndComplement);
NFS_DIAGNOSTIC_CODE(0x00824f3a, nfs::math::StoreRatioAndComplement);
NFS_BIND_CODE(0x00567510, nfs::math::ToViewSpace);
NFS_DIAGNOSTIC_CODE(0x00567510, nfs::math::ToViewSpace);
NFS_BIND_CODE(0x00699e10, nfs::math::RigidBody_Accelerate);
NFS_DIAGNOSTIC_CODE(0x00699e10, nfs::math::RigidBody_Accelerate);
NFS_BIND_CODE(0x0069a130, nfs::math::AccumulateWhenBitSet);
NFS_DIAGNOSTIC_CODE(0x0069a130, nfs::math::AccumulateWhenBitSet);
NFS_BIND_CODE(0x0056fcc0, nfs::math::OrderTwoPairs);
NFS_DIAGNOSTIC_CODE(0x0056fcc0, nfs::math::OrderTwoPairs);
NFS_BIND_CODE(0x00650f10, nfs::math::BoxesCross);
NFS_DIAGNOSTIC_CODE(0x00650f10, nfs::math::BoxesCross);
