#include "game/math/vectors/vector_transform.h"
#include "game/frontend/resources/geometry_slot_pools.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);;
using Reset_6c0a30Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::render

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::render {
}  // namespace nfs::render



// 0x00582870 and 0x00582A70 -- the two quad emitters of the front end's
// "EPoly" slot list. Both live in the run that opens the pool named
// 'FERenderEPolySlotPoolOverflow' (0x008A0788), and apart from how the second
// texture stage gets its coordinates the two bodies are the same instruction
// for instruction.
//
// What they do, in the order the original does it:
//
//   1. take a slot. The main pool is the object at 0x0091CFA0; while its used
//      count (+0x18) has not reached its capacity (+0x2C) the slot comes from
//      0x0045F2C0. Once it has, the overflow pool at 0x0091CFA4 is opened on
//      first need -- 0xC0 bytes a slot, 0x200 slots, named by the literal at
//      0x008A0788 -- with bit 4 taken out of its flag word at +0x14, and every
//      further slot comes out of it through 0x00465F70.
//
//      The two allocators can both answer null, and the original does not
//      test for it: the stores below run on whatever came back. That is the
//      original's behaviour on an exhausted overflow pool and it is kept. The
//      `xor eax,eax` on the null path of the disassembly is not a second
//      value -- eax equals esi on both paths -- so nothing here writes a
//      literal null and the compiler is given no null to reason from.
//
//   2. hang it on the list `this` owns. The sentinel is at self+0x18, the tail
//      pointer at self+0x1C and the count at self+0x20. The new slot's next
//      (+0x00) is the sentinel, its prev (+0x04) is the old tail, and the old
//      tail's next becomes the slot.
//
//   3. fill the four corners. The slot's payload starts at +0x10 and holds
//      four sixteen-byte vertices. The corners are laid out
//      (left,top) (right,top) (right,bottom) (left,bottom), each carrying the
//      same depth in its third word.
//
//   4. transform each vertex in place through 0x0045ED20 -- a five-byte relay
//      onto 0x006BD940, which is D3DXVec3Transform out of d3dx9_26.dll. It
//      answers a D3DXVECTOR4, sixteen bytes, so the fourth word of each vertex
//      is the w it leaves behind; the basis is the matrix at self+0x30. The
//      call passes the vertex as both source and destination, which is the
//      original's own aliasing and not ours.
//
//   5. put the depth back. The transform overwrote the third word of every
//      vertex, and the original writes the incoming depth over it again.
//
//   6. fill the two texture stages at +0x40 and +0x60, the four colours at
//      +0x80 from the array the caller hands over, the kind byte 5 at +0x90
//      and the live byte 1 at +0x91.
//
// Where the two differ: 0x00582A70 takes the second stage as a rectangle --
// u0, v0, u1, v1 -- and spreads it over the corners exactly as it spreads the
// first stage. 0x00582870 takes it as four explicit corner pairs. That is the
// whole of the difference, and it is why 0x00582870 has sixteen arguments plus
// four and 0x00582A70 has twelve plus four.
//
// Conventions: `this` in ecx, `ret 0x50` on 0x00582870 (twenty stack words)
// and `ret 0x40` on 0x00582A70 (sixteen). Both leave in eax the fourth colour
// word, which is what fell out of the last read of the colour array; the one
// caller the database knows -- 0x0059A4E1 in 0x0059A060 -- does not read it,
// and it is reproduced anyway because 0x00582A70 has no direct caller at all
// and is reached through a table.
//
// Every coordinate, texture coordinate and colour here is moved by the
// original with `mov` and never touched by the coprocessor, so they are words
// on this side too. Writing them as floats would put them through the x87
// stack, and a word that has been through the coprocessor is not the same
// word: a signalling NaN comes back quiet.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x006C0A30: clears a freshly taken slot to its resting values. thiscall.
// Replaced by nfs::render::Reset_6c0a30, hence CodeAt.
using ResetSlotFn = void* NFS_THISCALL (void* payload);

// 0x0045ED20: `jmp 0x006BD940`, that is D3DXVec3Transform(out, basis, in).
// cdecl, three stack words, and it writes sixteen bytes through `out`.
// The math owner now provides the transform directly as eMulVector3.

// Step 1. Null is a possible answer and the original does not check for it.
// Steps 1 and 2 together, up to and including the splice. Answers the payload
// of the new slot, which is the slot itself plus 0x10.
void* OpenSlot(void* self, void* firstTail, void* secondTail) {
    void* const slot = GeometrySlotPools::AllocatePolygon();
    if (slot != nullptr) {
        ::nfs::Named<::nfs::render::Reset_6c0a30Fn>(&::nfs::render::Reset_6c0a30)(
            static_cast<unsigned char*>(slot) + 0x10);
        At<void*>(slot, 0xb4) = nullptr;
    }

    At<void*>(slot, 0xb0) = firstTail;
    At<void*>(slot, 0xb4) = secondTail;

    void* const tail = At<void*>(self, 0x1c);
    At<void*>(tail, 0x00) = slot;
    At<void*>(self, 0x1c) = slot;
    At<void*>(slot, 0x04) = tail;
    At<void*>(slot, 0x00) = static_cast<unsigned char*>(self) + 0x18;
    At<unsigned>(self, 0x20) += 1u;

    return static_cast<unsigned char*>(slot) + 0x10;
}

