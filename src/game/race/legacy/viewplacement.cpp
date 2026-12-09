#include "core/original_data/shared/camera_support_tables.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);;
using TransformVector_401670Fn = void(const void* vector, const void* matrix, void* out);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::math {
int TableAngle(float a, float b);
void ToViewSpace(const float* point, float* result, const void* view);
void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);
}  // namespace nfs::math
namespace nfs::world {
void* FindByCode_722840(int code);
}  // namespace nfs::world



// 0x005E44D0, 508 bytes. stdcall -- `ret 0xC` for three stack words and no
// incoming ecx -- answering true or false in al. Two callers, both in
// frontend/uitrackmapstreamerinit.cpp: 0x005481C0 and 0x00548300.
//
// It answers where a collection sits on the map and which way it faces:
//
//   the first word names the collection;
//   the second is a two-float buffer that takes the place in view space;
//   the third is one float that takes the heading in degrees.
//
// It is the map-facing twin of nfs::attrib::ReadPlaceAndFacing_5e4df0 --
// attrib/placement.cpp -- and the two are worth reading together, because
// everything between the two attribute reads is the same in both. The
// attributes are the same two: 0x9F743A0E is `Position`, twelve bytes, and
// 0x5A6A57C6 is `Rotation`, four. Where that one hands the caller a facing
// vector, this one turns the vector into an angle and stops.
//
//   the place. `Position` is taken as two components -- the first as a word,
//   the second through the coprocessor -- and handed to 0x00567510,
//   nfs::math::ToViewSpace, along with the view record 0x00722840 answers for
//   the code 0x7D0. That call, not this body, is what fills the caller's
//   buffer; ToViewSpace writes two floats and reads two, so a two-float buffer
//   is what is passed;
//
//   the facing. The unit vector along the third axis, turned about the second
//   by `Rotation` scaled by 0x008A3874 -- which is -1/360, so the attribute is
//   in degrees and the turn is in turns. The product goes down into a slot
//   before it is passed, because at -O3 a product of two floats stays on the
//   register stack at full width and the original passes the rounded one;
//
//   the heading. 0x0045DED0, nfs::math::TableAngle, is asked for the angle of
//   the turned vector's third component against the negated first, and the
//   answer's low sixteen bits are taken ZERO-extended -- `movzx edx,ax` at
//   0x005E4688 -- so the heading comes out in [0, 360) rather than
//   (-180, 180]. The scale after it, 0x00894958, is 360/65536.
//
// The identity matrix is built twice by the original: `rep movsd` brings
// sixteen words over from 0x008A3028 and the sixteen stores after it write the
// same sixteen words again. 0x008A3028 IS the identity, so the copy changes
// nothing and only the second of the two is written here -- the same reading
// attrib/placement.cpp gives it.
//
// Both calls at the end are made with one block as source and as result:
// 0x005C6BB0 turns the matrix in place and 0x00401670 turns the vector in
// place. Both are ours, both tolerate it, and both are reached by address,
// because that is how the original reaches them.
//
// The MSVC exception frame -- `push -1; push 0x00875128; push fs:0` and the
// trylevel walked 0 -> -1 -- is not reproduced. Nor is MSVC's habit of
// borrowing the first argument's slot as scratch for the turn and for the
// angle; both values are ordinary locals here.
//
// Subsystem: not proven, so unknown/. Its callees name three subsystems and
// none of them a majority -- four calls into attrib/, three into math/, two
// into unknown/ -- both callers are in frontend/uitrackmapstreamerinit.cpp, and
// it is in no vtable. The shape it shares with attrib/placement.cpp is not one
// of the three kinds of evidence, and neither is the address it sits at.

