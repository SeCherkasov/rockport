#include "game/math/vectors/vector_transform.h"
#include "game/frontend/resources/geometry_slot_pools.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/ferenderobject.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);
}  // namespace nfs::render



// 0x00582660, 434 bytes, thiscall over eleven stack words: `mov ebx,ecx` at
// 0x00582678 and `ret 0x2C` at 0x0058280F. Four callers -- 0x00582820,
// 0x00585D60, 0x00585E90 and 0x00591460 -- and the first of them proves the
// count from the other side: it is itself `ret 0x30`, forwards eleven of its
// twelve words verbatim (0x00582828..0x00582856) and keeps the twelfth for
// itself, putting it into +0xB0 of what comes back.
//
// The MSVC exception frame is not reproduced: `push 0xffffffff; push 0x87227b;
// mov eax,fs:0x0` at the head, the state writes into [esp+0x1C] (0x005826D6)
// and [esp+0x28] (0x0058273D), and the `mov fs:0x0,ecx; add esp,0x10` at
// 0x00582805 are all scaffolding of a build with exceptions. This module is
// built with -fno-exceptions and every one of those stores is a write no one
// reads. The spill at 0x005826D0 goes the same way: [esp+0x10] is the slot the
// `push ecx` of the prologue opened, and nothing but the unwinder reads it.
//
// The body takes one slot out of a pool, splices it onto the object's own
// list, and fills it as an axis-aligned quad in the object's own basis.
//
// Where the slot comes from is decided by the shared object at [0x0091CFA0]:
// when its +0x18 and +0x2C differ (0x00582689) the slot comes from it through
// 0x0045F2C0; when they are equal the body falls back to a pool of its own at
// [0x0091CFA4], building it on first use (0x0058269B) as 0x200 blocks of 0xC0
// bytes named by the string at 0x008A0788 -- 'FERenderEPolySlotPoolOverflow' --
// clearing bit 2 of the new pool's +0x14 (0x005826BD) and then asking it
// through 0x00465F70.
//
// A slot that came back non-null has its sub-object at +0x10 reset by
// 0x006C0A30 and its +0xB4 zeroed (0x005826DC..0x005826E4). The write to +0xB0
// at 0x005826EE and everything after it stand on the common path, below the
// `je` at 0x005826DA, so the original makes them through a null pointer when
// the pool is exhausted -- the `xor edi,edi` at 0x005826EC is the null branch
// and it walks straight into them. That null is proven by a branch, so it goes
// through `nfs::Opaque` here; written plainly, GCC would be free to fold the
// whole branch away.
//
// The splice is the same four writes as everywhere else in this subsystem,
// with the head at self+0x18 and the tail pointer at self+0x1C: the old tail's
// first word takes the node, self+0x1C takes the node, the node's +0x4 takes
// the old tail and its +0x0 the head (0x005826F4..0x00582706), and the count
// at self+0x20 goes up by one.
//
// The quad is built in the slot's sub-object at node+0x10 (esi from
// 0x0058270F). The eleven incoming words are, by the offsets the body reads
// from its own frame: [esp+0x24] x0, [esp+0x28] y0, [esp+0x2C] x1,
// [esp+0x34] y1 (read once at 0x00582730, when esp has already dropped by the
// `push esi` of 0x00582720), [esp+0x34]/[esp+0x64] z, then u0, v0, u1, v1 at
// [esp+0x68], [esp+0x6C], [esp+0x70], [esp+0x74] and a pointer at [esp+0x78].
// The eleventh word, at [esp+0x7C] with the frame as it stands at 0x0058277D,
// is never read by this body at all -- only by the caller at 0x00582820, which
// stores it itself.
//
// This is the third body of that family: 0x00582870 and 0x00582A70, both in
// frontend/epolyquads.cpp, fill the same slot with two texture stages and take
// the two tail pointers as arguments. This one fills one stage, writes zero
// into +0xB0 and +0xB4 instead, and marks the slot kind 1 rather than 5 --
// which is why it has eleven stack words where they have twenty and sixteen.
//
// Four corners go into +0x00, +0x10, +0x20 and +0x30 of the sub-object as
// (x0,y0), (x1,y0), (x1,y1), (x0,y1), each carrying the same z
// (0x00582745..0x00582757), and each is then transformed in place by the
// relay at 0x0045ED20 -- five bytes of `jmp` to 0x006BD940, the import thunk
// of D3DXVec3Transform -- against the matrix at self+0x30 (ebx is bumped by
// 0x30 at 0x00582724). The destination and the source are the same address at
// all four sites; sixteen bytes are written each time, which is why the
// corners are spaced by sixteen and why the fourth word of each is left as the
// 1.0f the import puts there.
//
// The transform overwrites z with its own answer, and the body puts the
// incoming z back afterwards -- 0x00582785, 0x0058278C, 0x00582793 and
// 0x00582796 all store the word reread from [esp+0x64]. So the quad is
// transformed in x and y and kept flat in z.
//
// Texture coordinates follow the same four corners: (u0,v0), (u1,v0),
// (u1,v1), (u0,v1) into +0x40..+0x5C, written out of order by MSVC
// (0x0058279D..0x005827C4) but pairing exactly with the positions.
//
// Every coordinate here is moved by the original with `mov` and never goes
// near the coprocessor, so they are words on this side too -- the same reason
// epolyquads.cpp gives: a word that has been through the x87 stack is not the
// same word, because a signalling NaN comes back quiet.
//
// Last, four words are copied from what the tenth argument points at into
// +0x80..+0x8C, and the bytes at +0x90 and +0x91 are set to one. The original
// defers the fourth of those words past its own pops (0x005827FC), which is
// scheduling and not order: no other write here touches those bytes.
//
// The answer is the node (`mov eax,edi` at 0x005827F9), and the caller at
// 0x0058285C tests it before using it.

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

