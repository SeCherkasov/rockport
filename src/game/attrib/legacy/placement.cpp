#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// One body: the place and the facing of whatever collection the loader is
// reading, handed back through two three-float buffers the caller owns.
//
// The convention is thiscall and the object is the loader singleton itself.
// That is not read off the body -- it never touches ecx of its own -- but off
// the first instruction after the frame, which calls 0x005E4CF0 with the ecx
// it was given, and off the only caller: 0x0073393E loads 0x0091E00C into ecx,
// guards it against nought there, and calls with it.  Declaring this cdecl
// would leave the loader in whatever ecx our own caller happened to have.
//
// Both keys resolve in the name table, and between them they say what the two
// buffers are: 0x9F743A0E is `Position` and 0x5A6A57C6 is `Rotation`.
//
// The place is not copied straight across.  The attribute is three floats and
// the buffer takes them permuted and with one sign flipped -- {-y, z, x} --
// which is the change of hand between the database's axes and the game's.
// The original moves each of the three through the coprocessor into a scratch
// slot and then copies the slot into the buffer as an integer word; the two
// steps together are one float store, and one float store is what stands here.
//
// The facing is built rather than read: the unit vector along the third axis,
// turned about the second by the `Rotation` attribute.  The turn arrives in
// turns, not degrees -- 0x008A3874 is -1/360, and TurnRowsAboutSecondAxis
// takes turns, so the attribute is in degrees and the sign is reversed with
// the same change of hand as the place.  The product is put down in a slot
// before it is passed, because at -O3 a product of two floats stays on the
// register stack at full width and the original passes the rounded one.
//
// The matrix it is turned in is the identity.  MSVC builds it twice: `rep
// movsd` brings sixteen words over from 0x008A3028 and the sixteen stores
// after it write the same sixteen words again.  0x008A3028 IS the identity
// matrix -- every word of the copy is overwritten with the value it already
// had -- so only the second of the two is written here; reproducing the first
// as well would put sixteen word writes under sixteen float writes of the same
// places, which is a strict-aliasing pair for no gain.
//
// Both calls at the end are made with the same block as source and as result:
// 0x005C6BB0 turns the matrix in place and 0x00401670 turns the vector in
// place.  Both are ours and both tolerate it, and both say so where they are
// defined -- geom12.cpp takes the component it is about to overwrite into a
// local first, and math/rigidbody.cpp records that UMath::Rotate reads all
// three components into its own frame before it writes anything.  They are
// reached by address, not by name, because that is how the original reaches
// them.
//
// The MSVC exception frame is dropped for the reason the rest of this
// directory drops it: the module is built -fno-exceptions and nothing here can
// throw.

namespace nfs::attrib {
namespace {

// 0x005E4CF0, ours (attrib/scopedreads.cpp, ResolveCollectionName_5e4cf0) --
// thiscall, no stack arguments.
using ResolveNameFn = unsigned NFS_THISCALL(void* self);

// 0x005C6BB0, ours (math/geom12.cpp, TurnRowsAboutSecondAxis) -- cdecl,
// (source, turns, result), and source may be result.
using TurnRowsFn = void(const void* source, float turns, void* result);

// 0x00401670, UMath::Rotate, ours (math/rigidbody.cpp) -- cdecl,
// (vector, matrix, result), and vector may be result.
using RotateFn = void(const float* vector, const void* matrix, float* result);

constexpr unsigned kResolveName = 0x005e4cf0u;
constexpr unsigned kTurnRows = 0x005c6bb0u;
constexpr unsigned kRotate = 0x00401670u;

// -1/360, the scale that takes the attribute's degrees to the turns
// TurnRowsAboutSecondAxis wants, sign included.
inline float TurnsPerDegree() {
    return *reinterpret_cast<const float*>(NFS_AT(rdata_008A3874));
}

// The attribute of that width, or the shared default when the handle has not
// got it.  The owner is the handle, as it is everywhere else in this
// directory.
inline const float* Attribute(CollectionHandle* handle, unsigned key,
                              unsigned size) {
    if (void* const value = GetValuePtr(handle, key, 0)) {
        return static_cast<const float*>(value);
    }
    return static_cast<const float*>(DefaultValuePtr(size));
}

}  // namespace

// 0x005E4DF0, thiscall, two stack arguments, `ret 0x8`.
//
// The only caller, 0x0073394A, does not read eax afterwards -- the next
// instruction loads it from 0x00926064 -- so the body is declared void.
void NFS_THISCALL ReadPlaceAndFacing_5e4df0(void* self, float* place,
                                            float* facing) {
    const unsigned collection_key =
        CodeAt<ResolveNameFn>(kResolveName)(self);

    CollectionHandle handle;
    CollectionHandle::BindGameplay(&handle, collection_key);

    const float* const position = Attribute(&handle, 0x9f743a0eu, 12);
    place[0] = -position[1];
    place[1] = position[2];
    place[2] = position[0];

    float matrix[16];
    matrix[0x0] = 1.0f; matrix[0x1] = 0.0f; matrix[0x2] = 0.0f; matrix[0x3] = 0.0f;
    matrix[0x4] = 0.0f; matrix[0x5] = 1.0f; matrix[0x6] = 0.0f; matrix[0x7] = 0.0f;
    matrix[0x8] = 0.0f; matrix[0x9] = 0.0f; matrix[0xa] = 1.0f; matrix[0xb] = 0.0f;
    matrix[0xc] = 0.0f; matrix[0xd] = 0.0f; matrix[0xe] = 0.0f; matrix[0xf] = 1.0f;

    facing[0] = 0.0f;
    facing[1] = 0.0f;
    facing[2] = 1.0f;

    const float* const rotation = Attribute(&handle, 0x5a6a57c6u, 4);
    volatile float slot = rotation[0] * TurnsPerDegree();
    const float turns = slot;

    CodeAt<TurnRowsFn>(kTurnRows)(matrix, turns, matrix);
    CodeAt<RotateFn>(kRotate)(facing, matrix, facing);

    HandleRelease(&handle);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005e4df0, nfs::attrib::ReadPlaceAndFacing_5e4df0);
NFS_DIAGNOSTIC_CODE(0x005e4df0, nfs::attrib::ReadPlaceAndFacing_5e4df0);