// Steps 3, 4 and 5. `basis` is self+0x30 in both callers.
void PlaceCorners(void* payload, const void* basis, unsigned left,
                  unsigned top, unsigned right, unsigned bottom,
                  unsigned depth) {
    At<unsigned>(payload, 0x00) = left;
    At<unsigned>(payload, 0x04) = top;
    At<unsigned>(payload, 0x08) = depth;

    At<unsigned>(payload, 0x10) = right;
    At<unsigned>(payload, 0x14) = top;
    At<unsigned>(payload, 0x18) = depth;

    At<unsigned>(payload, 0x20) = right;
    At<unsigned>(payload, 0x24) = bottom;
    At<unsigned>(payload, 0x28) = depth;

    At<unsigned>(payload, 0x30) = left;
    At<unsigned>(payload, 0x34) = bottom;
    At<unsigned>(payload, 0x38) = depth;

    const auto transform = &::nfs::math::eMulVector3;
    unsigned char* const bytes = static_cast<unsigned char*>(payload);
    transform(bytes + 0x00, basis, bytes + 0x00);
    transform(bytes + 0x10, basis, bytes + 0x10);
    transform(bytes + 0x20, basis, bytes + 0x20);
    transform(bytes + 0x30, basis, bytes + 0x30);

    At<unsigned>(payload, 0x18) = depth;
    At<unsigned>(payload, 0x28) = depth;
    At<unsigned>(payload, 0x08) = depth;
    At<unsigned>(payload, 0x38) = depth;
}

// One texture stage laid over the corners as a rectangle, in the same corner
// order the vertices use.
void PlaceStageRect(void* payload, unsigned base, unsigned u0, unsigned v0,
                    unsigned u1, unsigned v1) {
    At<unsigned>(payload, base + 0x00) = u0;
    At<unsigned>(payload, base + 0x04) = v0;
    At<unsigned>(payload, base + 0x08) = u1;
    At<unsigned>(payload, base + 0x0c) = v0;
    At<unsigned>(payload, base + 0x10) = u1;
    At<unsigned>(payload, base + 0x14) = v1;
    At<unsigned>(payload, base + 0x18) = u0;
    At<unsigned>(payload, base + 0x1c) = v1;
}

// The tail both bodies share: the colour array, the kind byte and the live
// byte. Answers the fourth colour, which is what the original leaves in eax.
unsigned CloseSlot(void* payload, const unsigned* colours) {
    At<unsigned char>(payload, 0x90) = 5u;

    At<unsigned>(payload, 0x80) = colours[0];
    At<unsigned>(payload, 0x84) = colours[1];
    At<unsigned>(payload, 0x88) = colours[2];
    const unsigned last = colours[3];
    At<unsigned>(payload, 0x8c) = last;

    At<unsigned char>(payload, 0x91) = 1u;
    return last;
}

}  // namespace

// 0x00582870, 503 bytes, thiscall, `ret 0x50`.
unsigned NFS_THISCALL AppendQuadCornerUv_582870(
    void* self, unsigned left, unsigned top, unsigned right, unsigned bottom,
    unsigned depth, unsigned u0, unsigned v0, unsigned u1, unsigned v1,
    unsigned secondU0, unsigned secondV0, unsigned secondU1,
    unsigned secondV1, unsigned secondU2, unsigned secondV2,
    unsigned secondU3, unsigned secondV3, const unsigned* colours,
    void* firstTail, void* secondTail) {
    void* const payload = OpenSlot(self, firstTail, secondTail);

    PlaceCorners(payload, static_cast<unsigned char*>(self) + 0x30, left, top,
                 right, bottom, depth);

    PlaceStageRect(payload, 0x40, u0, v0, u1, v1);

    At<unsigned>(payload, 0x60) = secondU0;
    At<unsigned>(payload, 0x64) = secondV0;
    At<unsigned>(payload, 0x68) = secondU1;
    At<unsigned>(payload, 0x6c) = secondV1;
    At<unsigned>(payload, 0x70) = secondU2;
    At<unsigned>(payload, 0x74) = secondV2;
    At<unsigned>(payload, 0x78) = secondU3;
    At<unsigned>(payload, 0x7c) = secondV3;

    return CloseSlot(payload, colours);
}

// 0x00582A70, 497 bytes, thiscall, `ret 0x40`.
unsigned NFS_THISCALL AppendQuadRectUv_582a70(
    void* self, unsigned left, unsigned top, unsigned right, unsigned bottom,
    unsigned depth, unsigned u0, unsigned v0, unsigned u1, unsigned v1,
    unsigned secondU0, unsigned secondV0, unsigned secondU1,
    unsigned secondV1, const unsigned* colours, void* firstTail,
    void* secondTail) {
    void* const payload = OpenSlot(self, firstTail, secondTail);

    PlaceCorners(payload, static_cast<unsigned char*>(self) + 0x30, left, top,
                 right, bottom, depth);

    PlaceStageRect(payload, 0x40, u0, v0, u1, v1);
    PlaceStageRect(payload, 0x60, secondU0, secondV0, secondU1, secondV1);

    return CloseSlot(payload, colours);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00582870, nfs::frontend::AppendQuadCornerUv_582870);
NFS_DIAGNOSTIC_CODE(0x00582870, nfs::frontend::AppendQuadCornerUv_582870);
NFS_BIND_CODE(0x00582a70, nfs::frontend::AppendQuadRectUv_582a70);
NFS_DIAGNOSTIC_CODE(0x00582a70, nfs::frontend::AppendQuadRectUv_582a70);
