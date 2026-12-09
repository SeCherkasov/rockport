#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/rbtractor.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// UpdateTrailer, zPhysicsBehaviors.obj.

namespace nfs::car {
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
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0069B430, 500 bytes. RBTractor::UpdateTrailer. With a trailer at
// +0x1A8 its interface 0x00403F90 (_IList::Find 0x005D59F0, thiscall,
// `ret 0x4`, on [[+0x1A4]+4]) gets the trailer's words +0x18 and +0x1C
// (slot +0x8 of the trailer, asked twice) through slots +0x1C and +0x24
// while hitched (byte +0x1B0), zeros otherwise. Hitched, the hitch
// (slot +0x8 of +0x194, one word 0) is let go when the tractor's up axis
// (slot +0xA0 of +0x50) or the trailer's (interface 0x004039C0, slot
// +0xA0) has y below 0x00891050, or the two axes' dot (z, y, x order) is
// below 0x0089119C (mask 0x5 + jp each: only "strictly less" lets go).
// Then, when both the tractor's and the trailer's owners answer interface
// 0x00404040 (the second through slot +0x4 of +0x48), +0x1CC is zeroed if
// both report at least two (slot +0x4C, signed) and otherwise grows by the
// argument; above 0x008AAC9C (mask 0x41 + jne, only "strictly greater")
// the hitch is let go -- a tail jump in the original. Thiscall, `ret 0x4`.
using Trailer69b430FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Trailer69b430PtrFn = void* NFS_THISCALL(void* self);
using Trailer69b430WordFn = void NFS_THISCALL(void* self, unsigned value);
using Trailer69b430AxisFn = const float* NFS_THISCALL(void* self);
using Trailer69b430CountFn = int NFS_THISCALL(void* self);

void NFS_THISCALL UpdateTrailer_69b430(void* self, float dt) {
    auto* const rb_tractor = static_cast<RBTractor*>(self);
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const hitch = at + 0x194;
    if (rb_tractor->field_1a8 != nullptr) {
        void* const link = ::nfs::Named<Trailer69b430FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(rb_tractor->field_1a4, 0x4), CodeAddress(0x00403f90u));
        if (link != nullptr) {
            if (rb_tractor->field_1b0 != 0) {
                void* trailer = rb_tractor->field_1a8;
                const unsigned first = At<unsigned>(
                    Slot<Trailer69b430PtrFn>(trailer, 0x8)(trailer), 0x18);
                trailer = rb_tractor->field_1a8;
                const unsigned second = At<unsigned>(
                    Slot<Trailer69b430PtrFn>(trailer, 0x8)(trailer), 0x1c);
                Slot<Trailer69b430WordFn>(link, 0x1c)(link, first);
                Slot<Trailer69b430WordFn>(link, 0x24)(link, second);
            } else {
                Slot<Trailer69b430WordFn>(link, 0x1c)(link, 0);
                Slot<Trailer69b430WordFn>(link, 0x24)(link, 0);
            }
        }
    }
    if (rb_tractor->field_1b0 == 0) {
        return;
    }
    void* const tractor = at + 0x50;
    // 0x0069B4DF: mask 0x5 + jp, lets go only when strictly less.
    if (Slot<Trailer69b430AxisFn>(tractor, 0xa0)(tractor)[1] <
        NFS_OBJ(sharedFloatThreeQuarters)) {
        Slot<Trailer69b430WordFn>(hitch, 0x8)(hitch, 0);
    }
    void* const body = ::nfs::Named<Trailer69b430FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(rb_tractor->field_1a4, 0x4), CodeAddress(0x004039c0u));
    if (body != nullptr) {
        // 0x0069B523: mask 0x5 + jp, lets go only when strictly less.
        if (Slot<Trailer69b430AxisFn>(body, 0xa0)(body)[1] <
            NFS_OBJ(sharedFloatThreeQuarters)) {
            Slot<Trailer69b430WordFn>(hitch, 0x8)(hitch, 0);
        }
        const float* const mine =
            Slot<Trailer69b430AxisFn>(tractor, 0xa0)(tractor);
        const float* const theirs =
            Slot<Trailer69b430AxisFn>(body, 0xa0)(body);
        const long double dot =
            static_cast<long double>(theirs[2]) * mine[2] +
            static_cast<long double>(theirs[1]) * mine[1] +
            static_cast<long double>(theirs[0]) * mine[0];
        // 0x0069B56B: mask 0x5 + jp, lets go only when strictly less.
        if (dot < NFS_OBJ(sharedFloat0p8)) {
            Slot<Trailer69b430WordFn>(hitch, 0x8)(hitch, 0);
        }
    }
    void* const ours = ::nfs::Named<Trailer69b430FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(rb_tractor->field_1a4, 0x4), CodeAddress(0x00404040u));
    if (ours == nullptr) {
        return;
    }
    void* const member = at + 0x48;
    void* const other = Slot<Trailer69b430PtrFn>(member, 0x4)(member);
    void* const theirs = ::nfs::Named<Trailer69b430FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(other, 0x4), CodeAddress(0x00404040u));
    if (theirs == nullptr) {
        return;
    }
    if (Slot<Trailer69b430CountFn>(ours, 0x4c)(ours) >= 2 &&
        Slot<Trailer69b430CountFn>(theirs, 0x4c)(theirs) >= 2) {
        rb_tractor->field_1cc = 0.0f;
    } else {
        rb_tractor->field_1cc = dt + rb_tractor->field_1cc;
    }
    // 0x0069B5EB re-reads the stored (rounded) field. 0x0069B5FC: mask
    // 0x41 + jne, lets go only when strictly greater.
    const float timer = *reinterpret_cast<volatile float*>(at + 0x1cc);
    if (timer > NFS_OBJ(rdata_008AAC9C, .field_00)) {
        Slot<Trailer69b430WordFn>(hitch, 0x8)(hitch, 0);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069b430, nfs::car::UpdateTrailer_69b430);
NFS_DIAGNOSTIC_CODE(0x0069b430, nfs::car::UpdateTrailer_69b430);
