#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/field.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif
#include "core/original.h"
#include "core/hook.h"
#include "game/math/legacy/tyre_forces.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/native_transcendentals.h"
#include <bit>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {


}  // namespace nfs::math



// RefreshMotionState, zPhysicsBehaviors.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0068F7B0 -- step one block of floating-point state forward from four
// arguments, of which the original reads three: the fourth is popped by the
// `ret 0x10` and never touched.
//
// The fields of the block, by what this body does with them:
//
//     +0xC4  a divisor every rate in here is taken against; never written
//     +0xC8  a weight for the first of the two table terms
//     +0xCC  a weight for the second, and the threshold the long branch of the
//            answer is chosen by (against 0.5)
//     +0xD0  a rate. Recomputed at the very end as (1 - +0xCC)/+0xC4 times the
//            second argument, and read three times before that
//     +0xD4  the third argument, clamped up to zero
//     +0xD8  a second answer
//     +0xDC  the main answer
//     +0xE0  an accumulator the two table terms are added into
//     +0xE4  the offset, kept only when the second argument is far enough
//            from zero and +0xCC is positive
//     +0xF0  the second argument, stored raw
//     +0xF4  a record whose +0x08 is a table indexed from +0x18
//     +0xF8  a record whose +0x08 is a table indexed from +0x08
//     +0x100 the index into both tables
//     +0x104 a flag set when the long branch of the answer is taken
//     +0x108 the first argument, stored raw
//
// The constants place it: 0x008A938C is 1.3558, the pound-foot to newton-metre
// factor, and 0x008AABD8 is 2*pi. 0x008F8A90 and 0x008F8A94 are in .data, so
// they are two tunables and not part of the code.
//
// The second table term reads its element at a fixed +0x10 rather than through
// the index -- that is +0x08 plus two elements, so it is element 2 of the same
// table the first term indexes. It is written the way the original writes it.
//
// Every comparison is `fcomp` against a constant with `test ah,0x41` or
// `test ah,0x5`, and each one below was written so its answer on a NaN falls
// on the same side the original's does. The two magnitudes are `fchs` under a
// sign test rather than `fabs`, which differs from `fabs` on a NaN in the sign
// bit; they are spelled as the original spells them.
void RefreshMotionState(void* self,const TyreForceTables& tables,float sideways,float forward,float load) {
    WithPrecision([&]<class Real>() {
    const auto F=[&](unsigned offset)->Real{return At<float>(self,offset);};
    const auto Narrow=[](Calculation value){volatile float rounded=value;return rounded;};
    const auto Store=[&](unsigned offset,Calculation value){volatile float rounded=value;At<float>(self,offset)=rounded;};
    const float zero=0,one=1;

    if (At<float>(self, 0xd4) <= zero) {
        Store(0xd0,Real(forward) / At<float>(self, 0xc4));
    }

    Store(0xf0,forward);
    Store(0x108,sideways);
    Store(0xd4,(load > zero) ? load : zero);

    if (At<float>(self, 0xc8) > zero) {
        void* table = const_cast<void*>(tables.driveRows);
        const unsigned index = static_cast<unsigned>(*tables.index);
        Real term = Real(At<float>(table, 0x08 + 4u * index)) *
                     std::bit_cast<float>(0x3fad8adbu) * *tables.driveScale *
                     At<float>(self, 0xc8);
        if (At<float>(self, 0xd0) > zero) {
            term = -term;
        }
        Store(0xe0,term + At<float>(self, 0xe0));
    }

    if (At<float>(self, 0xcc) > zero) {
        void* table = const_cast<void*>(tables.driveRows);
        Real term = Real(At<float>(table, 0x10)) * std::bit_cast<float>(0x3fad8adbu) *
                     *tables.brakeScale * At<float>(self, 0xcc);
        if (At<float>(self, 0xd0) > zero) {
            term = -term;
        }
        Store(0xe0,term + At<float>(self, 0xe0));
    }

    const float magnitude = (forward < zero) ? -forward : forward;
    Store(0xfc,::nfs::math::TableAngleScrubbed(sideways, magnitude));

    const Real offset =
        F(0xd0) * At<float>(self, 0xc4) - forward;

    if (At<float>(self, 0xcc) > zero && magnitude > one) {
        Store(0xe4,offset);
    } else {
        Store(0xe4,zero);
    }

    const Real radius = static_cast<Real>(
        ::nfs::math::SquareRootRaw(
        Narrow(offset * offset + Real(sideways) * sideways)));

    if (At<float>(self, 0xcc) > .5f && radius > one) {
        void* table = const_cast<void*>(tables.tyreRows);
        const unsigned index = static_cast<unsigned>(*tables.index);
        At<unsigned char>(self, 0x104) = 1;
        Store(0xdc,At<float>(table, 0x18 + 4u * index) / radius *
                                forward * At<float>(self, 0xd4) *
                                -2.f);
    } else {
        Store(0xdc,F(0xe0) / At<float>(self, 0xc4));
    }

    {
        void* table = const_cast<void*>(tables.tyreRows);
        const unsigned index = static_cast<unsigned>(*tables.index);
        const Real scaled = Real(sideways) * At<float>(table, 0x18 + 4u * index) *
                             At<float>(self, 0xd4) * -2.f;
        Store(0xd8,scaled);
        if (radius > one) {
            Store(0xd8,scaled / radius);
        }
    }

    if (magnitude > one) {
        Store(0xdc,F(0xdc) -
            Real(::nfs::Sine(F(0xfc) * std::bit_cast<float>(0x40c90fdbu)) * At<float>(self, 0xd8)) * .5f);
    } else {
        const float across = (sideways < zero) ? -sideways : sideways;
        const float clamped = (across < one) ? across : one;
        Store(0xd8,Real(clamped) * At<float>(self, 0xd8));
    }

    Store(0xd0,(Real(one) - At<float>(self, 0xcc)) / At<float>(self, 0xc4) * forward);
    });
}
#if defined(__i386__)
void NFS_THISCALL RefreshMotionState_68f7b0(void* self,float sideways,float forward,float load,int) {
    auto* driveOwner=At<void*>(self,0xf8);auto* tyreOwner=At<void*>(self,0xf4);
    TyreForceTables tables{At<void*>(driveOwner,8),At<void*>(tyreOwner,8),nullptr,&At<int>(self,0x100),
        reinterpret_cast<const volatile float*>(NFS_AT(data_008F8A90)),
        reinterpret_cast<const volatile float*>(NFS_AT(data_008F8A94))};
    RefreshMotionState(self,tables,sideways,forward,load);
}
#endif


}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x0068f7b0, nfs::math::RefreshMotionState_68f7b0);
NFS_DIAGNOSTIC_CODE(0x0068f7b0, nfs::math::RefreshMotionState_68f7b0);

#endif
