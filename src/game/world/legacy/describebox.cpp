#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/array/road_array_tables.h"
#include "core/hook.h"
#include "game/world/spatial/wgrid_publication.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL CollectCellsInBox_7736e0(void* self, const float* corners, void* sink);
}  // namespace nfs::world



// Describe, DescribeBox, DescribePoint, zWorld2.obj.

namespace nfs::world {
namespace batchc5 {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Widening one operand is what keeps an expression on the coprocessor stack:
// the name `long double` over an expression made of floats does not widen it,
// and GCC is free to spill such a value as a float.
inline long double Wide(float value) { return value; }

// 0x0041B250, thiscall, `ret 0x4`, and 0x0042CBF0, thiscall, bare `ret`: the
// scratch text object's constructor and destructor.
using TextCtorFn = void* NFS_THISCALL(void* self, unsigned capacity);
using TextDtorFn = void NFS_THISCALL(void* self);

// 0x005C5E80 -- cdecl, one word, `fld [esp+4]; fsqrt; ret`. The answer stays in
// st(0) at its full width, and the original narrows it itself with the
// `fstp DWORD PTR` that follows the call.
using SqrtFn = long double(float square);
const unsigned kHalf = NFS_AT(sharedGeneralHalf);
const unsigned kTextVtable = NFS_AT(roadCellArrayTable);

// The three stores and the constructor, in the order the original does them.
void BuildText(unsigned* text) {
    text[1] = 0;
    text[2] = 0;
    text[3] = 0;
    text[0] = kTextVtable;
    CodeAt<TextCtorFn>(0x0041b250u)(text, 0x40u);
}

void DropText(unsigned* text) { CodeAt<TextDtorFn>(0x0042cbf0u)(text); }

}  // namespace batchc5

// 0x007840E0, 140 bytes, thiscall, `ret 0x8`, nothing back -- the caller at
// 0x00785624 tests its own flag byte next.
//
// The plain describe: a scratch text object, the grid at 0x009B38A8 asked
// to write the thing into it (0x0077AE80, thiscall over two words, `ret 0x8`),
// and the pair handed on to 0x00783E50 (thiscall over three words, `ret 0xC`)
// together with the owner. The text object is destroyed on the way out.
void NFS_THISCALL Describe_7840e0(void* self, void* owner, void* thing) {
    unsigned text[4];
    batchc5::BuildText(text);

    using FormatFn = void NFS_THISCALL(void* formatter, void* thing,
                                       void* text);
    ::nfs::CodeAt<FormatFn>(0x0077ae80u)(
        ::nfs::world::PublishedWGrid().activeGrid, thing, text);

    using EmitFn = void NFS_THISCALL(void* self, void* text, void* owner,
                                     void* thing);
    ::nfs::CodeAt<EmitFn>(0x00783e50u)(self, text, owner, thing);

    batchc5::DropText(text);
}

// 0x007842F0, 273 bytes, thiscall, `ret 0x8`, nothing back. No caller in the
// image; the seed is `after-return`, and the body ends on `ret 0x8` with the
// canonical prologue of 0x00784410 right behind it.
//
// A box described as a sphere: the box is two three-component points, the low
// one at +0x00 and the high one at +0x10, and what goes on is the midpoint and
// the distance from it to the low corner.
//
// The coprocessor detail is the whole of the difficulty, and it is read off the
// instructions rather than assumed:
//
//   The three sums are formed wide. Two of them are halved while still wide and
//   stored once (`fmul ds:0x8933D4; fstp DWORD PTR`); the third, z, is stored
//   as a float first (`fstp [esp+0x14]` at 0x00784358) and only then reloaded,
//   halved and stored again. Halving is exact, so the two spellings land on the
//   same bits, but the store is the original's and is kept.
//
//   The three differences are never stored. `fld [esp+0xc]; fsub [esi]` leaves
//   the value on the stack and it goes straight into the squares, so all three
//   are 80 bits wide and `Wide()` on the first operand is what keeps them there.
//
//   The squares are added z, then y, then x -- `fmul st,st(1)`, `fld st(2)`,
//   `faddp`, `fld st(3)`, `faddp` at 0x00784394..0x007843A2 -- and the order of
//   a floating-point sum is not free, so it is written the same way.
//
//   The sum is narrowed once into the argument slot (`fstp DWORD PTR [esp]`),
//   and the root comes back at full width and is narrowed by the `fstp DWORD
//   PTR [esp+0x3c]` that follows the call. That slot is the incoming second
//   argument's -- MSVC reuses it -- so it is a local here.
//
// 0x0077FAB0 (thiscall, `ret 0x4`) is asked for 0x10 on the owner in between,
// exactly as 0x00784410 asks it.
void NFS_THISCALL DescribeBox_7842f0(void* self, void* owner,
                                     const float* box) {
    unsigned text[4];
    batchc5::BuildText(text);

    using FormatFn = void NFS_THISCALL(void* formatter, const float* box,
                                       void* text);
    ::nfs::CodeAt<FormatFn>(0x0077ae80u)(
        ::nfs::world::PublishedWGrid().activeGrid, box, text);

    const float half = batchc5::Global<float>(batchc5::kHalf);

    float centre[3];
    {
        volatile float slot;
        slot = static_cast<float>((batchc5::Wide(box[0]) + box[4]) * half);
        centre[0] = slot;
        slot = static_cast<float>((batchc5::Wide(box[5]) + box[1]) * half);
        centre[1] = slot;
        slot = static_cast<float>(batchc5::Wide(box[6]) + box[2]);
        const float sum = slot;
        slot = static_cast<float>(batchc5::Wide(sum) * half);
        centre[2] = slot;
    }

    const long double dx = batchc5::Wide(centre[0]) - box[0];
    const long double dy = batchc5::Wide(centre[1]) - box[1];
    const long double dz = batchc5::Wide(centre[2]) - box[2];

    volatile float squared;
    squared = static_cast<float>((dz * dz + dy * dy) + dx * dx);
    volatile float radius;
    radius = static_cast<float>(::nfs::Named<batchc5::SqrtFn>(&::nfs::math::SquareRootRaw)(squared));

    using ReserveFn = void NFS_THISCALL(void* owner, unsigned amount);
    CodeAt<ReserveFn>(0x0077fab0u)(owner, 0x10u);

    using EmitFn = void NFS_THISCALL(void* self, void* text, void* owner,
                                     const float* centre, float radius);
    ::nfs::CodeAt<EmitFn>(0x00784170u)(self, text, owner, centre, radius);

    batchc5::DropText(text);
}

// 0x00784410, 218 bytes, thiscall, `ret 0xC`, nothing back -- the caller at
// 0x007893CB pops and writes its own flag byte next.
//
// The mirror of the body above: a point and a radius described as the box
// around them. The box is eight words on the stack, and only six of them are
// written -- +0x0C and +0x1C are left as they were found, and the original
// leaves them too. Each of the six is formed by one coprocessor operation and
// stored straight down with `fstp DWORD PTR`, so each is narrowed exactly once.
//
// Only x and z move: the y of both corners is set to zero, which is what makes
// this a footprint rather than a box. The high corner is written `fld radius;
// fadd [esi]` -- the radius first -- and addition of two loads is commutative
// to the bit, so the order here follows the original's reading rather than its
// operand order.
//
// The formatter for a box is 0x007736E0 (thiscall over two words, `ret 0x8`),
// not the 0x0077AE80 the other three use.
void NFS_THISCALL DescribePoint_784410(void* self, void* owner,
                                       const float* point, float radius) {
    unsigned text[4];
    batchc5::BuildText(text);

    float bounds[8];
    bounds[0] = static_cast<float>(batchc5::Wide(point[0]) - radius);
    bounds[2] = static_cast<float>(batchc5::Wide(point[2]) - radius);
    bounds[5] = 0.0f;
    bounds[1] = 0.0f;
    bounds[4] = static_cast<float>(batchc5::Wide(radius) + point[0]);
    bounds[6] = static_cast<float>(batchc5::Wide(radius) + point[2]);

    using FormatFn = void NFS_THISCALL(void* formatter, const float* bounds,
                                       void* text);
    ::nfs::Named<FormatFn>(&::nfs::world::CollectCellsInBox_7736e0)(
        ::nfs::world::PublishedWGrid().activeGrid, bounds, text);

    using ReserveFn = void NFS_THISCALL(void* owner, unsigned amount);
    CodeAt<ReserveFn>(0x0077fab0u)(owner, 0x10u);

    using EmitFn = void NFS_THISCALL(void* self, void* text, void* owner,
                                     const float* point, float radius);
    ::nfs::CodeAt<EmitFn>(0x00784170u)(self, text, owner, point, radius);

    batchc5::DropText(text);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007840e0, nfs::world::Describe_7840e0);
NFS_DIAGNOSTIC_CODE(0x007840e0, nfs::world::Describe_7840e0);
NFS_BIND_CODE(0x007842f0, nfs::world::DescribeBox_7842f0);
NFS_DIAGNOSTIC_CODE(0x007842f0, nfs::world::DescribeBox_7842f0);
NFS_BIND_CODE(0x00784410, nfs::world::DescribePoint_784410);
NFS_DIAGNOSTIC_CODE(0x00784410, nfs::world::DescribePoint_784410);