namespace nfs::race {
namespace {

// 0x00454810 -- attrib::GetValuePtr. thiscall, two stack words, `ret 0x8`.
using GetValuePtrFn = void* NFS_THISCALL(void* owner, unsigned key, int index);

// 0x006269B0 -- attrib::DefaultValuePtr. cdecl, one word, bare `ret`.
using DefaultValuePtrFn = void*(unsigned size);

// 0x0045A430 -- attrib::HandleRelease. thiscall, no stack words.
using HandleReleaseFn =
    void NFS_THISCALL(::nfs::attrib::CollectionHandle* self);

// 0x00722840 -- nfs::world::FindByCode_722840, world/unlink.cpp. cdecl,
// one word, and it may answer null.
using FindByCodeFn = void*(int code);

// 0x00567510 -- nfs::math::ToViewSpace, math/vecmid.cpp. cdecl, three words.
using ToViewSpaceFn = void(const float* point, float* result, const void* view);

// 0x005C6BB0 -- nfs::math::TurnRowsAboutSecondAxis, math/geom12.cpp. cdecl,
// three words; the source may be the result.
using TurnRowsFn = void(const void* source, float turns, void* result);

// 0x00401670 -- UMath::Rotate, ours. cdecl, three words; the vector may be
// the result.
using RotateFn = void(const float* vector, const void* matrix, float* result);

// 0x0045DED0 -- nfs::math::TableAngle, math/tableangle.cpp. cdecl, two floats,
// a signed sixteen-bit binary angle in ax.
using TableAngleFn = int(float first, float second);

constexpr unsigned kPositionAttribute = 0x9f743a0eu;
constexpr unsigned kRotationAttribute = 0x5a6a57c6u;
constexpr int kViewCode = 0x7d0;

// -1/360: the attribute is in degrees, TurnRowsAboutSecondAxis takes turns,
// and the sign is the change of hand.
inline float TurnsPerDegree() {
    return *reinterpret_cast<const float*>(NFS_AT(rdata_008A3874));
}

// 360/65536: a packed sixteen-bit angle into degrees.
inline float DegreesPerUnit() {
    return *reinterpret_cast<const float*>(NFS_AT(packedAngleDegreesPerUnit));
}

// The attribute of that width, or the shared default when the handle has not
// got it.
inline const float* Attribute(::nfs::attrib::CollectionHandle* handle,
                              unsigned key, unsigned size) {
    if (void* const value =
            ::nfs::Named<GetValuePtrFn>(&::nfs::attrib::GetValuePtr)(handle, key, 0)) {
        return static_cast<const float*>(value);
    }
    return static_cast<const float*>(
        ::nfs::Named<DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(size));
}

}  // namespace

// 0x005E44D0.
bool NFS_THISCALL ReadViewPlaceAndHeading_5e44d0(void* /*self*/, unsigned collection_key,
                                                 float* place, float* heading) {
    ::nfs::attrib::CollectionHandle handle;
    ::nfs::attrib::CollectionHandle::BindGameplay(&handle, collection_key);

    if (handle.collection == nullptr) {
        ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
        return false;
    }

    const float* const position =
        Attribute(&handle, kPositionAttribute, 12u);
    void* const view = ::nfs::Named<FindByCodeFn>(&::nfs::world::FindByCode_722840)(kViewCode);

    // The first component is moved as a word and the second through the
    // coprocessor, which is how the original moves them; a word that has been
    // through the coprocessor is not the same word.
    float point[2];
    __builtin_memcpy(&point[0], &position[0], sizeof point[0]);
    point[1] = position[1];
    ::nfs::Named<ToViewSpaceFn>(&::nfs::math::ToViewSpace)(point, place, view);

    float matrix[16];
    matrix[0x0] = 1.0f; matrix[0x1] = 0.0f; matrix[0x2] = 0.0f; matrix[0x3] = 0.0f;
    matrix[0x4] = 0.0f; matrix[0x5] = 1.0f; matrix[0x6] = 0.0f; matrix[0x7] = 0.0f;
    matrix[0x8] = 0.0f; matrix[0x9] = 0.0f; matrix[0xa] = 1.0f; matrix[0xb] = 0.0f;
    matrix[0xc] = 0.0f; matrix[0xd] = 0.0f; matrix[0xe] = 0.0f; matrix[0xf] = 1.0f;

    float facing[3];
    facing[0] = 0.0f;
    facing[1] = 0.0f;
    facing[2] = 1.0f;

    const float* const rotation = Attribute(&handle, kRotationAttribute, 4u);
    volatile float slot = rotation[0] * TurnsPerDegree();
    const float turns = slot;

    ::nfs::Named<TurnRowsFn>(&::nfs::math::TurnRowsAboutSecondAxis)(matrix, turns, matrix);
    ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(facing, matrix, facing);

    const unsigned short angle = static_cast<unsigned short>(
        ::nfs::Named<TableAngleFn>(&::nfs::math::TableAngle)(-facing[0], facing[2]));
    *heading = static_cast<float>(angle) * DegreesPerUnit();

    ::nfs::Named<HandleReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return true;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e44d0, nfs::race::ReadViewPlaceAndHeading_5e44d0);
NFS_DIAGNOSTIC_CODE(0x005e44d0, nfs::race::ReadViewPlaceAndHeading_5e44d0);
