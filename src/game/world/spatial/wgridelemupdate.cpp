#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/spatial/managed_grid_updates.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void InvertRigidTransformInPlace(void* matrix);
void* MakePoint_4011c0(void* out, const void* v, unsigned w);
}  // namespace nfs::math



// WGridManagedDynamicElem::Update, zWorld2.obj. The only caller is
// WGridManagedDynamicElem::UpdateElems (0x00784AF0,
// world/wgridmanageddynamicelem.cpp).

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005C6AA0 AddToEach: cdecl (count, source, value, result), three
// floats per element.
using Add7847a0Fn = void(int count, const void* source, const void* value,
                         void* result);
// 0x005C8CC0 OrthoInverse: cdecl, the matrix inverted in place.
using Invert7847a0Fn = void(void* matrix);
// 0x004011C0 UMath::Vector4Make: cdecl (out, v, w), answers out.
using Make7847a0Fn = void*(void* out, const void* v, unsigned w);
// 0x00783820 WCollider::InvalidateIntersectingColliders: cdecl, one word.
using Invalidate7847a0Fn = void(const void* sphere);

// The original's locals, at the original's offsets. `frame` is where its
// esp + 0x10 stood once the four registers were pushed, i.e. 0xA0 bytes
// below the entry stack pointer; Slot(frame, x) is its [esp + x].
inline unsigned char* Slot(unsigned char* frame, unsigned x) {
    return frame + (x - 0x10u);
}

inline unsigned& Word(unsigned char* frame, unsigned x) {
    return *reinterpret_cast<unsigned*>(Slot(frame, x));
}

// Has the element moved past 0.01 (0x00890DC4) on x or on z since the
// position at +0x18 was stored? Each difference is taken wide, negated
// when below zero (0x00890968), and must be strictly greater; an
// unordered difference counts as not moved.
bool Moved7847a0(void* self) {
    const float* const now = At<const float*>(self, 0x4);
    const long double limit =
        static_cast<long double>(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p01)));
    const long double zero =
        static_cast<long double>(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)));
    long double dx = static_cast<long double>(now[0]) -
                     static_cast<long double>(At<float>(self, 0x18));
    if (dx < zero) {
        dx = -dx;
    }
    if (dx > limit) {
        return true;
    }
    long double dz = static_cast<long double>(now[2]) -
                     static_cast<long double>(At<float>(self, 0x20));
    if (dz < zero) {
        dz = -dz;
    }
    return dz > limit;
}

void CopyWords3(void* to, const void* from) {
    unsigned* const out = static_cast<unsigned*>(to);
    const unsigned* const in = static_cast<const unsigned*>(from);
    out[0] = in[0];
    out[1] = in[1];
    out[2] = in[2];
}

