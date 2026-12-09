#include "game/math/vectors/vector_transform.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/camera/views/copviewcameramover.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);;
using InvertRigidTransform_6bde60Fn = void*(void* result, const void* source);;
}  // namespace nfs::camera
namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);;
using Shuffle_45ecf0Fn = void(void* a, void* b, void* c);;
}  // namespace nfs::sweep06

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// The frame builder the cop-view and sibling camera movers call
// (CopViewCameraMover::Update 0x004762D0 and the constructor 0x0047AD50,
// both in camera/applyradialshake.cpp); placed with the camera movers.

namespace nfs::camera {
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
[[maybe_unused]] Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Words of the original's aligned frame: it moves some of them as integers
// and loads others onto the register stack, so every access is a byte copy
// rather than a typed lvalue.
template <class T>
T Load(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
void Store(void* base, unsigned offset, T value) {
    ::nfs::StoreWord(base, offset, value);
}

long double Wide(float value) {
    return value;
}

// `fstp DWORD PTR [slot]`: the wide value rounded to float and parked.
void Round(void* base, unsigned offset, long double value) {
    volatile float rounded = value;
    const float word = rounded;
    Store<float>(base, offset, word);
}

// `fstp` into a float that is used straight away (an argument word).
float Rounded(long double value) {
    volatile float rounded = value;
    return rounded;
}

}  // namespace

using Frames475a50ComposeFn = void(void* result, const void* rotation,
                                   const void* position);
using Frames475a50InvertFn = void* (void* result, const void* source);
using Frames475a50CrossFn = void(void* result, const void* left,
                                 const void* right);
using Frames475a50NormaliseFn = void(void* result, const void* source);
using Frames475a50NormaliseScaledFn = void(void* result, const void* source,
                                           unsigned scaleBits);
using Frames475a50NormaliseByFn = void(void* result, const void* source,
                                       float scale);
using Frames475a50SampleFn = void NFS_THISCALL(void* track, void* result,
                                               float time);
using Frames475a50DistanceFn = long double(const void* from,
                                           const void* to);
using Frames475a50ArcSineFn = int(unsigned sineBits);
using Frames475a50ArcSineOfFn = int(float sine);
using Frames475a50SineFn = long double(int angle);
using Frames475a50ScaleAddFn = float* (void* result, const void* base,
                                    const void* direction,
                                    unsigned scaleBits);
using Frames475a50PlaceFn = void NFS_THISCALL(void* node,
                                              const void* position);
using Frames475a50CopyFn = void(void* destination, const void* source);

// 0x00475A50, 2164 bytes. Builds the two view matrices of a camera mover
// from the global camera mode 0x008EDEA0 (1 and 2 each have their own path,
// anything else keeps the far plane 12000.0 from 0x00894DF0), writes the far
// value to the first node, places the two position nodes and copies up to
// four matrices out. Thiscall, `ret 0x10`.
//
// Written as the original stands, faults included. The very first call,
// 0x00466A60 at 0x00475A6D, is handed (frame+0x194, 0, 0), and its first
// load at 0x00466A64 (`mov eax,[ecx+0xc]`, ecx = the null second argument)
// reads address 0xC -- so every call of this body faults there. The rest
// is dead behind that fault and holds more null reads of its own: mode 2
// reads ds:0x4/0x8/0x0 at 0x00475BC9..0x00475BD5 and multiplies by a null
// matrix at 0x00475C3B, 0x00475C7A and 0x00475D5F; mode 1 multiplies by a
// null matrix at 0x00475E0E, measures between two null points at 0x00475E31
// and normalises a null vector at 0x00475E9B. Several frame words are read
// that no path writes (+0x2C before 0x00475C40/0x00475E13, the matrix at
// +0x254 at 0x00475C21/0x00475DF7, +0xD4 in mode 1 at 0x00475DE2); the
// frame is therefore one byte array laid out as the original's, aligned the
// same way (frame word +0x4 on a 16-byte boundary).
//
// Frame offsets below are relative to esp right after `sub esp,0x294`.
void NFS_THISCALL Frames_475a50(void* self, void* firstOut, void* secondOut,
                                void* thirdOut, void* fourthOut) {
    auto* const copviewcameramover = static_cast<::nfs::camera::CopViewCameraMover*>(self);
    alignas(16) unsigned char storage[0x2a0];
    unsigned char* const f = storage + 12;

    auto multiply = &::nfs::math::eMulVector3;
    auto multiplyInto = ::nfs::Named<::nfs::sweep06::Shuffle_45ecf0Fn>(&::nfs::sweep06::Shuffle_45ecf0);
    auto invert = ::nfs::Named<::nfs::camera::InvertRigidTransform_6bde60Fn>(&::nfs::camera::InvertRigidTransform_6bde60);
    auto normalise = ::nfs::CodeAt<Frames475a50NormaliseFn>(0x0045f490u);
    auto normaliseBits =
        ::nfs::CodeAt<Frames475a50NormaliseScaledFn>(0x0045f510u);
    auto normaliseBy = ::nfs::CodeAt<Frames475a50NormaliseByFn>(0x0045f510u);
    auto sample3 = ::nfs::Named<Frames475a50SampleFn>(&CubicCameraSampleTable::ReadVector3);
    auto sample2 = ::nfs::Named<Frames475a50SampleFn>(&CubicCameraSampleTable::ReadVector2);
    auto arcSine = ::nfs::CodeAt<Frames475a50ArcSineFn>(0x0045dd10u);
    auto arcSineOf = ::nfs::CodeAt<Frames475a50ArcSineOfFn>(0x0045dd10u);
    auto sine = ::nfs::CodeAt<Frames475a50SineFn>(0x0045db30u);
    auto cosine = ::nfs::CodeAt<Frames475a50SineFn>(0x0045dbf0u);

    // 0x00475A5F..0x00475A87.
    ::nfs::CodeAt<Frames475a50ComposeFn>(0x00466a60u)(f + 0x194, nullptr,
                                                      nullptr);
    invert(f + 0x1d4, f + 0x194);

    float far = NFS_OBJ(rdata_00894DF0, .field_00);
    const int mode = Global<int>(NFS_AT(data_008EDEA0));
    if (mode == 2) {
        // 0x00475AA3..0x00475B2E: an orthonormal basis from (0,0,1) and 0.
        Store<unsigned>(f, 0x34, 0u);
        Store<unsigned>(f, 0x38, 0u);
        Store<unsigned>(f, 0x3c, 0x3f800000u);
        Store<unsigned>(f, 0x64, 0u);
        Store<unsigned>(f, 0x68, 0u);
        Store<unsigned>(f, 0x6c, 0u);
        ::nfs::CodeAt<Frames475a50CrossFn>(0x0045f7c0u)(f + 0x54, f + 0x34,
                                                        f + 0x64);
        ::nfs::CodeAt<Frames475a50CrossFn>(0x0045f7c0u)(f + 0x34, f + 0x64,
                                                        f + 0x54);
        normalise(f + 0x34, f + 0x34);
        normalise(f + 0x54, f + 0x54);
        normalise(f + 0x64, f + 0x64);

        // 0x00475B33..0x00475C01: the basis as rows of the matrix at +0xD4,
        // its translation read from address 0 (x as a word, y and z
        // through the coprocessor).
        const unsigned x0 = Load<unsigned>(f, 0x64);
        const unsigned x1 = Load<unsigned>(f, 0x68);
        const unsigned x2 = Load<unsigned>(f, 0x6c);
        Store<unsigned>(f, 0xd8, x1);
        const unsigned y1 = Load<unsigned>(f, 0x58);
        Store<unsigned>(f, 0xdc, x2);
        const unsigned y2 = Load<unsigned>(f, 0x5c);
        Store<unsigned>(f, 0xd4, x0);
        const unsigned y0 = Load<unsigned>(f, 0x54);
        Store<unsigned>(f, 0xe8, y1);
        const unsigned z1 = Load<unsigned>(f, 0x38);
        Store<unsigned>(f, 0xec, y2);
        const unsigned z2 = Load<unsigned>(f, 0x3c);
        Store<unsigned>(f, 0xe4, y0);
        const unsigned z0 = Load<unsigned>(f, 0x34);
        Store<unsigned>(f, 0xf8, z1);
        Store<unsigned>(f, 0xfc, z2);
        Store<unsigned>(f, 0xe0, 0u);
        Store<unsigned>(f, 0xf0, 0u);
        Store<unsigned>(f, 0xf4, z0);
        Store<unsigned>(f, 0x100, 0u);
        const volatile float* const nil =
            ::nfs::Opaque<const volatile float*>(nullptr);
        const float originY = nil[1];
        const float originZ = nil[2];
        const unsigned originX =
            *reinterpret_cast<const volatile unsigned*>(nil);
        Store<float>(f, 0x108, originY);
        Store<float>(f, 0x10c, originZ);
        Store<unsigned>(f, 0x104, originX);
        Store<unsigned>(f, 0x110, 0x3f800000u);
        invert(f + 0x114, f + 0xd4);
        invert(f + 0x154, f + 0x254);
        multiply(f + 0xc4, f + 0x154, nullptr);

        // 0x00475C40..0x00475C7A: sample the two tracks at the time word
        // +0x2C (read before anything writes it).
        sample3(::nfs::OpaqueAt<void>(NFS_AT(data_008EE230)), f + 0x4,
                __builtin_bit_cast(float, Load<unsigned>(f, 0x2c)));
        sample2(::nfs::OpaqueAt<void>(NFS_AT(data_008EE244)), f + 0x2c,
                __builtin_bit_cast(float, Load<unsigned>(f, 0x2c)));
        multiply(f + 0x14, f + 0x114, nullptr);

        // 0x00475C7F..0x00475CCC: the eye-to-target direction, scaled to
        // the length +0x2C.
        const unsigned scale = Load<unsigned>(f, 0x2c);
        const long double dx = Wide(Load<float>(f, 0x4)) - Load<float>(f, 0x14);
        const long double dy = Wide(Load<float>(f, 0x8)) - Load<float>(f, 0x18);
        const long double dz = Wide(Load<float>(f, 0xc)) - Load<float>(f, 0x1c);
        Round(f, 0xcc, dz);
        Store<unsigned>(f, 0x8c, Load<unsigned>(f, 0xcc));
        Round(f, 0x84, dx);
        Round(f, 0x88, dy);
        normaliseBits(f + 0x84, f + 0x84, scale);

        // 0x00475CD1..0x00475D2A.
        Round(f, 0x4, Wide(Load<float>(f, 0x84)) + Load<float>(f, 0x4));
        Store<unsigned>(f, 0x14, 0u);
        Store<unsigned>(f, 0x18, 0u);
        Store<unsigned>(f, 0x1c, 0u);
        Round(f, 0x8, Wide(Load<float>(f, 0x88)) + Load<float>(f, 0x8));
        Round(f, 0xc, Wide(Load<float>(f, 0x8c)) + Load<float>(f, 0xc));

        // 0x00475D2E..0x00475D5F.
        multiplyInto(f + 0x214, f + 0x1d4, f + 0xd4);
        multiply(f + 0xb4, f + 0x214, f + 0x4);
        multiply(f + 0x94, f + 0x214, nullptr);

        // 0x00475D64..0x00475DC4: `test ah,5; jp` skips unless the product
        // is below 0.0 (unordered skips too).
        if (Wide(Load<float>(f, 0x98)) * Load<float>(f, 0xb8) <
            NFS_OBJ(sharedFloatZero)) {
            multiplyInto(f + 0x154, f + 0x114, f + 0x194);
            Store<unsigned>(f, 0xb8, 0u);
            multiply(f + 0x4, f + 0x154, f + 0xb4);
        }
        far = Load<float>(f, 0x30);
    } else if (mode == 1) {
        // 0x00475DD0..0x00475E28.
        invert(f + 0x114, f + 0xd4);
        invert(f + 0x154, f + 0x254);
        multiply(f + 0x94, f + 0x154, nullptr);
        sample3(::nfs::OpaqueAt<void>(NFS_AT(data_008EE1B0)), f + 0xb4,
                __builtin_bit_cast(float, Load<unsigned>(f, 0x2c)));

        // 0x00475E2D..0x00475E9B: distance between two null points times
        // +0xB4, the target through the global matrix 0x008EE180, and the
        // eye pulled back along a null direction.
        const long double distance =
            ::nfs::CodeAt<Frames475a50DistanceFn>(0x0045f340u)(nullptr,
                                                               nullptr);
        Round(f, 0x50, distance * Load<float>(f, 0xb4));
        Store<unsigned>(f, 0x14, 0u);
        Store<unsigned>(f, 0x18, 0u);
        Store<unsigned>(f, 0x1c, 0u);
        multiply(f + 0x14, f + 0x194, f + 0x14);
        multiply(f + 0x84, f + 0xd4, ::nfs::OpaqueAt<void>(NFS_AT(data_008EE168, 0x18)));
        normaliseBy(f + 0x4, nullptr, -Load<float>(f, 0x50));

        // 0x00475EA0..0x00475EDA: z is kept only above the target's z
        // (`test ah,0x41; je` keeps it; unordered takes the target's), and
        // stays wide on the register stack for the two differences below.
        Round(f, 0x4, Wide(Load<float>(f, 0x4)) + Load<float>(f, 0x14));
        Round(f, 0x8, Wide(Load<float>(f, 0x18)) + Load<float>(f, 0x8));
        long double z = Wide(Load<float>(f, 0x1c)) + Load<float>(f, 0xc);
        if (!(z > Load<float>(f, 0x8c))) {
            z = Load<float>(f, 0x8c);
        }
        Round(f, 0xc, z);

        // 0x00475EDE..0x00475F62: eye-to-camera and eye-to-target, unit.
        const long double ax = Wide(Load<float>(f, 0x14)) - Load<float>(f, 0x4);
        const long double ay = Wide(Load<float>(f, 0x18)) - Load<float>(f, 0x8);
        Round(f, 0x9c, Wide(Load<float>(f, 0x1c)) - z);
        Store<unsigned>(f, 0x6c, Load<unsigned>(f, 0x9c));
        Round(f, 0x64, ax);
        Round(f, 0x68, ay);
        const long double bx = Wide(Load<float>(f, 0x84)) - Load<float>(f, 0x4);
        Round(f, 0x38, Wide(Load<float>(f, 0x88)) - Load<float>(f, 0x8));
        Store<unsigned>(f, 0x58, Load<unsigned>(f, 0x38));
        Round(f, 0x3c, Wide(Load<float>(f, 0x8c)) - z);
        Store<unsigned>(f, 0x5c, Load<unsigned>(f, 0x3c));
        Round(f, 0x54, bx);
        normalise(f + 0x64, f + 0x64);
        normalise(f + 0x54, f + 0x54);

        // 0x00475F67..0x00475FBC: the angle between them against the
        // truncated product +0xBC * +0xB8, compared as 16-bit unsigned.
        Round(f, 0x2c, Wide(Load<float>(f, 0x54)) * Load<float>(f, 0x64) +
                           Wide(Load<float>(f, 0x5c)) * Load<float>(f, 0x6c) +
                           Wide(Load<float>(f, 0x58)) * Load<float>(f, 0x68));
        const int between = arcSine(Load<unsigned>(f, 0x2c));
        int angle = 0x4000 - between;
        const int limit = ::nfs::math::IntegerConversion::ToInt32(
            Wide(Load<float>(f, 0xbc)) * Load<float>(f, 0xb8));
        if (static_cast<unsigned short>(angle) >
            static_cast<unsigned short>(limit)) {
            // 0x00475FC2..0x0047602A: the reversed camera direction at
            // +0x34, and the eye-to-target length.
            const long double nx = -Wide(Load<float>(f, 0x64));
            const long double ny = -Wide(Load<float>(f, 0x68));
            const long double nz = -Wide(Load<float>(f, 0x6c));
            Round(f, 0x34, nx);
            Round(f, 0x38, ny);
            Round(f, 0x3c, nz);
            const long double px =
                Wide(Load<float>(f, 0x84)) - Load<float>(f, 0x14);
            const long double py =
                Wide(Load<float>(f, 0x88)) - Load<float>(f, 0x18);
            Round(f, 0xcc, Wide(Load<float>(f, 0x8c)) - Load<float>(f, 0x1c));
            const float pz = Load<float>(f, 0xcc);
            Round(f, 0x2c,
                  ::nfs::SquareRoot(px * px + Wide(pz) * pz + py * py));

            // 0x0047602C..0x00476091: the unit target direction dotted
            // with the reversed camera direction.
            Round(f, 0x80,
                  NFS_OBJ(sharedUnitAndBaseInterface, .unity) / Wide(Load<float>(f, 0x2c)));
            const float inverse = Load<float>(f, 0x80);
            Round(f, 0x94, px * inverse);
            const long double uy = py * inverse;
            const long double uz = Wide(Load<float>(f, 0xcc)) * inverse;
            Round(f, 0xb0,
                  Load<float>(f, 0x94) * nx + uz * nz + uy * ny);
            const int toTarget = arcSine(Load<unsigned>(f, 0xb0));
            angle = 0x4000 - toTarget;

            // 0x00476096..0x004760DB.
            const long double lateral =
                sine(limit) * inverse * Load<float>(f, 0x50);
            const int turn = arcSineOf(Rounded(lateral));
            angle += limit;
            Round(f, 0x50, Wide(Load<float>(f, 0xb0)) * Load<float>(f, 0x2c));
            const unsigned reach = Load<unsigned>(f, 0x50);
            angle -= turn;
            ::nfs::CodeAt<Frames475a50ScaleAddFn>(0x0045f640u)(
                f + 0x4, f + 0x14, f + 0x34, reach);

            // 0x004760E0..0x00476146.
            const long double tx =
                Wide(Load<float>(f, 0x84)) - Load<float>(f, 0x4);
            const long double ty =
                Wide(Load<float>(f, 0x88)) - Load<float>(f, 0x8);
            Round(f, 0x9c, Wide(Load<float>(f, 0x8c)) - Load<float>(f, 0xc));
            Store<unsigned>(f, 0x5c, Load<unsigned>(f, 0x9c));
            Round(f, 0x54, tx);
            Round(f, 0x58, ty);
            Round(f, 0x2c, sine(angle));
            const long double tangent =
                Load<float>(f, 0x2c) / cosine(angle);
            normaliseBy(f + 0x54, f + 0x54,
                        Rounded(tangent * Load<float>(f, 0x50)));

            // 0x0047614B..0x004761AF.
            Round(f, 0x4, Wide(Load<float>(f, 0x54)) + Load<float>(f, 0x4));
            Round(f, 0x8, Wide(Load<float>(f, 0x58)) + Load<float>(f, 0x8));
            Round(f, 0xc, Wide(Load<float>(f, 0x5c)) + Load<float>(f, 0xc));
            const long double sx =
                Wide(Load<float>(f, 0x4)) - Load<float>(f, 0x14);
            const long double sy =
                Wide(Load<float>(f, 0x8)) - Load<float>(f, 0x18);
            Round(f, 0x9c, Wide(Load<float>(f, 0xc)) - Load<float>(f, 0x1c));
            Store<unsigned>(f, 0x3c, Load<unsigned>(f, 0x9c));
            Round(f, 0x34, sx);
            Round(f, 0x38, sy);
            normaliseBits(f + 0x34, f + 0x34, reach);

            // 0x004761B4..0x004761E7.
            const long double ex =
                Wide(Load<float>(f, 0x34)) + Load<float>(f, 0x14);
            const long double ey =
                Wide(Load<float>(f, 0x38)) + Load<float>(f, 0x18);
            Round(f, 0x9c, Wide(Load<float>(f, 0x3c)) + Load<float>(f, 0x1c));
            Store<unsigned>(f, 0xc, Load<unsigned>(f, 0x9c));
            Round(f, 0x4, ex);
            Round(f, 0x8, ey);
        }

        // 0x004761EB..0x00476215.
        multiply(f + 0x4, f + 0x114, f + 0x4);
        multiply(f + 0x14, f + 0x1d4, f + 0x14);
        far = Load<float>(f, 0xb8);
    }

    // 0x0047621F..0x00476256: `test ah,0x44; jnp` skips only on equal.
    void* const node = copviewcameramover->field_88;
    At<float>(node, 0x8) = far;
    if (far != At<float>(node, 0x0)) {
        At<unsigned short>(node, 0x28) = 2;
    }
    ::nfs::CodeAt<Frames475a50PlaceFn>(0x00651790u)(copviewcameramover->field_8c,
                                                    f + 0x4);
    ::nfs::CodeAt<Frames475a50PlaceFn>(0x00651790u)(copviewcameramover->field_90,
                                                    f + 0x14);

    // 0x0047625B..0x004762B8.
    auto copy = ::nfs::Named<Frames475a50CopyFn>(&::nfs::math::CopyMatrix4x4_444fe0);
    if (firstOut != nullptr) {
        copy(firstOut, f + 0xd4);
    }
    if (secondOut != nullptr) {
        copy(secondOut, f + 0x114);
    }
    if (thirdOut != nullptr) {
        copy(thirdOut, f + 0x194);
    }
    if (fourthOut != nullptr) {
        copy(fourthOut, f + 0x1d4);
    }
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00475a50, nfs::camera::Frames_475a50);
NFS_DIAGNOSTIC_CODE(0x00475a50, nfs::camera::Frames_475a50);
