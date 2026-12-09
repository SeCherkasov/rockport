#include "core/original_data/shared/camera_support_tables.h"
#include "game/render/device/resources.h"
#include "game/math/vectors/vector_transform.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float LargerThenCapped(float left, float right, float cap);;
using LargerThenCappedFn = float(float left, float right, float cap);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void NFS_THISCALL Destroy_470a10(void* self);
void NFS_THISCALL LinkCurveRecords_4787c0(void* self, void* block);
}  // namespace nfs::camera
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void NFS_STDCALL BlendOne(float* result, const float* to, const float* from, float amount);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::message {
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
}  // namespace nfs::world



// Bodies of zCamera.obj that have no file of their own yet.

// zWorld2.obj / zCamera.obj: the spline of a road segment, and projecting a
// point through a view onto the screen plane.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0045ED20 (bMulMatrix, a jump to 0x006BD940, D3DXVec3Transform: sixteen
// bytes out).
// 0x0045DB30 (bSin) and 0x0045DBF0 (bCos) of a packed angle, cdecl, the
// answer wide in st(0).
using Angle467160Fn = long double(unsigned angle);

}  // namespace

// 0x00467160, 206 bytes. The point is carried through the view matrix at
// this (0x0045ED20, four floats out). A depth equal to 0.0 (0x00890968;
// `fucompp; test ah,0x44; jp` at 0x0046718F, so NaN goes on) answers
// (0, 0). Otherwise, with inv = 1 / depth wide (1.0 at 0x0089096C), the
// half angle = word +0xC4 >> 1, px = x * inv and py = inv * y rounded,
// s = sin rounded, t = s / cos rounded, a = [0x00982BE8] * t rounded and
// q = a / [0x00982BE4] wide: the answer is (px / t, py / q). Thiscall,
// `ret 0x8`.
void NFS_THISCALL Project_467160(void* self, const float* point, float* out) {
    float projected[4];
    ::nfs::math::eMulVector3(projected, self, point);
    if (projected[2] == Global<const float>(NFS_AT(sharedFloatZero))) {
        out[0] = 0.0f;
        out[1] = 0.0f;
        return;
    }
    const long double inverse =
        static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) /
        projected[2];
    const unsigned angle =
        static_cast<unsigned>(At<unsigned short>(self, 0xc4)) >> 1;
    volatile float across = static_cast<long double>(projected[0]) * inverse;
    volatile float down = inverse * static_cast<long double>(projected[1]);
    volatile float sine =
        ::nfs::CodeAt<Angle467160Fn>(0x0045db30u)(angle);
    volatile float tangent =
        static_cast<long double>(sine) /
        ::nfs::CodeAt<Angle467160Fn>(0x0045dbf0u)(angle);
    volatile float width =
        static_cast<long double>(::nfs::render::DeviceResources::BackbufferHeight()) *
        static_cast<long double>(tangent);
    const long double height = static_cast<long double>(width) /
        static_cast<long double>(::nfs::render::DeviceResources::BackbufferWidth());
    out[0] = static_cast<float>(static_cast<long double>(across) / tangent);
    out[1] = static_cast<float>(static_cast<long double>(down) / height);
}

}  // namespace nfs::world

// zCamera.obj: a camera target's world matrix.

namespace nfs::world {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

long double Wide(float value) {
    return value;
}

}  // namespace


}  // namespace nfs::world

// zCamera.obj: a camera anchor taking a new frame.