void Body7847a0(void* self, unsigned char* frame) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    void* const last = base + 0x18;
    const int kind = At<int>(self, 0x0);
    if (kind == 3) {
        // [esp+0x40..0x48], [esp+0x60..0x68] and [esp+0x70..0x78] are
        // never written on this path: what the frame held goes out.
        unsigned char* target = At<unsigned char*>(self, 0x3c);
        CopyWords3(target, Slot(frame, 0x40));
        target = At<unsigned char*>(self, 0x3c);
        CopyWords3(target + 0x20, Slot(frame, 0x60));
        ::nfs::CodeAt<Add7847a0Fn>(0x005c6aa0u)(
            1, Slot(frame, 0x70), base + 0x8,
            At<unsigned char*>(self, 0x3c) + 0x30);
        if (!Moved7847a0(self)) {
            return;
        }
        const unsigned* const made = static_cast<const unsigned*>(
            ::nfs::Named<Make7847a0Fn>(&::nfs::math::MakePoint_4011c0)(
                Slot(frame, 0x80), At<void*>(self, 0x4),
                At<unsigned>(At<void*>(self, 0x3c), 0x3c)));
        const unsigned m0 = made[0];
        Word(frame, 0x10) = m0;
        const unsigned m1 = made[1];
        Word(frame, 0x14) = m1;
        const unsigned m2 = made[2];
        Word(frame, 0x18) = m2;
        const unsigned m3 = made[3];
        Word(frame, 0x20) = m0;
        Word(frame, 0x24) = m1;
        Word(frame, 0x1c) = m3;
        Word(frame, 0x28) = m2;
        Word(frame, 0x2c) = m3;
        ::nfs::CodeAt<Add7847a0Fn>(0x005c6aa0u)(1, Slot(frame, 0x10),
                                                base + 0x8,
                                                Slot(frame, 0x20));
        const unsigned* const old = static_cast<const unsigned*>(last);
        Word(frame, 0x30) = old[0];
        Word(frame, 0x34) = old[1];
        const unsigned o2 = old[2];
        const unsigned o3 = old[3];
        Word(frame, 0x38) = o2;
        Word(frame, 0x3c) = o3;
        ::nfs::CodeAt<Add7847a0Fn>(0x005c6aa0u)(1, last, base + 0x8,
                                                Slot(frame, 0x30));
        ManagedGridUpdates::RelocateElement(
            Slot(frame, 0x30), Slot(frame, 0x20),
            __builtin_bit_cast(int, At<unsigned>(self, 0x2c)),
            reinterpret_cast<void*>(At<unsigned>(self, 0x28)));
        unsigned* const out = static_cast<unsigned*>(last);
        out[0] = Word(frame, 0x10);
        out[1] = Word(frame, 0x14);
        out[2] = Word(frame, 0x18);
        out[3] = Word(frame, 0x1c);
        return;
    }
    unsigned m0;
    unsigned m1;
    if (kind == 2) {
        // The matrix at [esp+0x40] is never built on this path: the frame's
        // own sixteen words are inverted in place, and rows 0, 2 and 3 go
        // out.
        ::nfs::Named<Invert7847a0Fn>(&::nfs::math::InvertRigidTransformInPlace)(Slot(frame, 0x40));
        CopyWords3(At<unsigned char*>(self, 0x38), Slot(frame, 0x40));
        CopyWords3(At<unsigned char*>(self, 0x38) + 0x20, Slot(frame, 0x60));
        CopyWords3(At<unsigned char*>(self, 0x38) + 0x30, Slot(frame, 0x70));
        if (!Moved7847a0(self)) {
            return;
        }
        const unsigned* const made = static_cast<const unsigned*>(
            ::nfs::Named<Make7847a0Fn>(&::nfs::math::MakePoint_4011c0)(
                Slot(frame, 0xa0), At<void*>(self, 0x4),
                At<unsigned>(At<void*>(self, 0x38), 0x3c)));
        m0 = made[0];
        m1 = made[1];
        const unsigned m2 = made[2];
        const unsigned m3 = made[3];
        Word(frame, 0x18) = m2;
        Word(frame, 0x1c) = m3;
    } else if (kind == 1) {
        unsigned char* const source = At<unsigned char*>(self, 0x30);
        CopyWords3(At<unsigned char*>(self, 0x34), source);
        if (!Moved7847a0(self)) {
            return;
        }
        const unsigned w = At<unsigned>(At<void*>(self, 0x34), 0xc);
        const unsigned* const made = static_cast<const unsigned*>(
            ::nfs::Named<Make7847a0Fn>(&::nfs::math::MakePoint_4011c0)(
                Slot(frame, 0x90), At<void*>(self, 0x30), w));
        const unsigned m2 = made[2];
        const unsigned m3 = made[3];
        m0 = made[0];
        m1 = made[1];
        Word(frame, 0x18) = m2;
        Word(frame, 0x1c) = m3;
    } else {
        return;
    }
    Word(frame, 0x10) = m0;
    Word(frame, 0x14) = m1;
    ManagedGridUpdates::RelocateElement(last, Slot(frame, 0x10),
        __builtin_bit_cast(int, At<unsigned>(self, 0x2c)),
        reinterpret_cast<void*>(At<unsigned>(self, 0x28)));
    ::nfs::CodeAt<Invalidate7847a0Fn>(0x00783820u)(Slot(frame, 0x10));
    unsigned* const out = static_cast<unsigned*>(last);
    out[0] = m0;
    out[1] = m1;
    out[2] = Word(frame, 0x18);
    out[3] = Word(frame, 0x1c);
}

}  // namespace

// 0x007847A0, 836 bytes. Moves one grid element by its kind (the word at
// +0x00) and re-files it when it has moved more than 0.01 on x or z:
//   kind 1: the point at [+0x30] is copied into [+0x34]; the new position
//     is that point with [+0x34]'s w;
//   kind 2: a 4x4 matrix is inverted (0x005C8CC0) and rows 0, 2 and 3
//     copied into [+0x38]; the new position is [+0x04] with [+0x38]'s w;
//   kind 3: rows 0 and 2 of the same local matrix go into [+0x3C] and row 3
//     is its fourth row plus the offset at +0x08; the new position is
//     [+0x04] with [+0x3C]'s w, and both old and new positions are moved by
//     +0x08 before AddElem.
// Every kind re-files through AddElem (0x00782CB0), from the old position
// at +0x18 to the new one; kinds 1 and 2 then invalidate the colliders
// touching the new position (0x00783820). The new position is stored at
// +0x18 last. Other kinds do nothing. Thiscall, no stack words, bare
// `ret`.
//
// The local matrix at [esp+0x40] (and the point at [esp+0x70]) is never
// written on the kind 2 and kind 3 paths: the original reads what its
// frame held. The thunk therefore reserves exactly the original's 0xA0
// bytes of locals below the entry stack pointer, without writing them,
// and the body keeps every local of the original at its own offset in
// that block (see Slot), so the unwritten words it reads are the same
// words the original would have read.
__attribute__((naked)) void NFS_THISCALL Update_7847a0(void* /*self*/) {
    __asm__ volatile(
        "subl $0xa0, %%esp\n\t"
        "movl %%esp, %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "mov %0, %%eax\n\t"
        "call *%%eax\n\t"
        "addl $0xa8, %%esp\n\t"
        "ret" ::"i"(&Body7847a0));
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007847a0, nfs::world::Update_7847a0);
NFS_DIAGNOSTIC_CODE(0x007847a0, nfs::world::Update_7847a0);
