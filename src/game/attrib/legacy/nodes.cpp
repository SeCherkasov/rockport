#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/attrib/legacy/uspline.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/message/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void Normalise4_4884a0(const float* source, float* destination);
}  // namespace nfs::attrib



// A stretch of 0x005D0000..0x005D5000: the spline/scene neighbourhood.
//
// Nothing here is one subsystem. The addresses were handed over as a run of
// leaves and near-leaves and they fall into several families, kept in that order
// below: plain field work on an object (row stores, comparators, a lookup),
// the intrusive lists that hand their nodes straight back to gFastMem's free
// list rather than through FastMem::Free, and geometry. Recursive group cloning
// belongs to the UGroup owner in collections/ugroup_cloning.cpp.
//
// The geometry is the part with a shape worth naming. Two of them evaluate the
// same cubic twice -- once through each of the two basis matrices -- and then
// divide a cross product by the cube of a length, and both cap the answer at
// 1000 when that cube is small. The cap is written in the original as a clamp
// followed by an equality test rather than as a comparison against a bound,
// and it is written that way here for the same reason: with a NaN in hand the
// two are not the same function.

namespace nfs::math {
void CrossProduct_444dc0(const float* a, const float* b, float* out);
}  // namespace nfs::math


namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// A float the original reads out of its own image. Spelled as an address and
// not as a literal so that `make consts` sees the same word we do.
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// fsqrt on what is already on the x87 stack, one instruction. sqrtf would be a
// library call that sets errno on a negative argument, which the original does
// not do; long double rather than float because none of these roots is taken of
// anything that has been through memory.
inline long double Sqrt(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// 0x007C7250, the C runtime's free. The originals here reach it through the
// five-byte relay at 0x00652B00, and that relay is ours (msvc/relay.cpp):
// calling it by name would put our own jump in front of our own code, so the
// far end is taken one hop early.
inline void CrtFree(void* block) {
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

// ---------------------------------------------------------------------------
// Field work.

// 0x005D0FA0. Both sides hold a pointer at +0x00 to a block whose +0x04 is how
// much of 0xFF8 has been used; the answer is which of the two has less room
// left. The comparison is unsigned -- `cmp / sbb / neg` -- and so is the
// subtraction it runs on, which matters for a block that has overrun.
unsigned NFS_THISCALL LessRoomLeft_5d0fa0(void* self, void* other) {
    const unsigned theirs =
        0xff8u - At<unsigned>(At<void*>(other, 0x0), 0x4);
    const unsigned mine = 0xff8u - At<unsigned>(At<void*>(self, 0x0), 0x4);
    return mine < theirs ? 1u : 0u;
}

// 0x005D4670. Four counters read out of a pool object in one pass.
//
//   *count    the number at +0x08, copied straight over
//   *capacity 0xFF8 for every slab the vector at +0x10 holds
//   *free     0xFF8 less what each of those slabs has used
//   *text     the length, terminator included, of every name found at +0x0C
//             of the sixteen-byte records at +0x00
//
// The record walk runs to and including the count at +0x04 -- `jbe`, not `jb`.
// The original has a branch there that substitutes the empty string at
// 0x00890978 for a null name, unreachable because the null was tested one
// instruction earlier; it is left out.
void NFS_THISCALL CollectPoolStats_5d4670(void* self, unsigned* capacity,
                                          unsigned* free_room, unsigned* count,
                                          unsigned* text) {
    *count = At<unsigned>(self, 0x8);

    void* const slabs = At<void*>(self, 0x10);
    void** const first = At<void**>(slabs, 0x4);
    unsigned slab_count = 0;
    if (first != nullptr) {
        slab_count = static_cast<unsigned>(At<void**>(slabs, 0x8) - first) ;
    }
    *capacity = slab_count * 0xff8u;

    *free_room = 0;
    void** slab = At<void**>(At<void*>(self, 0x10), 0x4);
    if (slab != At<void**>(At<void*>(self, 0x10), 0x8)) {
        do {
            *free_room += 0xff8u - At<unsigned>(*slab, 0x4);
            ++slab;
        } while (slab != At<void**>(At<void*>(self, 0x10), 0x8));
    }

    *text = 0;
    unsigned index = 0;
    unsigned offset = 0;
    do {
        const char* const name =
            At<const char*>(At<void*>(self, 0x0), offset + 0xc);
        if (name != nullptr) {
            // Spelled out rather than left to be recognised: this file is not
            // built with -fno-builtin, and GCC turns a plain walk to the
            // terminator into a call to strlen, which is not what the original
            // does and not something there is a library for next to the game.
            const char* cursor = name;
            while (*cursor != '\0') {
                cursor = ::nfs::Opaque(cursor + 1);
            }
            *text += static_cast<unsigned>(cursor - name) + 1u;
        }
        ++index;
        offset += 0x10;
    } while (index <= At<unsigned>(self, 0x4));
}

// 0x005D3720 and 0x005D4AE0, the same body under two conventions: 0x005D3720
// leaves its argument to the caller and tail-jumps into the free, 0x005D4AE0
// takes it off itself.
//
// The counted object is reached through the holder, its first word is the count
// and the object itself is what is freed. The pointer is read again after the
// decrement and tested for null -- through it we have just written, so the test
// can only ever pass, and it is kept because the original keeps it.
namespace {

void ReleaseCounted(void* holder) {
    unsigned* const counted = At<unsigned*>(holder, 0x0);
    if (--*counted != 0) {
        return;
    }
    void* const block = At<void*>(holder, 0x0);
    if (block == nullptr) {
        return;
    }
    CrtFree(block);
}

}  // namespace

void ReleaseCounted_5d3720(void* holder) {
    ReleaseCounted(holder);
}

void NFS_STDCALL ReleaseCounted_5d4ae0(void* holder) {
    ReleaseCounted(holder);
}

// ---------------------------------------------------------------------------
// Geometry.

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CrossProduct_444dc0Fn = decltype(::nfs::math::CrossProduct_444dc0);

// 0x005D28E0. The plane of a polygon whose vertices are sixteen bytes apart.
//
// The normal is the cross product of the first edge by the last, and when that
// comes out with no length the window slides one vertex on and the count drops
// by one; with three vertices left the answer is the +Y axis rather than
// another try. The fourth component is the plane's distance, and it is taken
// against whichever vertex the window ended on -- not against the first.
void FaceNormal_5d28e0(unsigned count, const float* vertices, float* normal) {
    const float* first = vertices;
    for (;;) {
        float edge_a[3];
        float edge_b[3];
        edge_a[0] = first[0] - first[4];
        edge_a[1] = first[1] - first[5];
        edge_a[2] = first[2] - first[6];
        edge_b[0] = first[8] - first[0];
        edge_b[1] = first[9] - first[1];
        edge_b[2] = first[10] - first[2];
        ::nfs::Named<CrossProduct_444dc0Fn>(&::nfs::math::CrossProduct_444dc0)(edge_a, edge_b, normal);
        reinterpret_cast<unsigned*>(normal)[3] = 0;

        if (normal[0] * normal[0] + normal[1] * normal[1] +
                normal[2] * normal[2] >
            Constant(NFS_AT_INT(sharedFloatZero))) {
            // Normalised in place: the original hands the same pointer in for
            // both source and destination, and 0x004884A0 reads all four
            // components onto the x87 stack before its first store.
            ::nfs::CodeAt<void(const float*, float*)>(0x004884a0u)(normal, normal);
            break;
        }
        if (count <= 3u) {
            reinterpret_cast<unsigned*>(normal)[0] = 0;
            reinterpret_cast<unsigned*>(normal)[1] = 0x3f800000u;
            reinterpret_cast<unsigned*>(normal)[2] = 0;
            break;
        }
        first += 4;
        --count;
    }

    normal[3] = ((first[2] * normal[2]) + (first[1] * normal[1])) +
                (first[0] * normal[0]);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005d0fa0, nfs::attrib::LessRoomLeft_5d0fa0);
NFS_DIAGNOSTIC_CODE(0x005d0fa0, nfs::attrib::LessRoomLeft_5d0fa0);
NFS_BIND_CODE(0x005d28e0, nfs::attrib::FaceNormal_5d28e0);
NFS_DIAGNOSTIC_CODE(0x005d28e0, nfs::attrib::FaceNormal_5d28e0);
NFS_BIND_CODE(0x005d3720, nfs::attrib::ReleaseCounted_5d3720);
NFS_DIAGNOSTIC_CODE(0x005d3720, nfs::attrib::ReleaseCounted_5d3720);
NFS_BIND_CODE(0x005d4670, nfs::attrib::CollectPoolStats_5d4670);
NFS_DIAGNOSTIC_CODE(0x005d4670, nfs::attrib::CollectPoolStats_5d4670);
NFS_BIND_CODE(0x005d4ae0, nfs::attrib::ReleaseCounted_5d4ae0);
NFS_DIAGNOSTIC_CODE(0x005d4ae0, nfs::attrib::ReleaseCounted_5d4ae0);