// 0x006C0A30: reset the sub-object at node+0x10. thiscall, bare `ret`, no
// stack words. Replaced by nfs::render::Reset_6c0a30.
using ResetFn = void* NFS_THISCALL(void* self);

// The far end of the 0x0045ED20 relay: cdecl, three words, destination first.
// The destination must have room for four floats -- the import behind it is
// D3DXVec3Transform and it answers a D3DXVECTOR4. Here it always writes into
// the slot's own sixteen-byte corner, so there is room by construction.

// The name of the fallback pool, at 0x008A0788 in .rdata. Named by address so
// that the constant the original carries stays the constant we carry.

}  // namespace

void* NFS_THISCALL AppendQuadOneStage_582660(
    void* self, unsigned x0, unsigned y0, unsigned x1, unsigned y1, unsigned z,
    unsigned u0, unsigned v0, unsigned u1, unsigned v1,
    const unsigned* colours, unsigned /*kept by the caller*/) {
    auto* const ferenderobject = static_cast<FERenderObject*>(self);
    void* const taken = GeometrySlotPools::AllocatePolygon();

    if (taken != nullptr) {
        ::nfs::Named<ResetFn>(&::nfs::render::Reset_6c0a30)(
            static_cast<unsigned char*>(taken) + 0x10);
        At<unsigned>(taken, 0xb4) = 0u;
    }

    // Below the `je` at 0x005826DA the original goes on through the pointer
    // whether or not it is null.
    void* const node = ::nfs::Opaque(taken);
    At<unsigned>(node, 0xb0) = 0u;

    void* const head = static_cast<unsigned char*>(self) + 0x18;
    void* const tail = ferenderobject->field_1c;
    At<void*>(tail, 0x0) = node;
    ferenderobject->field_1c = node;
    At<void*>(node, 0x4) = tail;
    At<void*>(node, 0x0) = head;
    At<int>(self, 0x20) = At<int>(self, 0x20) + 1;

    unsigned char* const body = static_cast<unsigned char*>(node) + 0x10;
    const void* const matrix = static_cast<unsigned char*>(self) + 0x30;

    At<unsigned>(body, 0x00) = x0;
    At<unsigned>(body, 0x04) = y0;
    At<unsigned>(body, 0x10) = x1;
    At<unsigned>(body, 0x14) = y0;
    At<unsigned>(body, 0x20) = x1;
    At<unsigned>(body, 0x08) = z;
    At<unsigned>(body, 0x18) = z;
    At<unsigned>(body, 0x24) = y1;
    At<unsigned>(body, 0x28) = z;
    At<unsigned>(body, 0x30) = x0;
    At<unsigned>(body, 0x34) = y1;
    At<unsigned>(body, 0x38) = z;

    const auto transform = &::nfs::math::eMulVector3;
    transform(body + 0x00, matrix, body + 0x00);
    transform(body + 0x10, matrix, body + 0x10);
    transform(body + 0x20, matrix, body + 0x20);
    transform(body + 0x30, matrix, body + 0x30);

    At<unsigned>(body, 0x18) = z;
    At<unsigned>(body, 0x28) = z;
    At<unsigned>(body, 0x08) = z;
    At<unsigned>(body, 0x38) = z;

    At<unsigned>(body, 0x40) = u0;
    At<unsigned>(body, 0x44) = v0;
    At<unsigned>(body, 0x48) = u1;
    At<unsigned>(body, 0x50) = u1;
    At<unsigned>(body, 0x4c) = v0;
    At<unsigned>(body, 0x5c) = v1;
    At<unsigned>(body, 0x54) = v1;
    At<unsigned>(body, 0x58) = u0;

    At<unsigned>(body, 0x80) = colours[0];
    At<unsigned>(body, 0x84) = colours[1];
    At<unsigned>(body, 0x88) = colours[2];

    At<unsigned char>(body, 0x91) = 1u;
    At<unsigned char>(body, 0x90) = 1u;

    At<unsigned>(body, 0x8c) = colours[3];

    return node;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00582660, nfs::frontend::AppendQuadOneStage_582660);
NFS_DIAGNOSTIC_CODE(0x00582660, nfs::frontend::AppendQuadOneStage_582660);