namespace nfs::world {
// 0x0046D3F0, 271 bytes. The distance (0x0045F340) from the old position +0
// to the matrix's (second stack word) row +0x30 is taken first; the matrix
// is copied to +0x10 (0x00444FE0) with its row +0x40..+0x48 cleared, the
// position +0 set from that row and the velocity +0x50 from the third word.
// The speed +0x70 becomes the length of the velocity ((z*z + y*y) + x*x).
// Only with the elapsed time (first word) above zero and the distance over
// it below [0x00894AE4] is the acceleration +0x60 the speed change over the
// time along X, carried through the matrix +0x10 (0x0045ED20, 16 bytes
// written); otherwise +0x60..+0x68 are cleared. The fourth word is unused.
// Thiscall, `ret 0x10`.
using Frame46d3f0DistanceFn = long double(const void* a, const float* b);
using Frame46d3f0CopyFn = void(void* out, const void* in);

void NFS_THISCALL Update_46d3f0(void* self, float elapsed,
                                const unsigned char* matrix,
                                const float* velocity, unsigned) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    const float* const row = reinterpret_cast<const float*>(matrix + 0x30);
    volatile float distance =
        ::nfs::CodeAt<Frame46d3f0DistanceFn>(0x0045f340u)(self, row);
    ::nfs::Named<Frame46d3f0CopyFn>(&::nfs::math::CopyMatrix4x4_444fe0)(at + 0x10, matrix);
    At<unsigned>(at, 0x48) = 0;
    At<unsigned>(at, 0x44) = 0;
    At<unsigned>(at, 0x40) = 0;
    ::nfs::CopyWords(at + 0x0, &row[0], 1);
    At<float>(at, 0x4) = row[1];
    At<float>(at, 0x8) = row[2];
    ::nfs::CopyWords(at + 0x50, &velocity[0], 1);
    At<float>(at, 0x54) = velocity[1];
    At<float>(at, 0x58) = velocity[2];
    const float old_speed = At<float>(at, 0x70);
    const long double x = velocity[0];
    const long double z = At<float>(at, 0x58);
    const long double y = At<float>(at, 0x54);
    volatile float speed = SquareRoot((z * z + y * y) + x * x);
    const float narrowed = speed;
    At<float>(at, 0x70) = narrowed;
    if (!(elapsed > NFS_OBJ(sharedFloatZero))) {
        At<unsigned>(at, 0x68) = 0;
        At<unsigned>(at, 0x64) = 0;
        At<unsigned>(at, 0x60) = 0;
        return;
    }
    const long double inverse = Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / elapsed;
    if (!(Wide(distance) * inverse < NFS_OBJ(sharedFloat300))) {
        At<unsigned>(at, 0x68) = 0;
        At<unsigned>(at, 0x64) = 0;
        At<unsigned>(at, 0x60) = 0;
        return;
    }
    float change[4];
    change[0] = (Wide(narrowed) - old_speed) * inverse;
    change[1] = 0.0f;
    change[2] = 0.0f;
    change[3] = 0.0f;
    ::nfs::math::eMulVector3(
        reinterpret_cast<float*>(at + 0x60),
        reinterpret_cast<const float*>(at + 0x10), change);
}

}  // namespace nfs::world

// zCamera.obj / zWorld.obj: a point-array constructor, and whether a car
// should show rain.

namespace nfs::world {
namespace {
using Base46f360Fn = void NFS_THISCALL(void* self, unsigned stride,
                                       unsigned count);

}  // namespace

// 0x0046F360, 158 bytes. Constructor over `count` 16-byte points: the base
// (0x00653960 with 16 and the count), vtable 0x00894BA4, the buffer of
// count * 16 bytes (0x00652AD0) at +0x08 cleared a dword and then a byte
// at a time, and its first point copied to +0x20..+0x28 and +0x10..+0x18
// (x as a word, y and z through the register stack). The EH frame only
// unwinds. Thiscall, `ret 0x4`, answers this.
void* NFS_THISCALL Construct_46f360(void* self, unsigned count) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    ::nfs::CodeAt<Base46f360Fn>(0x00653960u)(self, 0x10u, count);
    const unsigned bytes = count << 4;
    At<unsigned>(at, 0x0) = NFS_AT(cameraSampleBufferDispatch);
    void* const buffer = ::nfs::memory::runtime::Allocate(bytes);
    ::nfs::StoreWord<void*>(at, 0x8, buffer);
    ::nfs::FillBlock(buffer, 0u, bytes);
    const float* first = At<const float*>(at, 0x8);
    At<unsigned>(at, 0x20) = *reinterpret_cast<const unsigned*>(first);
    At<float>(at, 0x24) = first[1];
    At<float>(at, 0x28) = first[2];
    first = At<const float*>(at, 0x8);
    At<unsigned>(at, 0x10) = *reinterpret_cast<const unsigned*>(first);
    At<float>(at, 0x14) = first[1];
    At<float>(at, 0x18) = first[2];
    return self;
}

}  // namespace nfs::world

