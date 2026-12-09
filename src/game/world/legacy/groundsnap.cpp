#include "game/runtime/flow/manager.h"
#include "core/field.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Lift a point onto the world's surface: in game mode 6 the height under
// the point (asked four units above it) replaces its y when it is higher,
// or always for kind 3, and a per-kind clearance from the table at
// 0x00894770 is added.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00789870: stdcall (point, height out, normal out), ret 12, AL result.
// The original caller supplies a manager in ECX; the leaf does not read it.


// The body of 0x0046B590; the thunk below hands it esi and edi.
//
// 0x0046B590..0x0046B59B: nothing unless the word at 0x00925E90 is 6.
// 0x0046B5A1..0x0046B5ED: the point with y raised by 4.0 (0x0089472C), the
//   height zeroed, the manager {0, 3}, and the query.
// 0x0046B5F2..0x0046B611: a hit with kind 3 takes the height as y; any
//   height above y does too (both copied as words).
// 0x0046B614..0x0046B61E: y plus the kind's clearance.
void SnapBody_46b590(float* point, int kind) {
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        return;
    }
    unsigned query[3];
    // Snapshot all three input words before the original Y-first x87 operation.
    // Keep the caller's control word and the single-slot exception order.
    asm volatile(
        "movl (%[point]),%%eax\n\t"
        "movl 0x4(%[point]),%%ecx\n\t"
        "movl 0x8(%[point]),%%edx\n\t"
        "movl %%ecx,0x4(%[query])\n\t"
        "flds 0x4(%[query])\n\t"
        "fadds %[lift]\n\t"
        "movl %%eax,(%[query])\n\t"
        "fstps 0x4(%[query])\n\t"
        "movl %%edx,0x8(%[query])\n\t"
        : "=m"(query)
        : [point] "r"(point), [query] "r"(query),
          [lift] "m"(NFS_OBJ(rdata_00894727, .field_05))
        : "eax", "ecx", "edx", "st", "memory", "cc");
    float height = 0.0f;
    const unsigned char hit =
        ::nfs::world::WCollisionMgr::HeightAtPoint(
        reinterpret_cast<const float*>(query), &height, nullptr);
    unsigned bits;
    __builtin_memcpy(&bits, &height, sizeof bits);
    if (hit != 0 && kind == 3) {
        ::nfs::StoreWord(point, 0x4u, bits);
    }
    // FCOMP consumes height, then the status gate may publish its raw word.
    // Reload clearance first and point Y afterwards, including after a hit store.
    asm volatile(
        "flds %[height]\n\t"
        "fcomps 0x4(%[point])\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\t"
        "jne .Lsnap_keep_y_%=\n\t"
        "movl %[height],%%eax\n\t"
        "movl %%eax,0x4(%[point])\n\t"
        ".Lsnap_keep_y_%=:\n\t"
        "flds %[clearance]\n\t"
        "fadds 0x4(%[point])\n\t"
        "fstps 0x4(%[point])\n\t"
        :
        : [point] "r"(point), [height] "m"(height),
          [clearance] "m"(Global<float>(NFS_AT(rdata_00894770) + kind * 4))
        : "eax", "st", "memory", "cc");
}

}  // namespace

// 0x0046B590, 149 bytes. The point in esi (`mov eax,esi` at 0x0046B5A1)
// and the kind in edi (`cmp edi,0x3` at 0x0046B5F6, `[edi*4+0x894770]`),
// neither written first; nothing on the stack, bare `ret`. The four calls
// in 0x004745E0 supply a local point in ESI; the first two load kind from
// self +0xD4, the last two use kind 3. All four overwrite A/C/D replies.
NFS_TAKE_ESI_EDI_CDECL_R(0, void, Snap_46b590,
                         ([[maybe_unused]] float* point,
                          [[maybe_unused]] int kind),
                         SnapBody_46b590)

}  // namespace nfs::world

NFS_BIND_CODE(0x0046b590, nfs::world::Snap_46b590);
NFS_DIAGNOSTIC_CODE(0x0046b590, nfs::world::Snap_46b590);