namespace nfs::world {
namespace {

using Blend46f410Fn = void NFS_STDCALL(float* result, const float* to,
                                       const float* from, float along);

}  // namespace

// 0x0046F410, 141 bytes. Samples a key table: count +0x00, start +0x04,
// rate +0x0C, words +0x10. The position (t - start) * rate is rounded into
// the argument slot by `fst` and truncated wide (0x007C4B80). Before the
// table the first word is copied out, at or past the last key the last
// one; otherwise the whole part, one less when it lies strictly above the
// rounded position (`test ah,0x41; jne`), leaves a fraction that blends
// the key and the next (0x00653620). Thiscall, `ret 0x8`.
void NFS_THISCALL Sample_46f410(void* self, float* out, float t) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    const int count = At<int>(at, 0x0);
    const long double wide =
        (static_cast<long double>(t) - At<float>(at, 0x4)) *
        At<float>(at, 0xc);
    volatile float position = wide;
    const int index = ::nfs::math::IntegerConversion::ToInt32(wide);
    const float* const keys = At<const float*>(at, 0x10);
    if (index < 0) {
        __builtin_memcpy(out, keys, 4);
        return;
    }
    if (index >= count - 1) {
        __builtin_memcpy(out, keys + (count - 1), 4);
        return;
    }
    const float rounded = position;
    long double whole = index;
    if (whole > rounded) {
        whole -= Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    }
    volatile float along = rounded - whole;
    ::nfs::Named<Blend46f410Fn>(&::nfs::math::BlendOne)(out, keys + index + 1,
                                              keys + index, along);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x004788E0, 64 bytes. Message handler: the id 0x0003B211 goes to
// 0x00478890 and the ids 0x8003B200..0x8003B203 (unsigned) to 0x004787C0,
// both thiscall on the object at 0x008EE320 with the message, `ret 0x4`,
// and both answer 1; any other id answers 0. Cdecl, bare `ret` (table
// 0x008F7DD8 slot 17).
using Handle4788e0Fn = void NFS_THISCALL(void* self, void* message);

int Handle_4788e0(unsigned* message) {
    const unsigned id = message[0];
    if (id == 0x0003b211u) {
        ::nfs::Named<Handle4788e0Fn>(&::nfs::camera::AppendNodes)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), message);
        return 1;
    }
    if (id <= 0x8003b1ffu || id > 0x8003b203u) {
        return 0;
    }
    ::nfs::Named<Handle4788e0Fn>(&::nfs::camera::LinkCurveRecords_4787c0)(
        reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), message);
    return 1;
}

}  // namespace nfs::world

// zCamera.obj: whether a vehicle sits inside a camera's view window.

namespace nfs::world {
// 0x0047A2F0, 410 bytes. The vehicle (second stack word) must find its part
// (interface 0x004038E0) whose slot 0x24 record has a +0x1C owner answering
// (slot 0x70) this's view word +0x94. The view (this's first word) holds a
// direction at +0 and a height at +0x10; the vehicle's slot 0x90 must be
// within the limits' (third) +4 of that height, and the dot product of the
// normalised direction with the normalised (z, -x, y) of the vehicle's slot
// 4 object's slot 0x68 vector must not be below the limits' +0. The
// vehicle's position (slot 0xC) seated as (z, -x, y) is transformed by the
// matrix (first word, 0x0045ED20, a 16-byte answer) and projected by the
// limits (0x0047A200); both coordinates must be unchanged by a clamp to
// 0..1 (0x00402060). Thiscall, `ret 0xc`.
using Inside47a2f0FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Inside47a2f0QueryFn = void* NFS_THISCALL(void* self);
using Inside47a2f0IntFn = int NFS_THISCALL(void* self);
using Inside47a2f0WideFn = long double NFS_THISCALL(void* self);
using Inside47a2f0OutFn = void NFS_THISCALL(void* self, float* out);
using Inside47a2f0NormaliseFn = void(float* out, const float* in);
using Inside47a2f0ProjectFn = void NFS_THISCALL(const float* limits,
                                                const float* point, float* x,
                                                float* y);
using Inside47a2f0ClampFn = float(float value, float low, float high);

bool NFS_THISCALL Inside_47a2f0(void* self, const float* matrix,
                                void* vehicle, const float* limits) {
    void* const part = ::nfs::Named<Inside47a2f0FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(vehicle, 0x4), CodeAddress(0x004038e0u));
    if (part == nullptr) {
        return false;
    }
    void* const record = Slot<Inside47a2f0QueryFn>(part, 0x24)(part);
    if (record == nullptr) {
        return false;
    }
    void* const owner = At<void*>(record, 0x1c);
    if (owner == nullptr) {
        return false;
    }
    const int wanted = At<int>(At<void*>(self, 0x0), 0x94);
    if (Slot<Inside47a2f0IntFn>(owner, 0x70)(owner) != wanted) {
        return false;
    }
    const float height = At<float>(At<void*>(self, 0x0), 0x10);
    const long double level =
        Slot<Inside47a2f0WideFn>(vehicle, 0x90)(vehicle);
    if (__builtin_fabsl(Wide(height) - level) > limits[1]) {
        return false;
    }
    float direction[3];
    ::nfs::Named<Inside47a2f0NormaliseFn>(&::nfs::math::NormaliseThree)(
        direction, static_cast<const float*>(At<void*>(self, 0x0)));
    void* const body = Slot<Inside47a2f0QueryFn>(vehicle, 0x4)(vehicle);
    float heading[3];
    Slot<Inside47a2f0OutFn>(body, 0x68)(body, heading);
    float seated[3];
    ::nfs::CopyWords(&seated[0], &heading[2], 1);
    seated[1] = -heading[0];
    ::nfs::CopyWords(&seated[2], &heading[1], 1);
    float facing[3];
    ::nfs::Named<Inside47a2f0NormaliseFn>(&::nfs::math::NormaliseThree)(facing, seated);
    const long double dot = Wide(facing[2]) * direction[2] +
                            Wide(facing[1]) * direction[1] +
                            Wide(direction[0]) * facing[0];
    if (dot < limits[0]) {
        return false;
    }
    const float* const spot = static_cast<const float*>(
        Slot<Inside47a2f0QueryFn>(vehicle, 0xc)(vehicle));
    float placed[3];
    ::nfs::CopyWords(&placed[0], &spot[2], 1);
    placed[1] = -spot[0];
    placed[2] = spot[1];
    // D3DXVec3Transform behind 0x0045ED20 writes a four-float answer.
    float moved[4];
    ::nfs::math::eMulVector3(moved, matrix, placed);
    float x;
    float y;
    ::nfs::CodeAt<Inside47a2f0ProjectFn>(0x0047a200u)(limits, moved, &x, &y);
    if (!(x == ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(x, 0.0f, 1.0f))) {
        return false;
    }
    return y == ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(y, 0.0f, 1.0f);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00467160, nfs::world::Project_467160);
NFS_DIAGNOSTIC_CODE(0x00467160, nfs::world::Project_467160);
NFS_BIND_CODE(0x0046d3f0, nfs::world::Update_46d3f0);
NFS_DIAGNOSTIC_CODE(0x0046d3f0, nfs::world::Update_46d3f0);
NFS_BIND_CODE(0x0046f360, nfs::world::Construct_46f360);
NFS_DIAGNOSTIC_CODE(0x0046f360, nfs::world::Construct_46f360);
NFS_BIND_CODE(0x0046f410, nfs::world::Sample_46f410);
NFS_DIAGNOSTIC_CODE(0x0046f410, nfs::world::Sample_46f410);
NFS_BIND_CODE(0x004788e0, nfs::world::Handle_4788e0);
NFS_DIAGNOSTIC_CODE(0x004788e0, nfs::world::Handle_4788e0);
NFS_BIND_CODE(0x0047a2f0, nfs::world::Inside_47a2f0);
NFS_DIAGNOSTIC_CODE(0x0047a2f0, nfs::world::Inside_47a2f0);
