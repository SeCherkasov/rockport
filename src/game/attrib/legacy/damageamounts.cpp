#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/vehicles/carrenderinfo.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// A forty-seventh slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x0074D780, called from CarRenderInfo::SetPlayerDamage_Dup1
// (0x0075F5D0).

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<const unsigned char*>(base) + offset;
}

// 0x00452940 Attrib_ArrayGetCount -- thiscall, no stack arguments, `movzx
// eax,WORD PTR [ecx+0x2]`, so the count is unsigned and every comparison
// against it here is `jae`.

// 0x006269B0 Attrib_DefaultValuePtr -- cdecl, one stack argument, six bytes:
// it answers the fixed block at 0x009205E0 whatever it is handed.  The
// original still pushes the type and cleans it, so the calls below spell out
// the type they ask for: 0x10, 1, 4 and 8.

}  // namespace

// 0x0074D780, thiscall, bare `ret` -- no stack arguments.  The caller
// overwrites eax on the next instruction, so nothing is returned.
//
// Refreshes the four damage readings the car renderer draws from, one per
// panel.  With no attribute record at self+0x88 the four floats at self+0x110
// are cleared and that is the whole function.
//
// Everything else is read out of the record at self+0x17B4, which is an
// attribute record with several arrays in it:
//
//     +0x00 / +0x10   sixteen-byte entries, one per panel
//     +0x50 / +0x58   eight-byte pairs, indexed by the looked-up slot
//     +0xD4 / +0xDC   floats, one per panel
//     +0x100 / +0x108 bytes, indexed by the looked-up slot (panels 2 and 3)
//     +0x10E / +0x116 bytes, indexed by the looked-up slot (panels 0 and 1)
//
// Each array is asked for its count first and falls back to the shared default
// block when the index is past the end -- the count is unsigned, so a negative
// index would fall back too.
//
// The looked-up slot comes from the registry at 0x009B09D4: the object at
// self+0x84, field +0xA4, carries a sixteen-bit handle at +0xA; the short
// array at registry+0x14 has, at that handle, a count followed by that many
// slot numbers; and the entry table at registry+0x1C is eight bytes per slot.
// The first slot whose first word is 0x796C0CB0 wins and its second word is
// the answer.  No name for that hash is known, so it stays a literal.  A
// handle of 0xFFFF, a count of zero or less, no match, or a null entry
// pointer all leave the answer at zero.
//
// The reading itself: the panel entry's second float, negated, is the base;
// a byte from one of the two byte arrays -- or the override at 0x009B0960 /
// 0x009B0964 when that is not zero -- is scaled by 0.001 and added to it with
// the sign of the base, so the reading grows away from zero either way.  The
// sign test is `test ah,0x41` after `fcomp` against zero, which negates on
// anything that is not an ordered greater-than: a NaN base negates.
//
// Then two ratios are written, at self+0x130 and self+0x140.  Each is a
// quotient of two numbers unless either is not strictly above zero, in which
// case it is 1.0 -- again `test ah,0x41`, so a NaN in either place gives 1.0.
//
// Two details of the original are worth naming because they are not mistakes
// of this reading.
//
//   * the sixteen-byte panel entry is looked up twice.  The first time is
//     guarded by the array count and may fall back to the default block; the
//     second, at 0x0074D9C3, is not guarded at all and always addresses
//     `record + 0x10 + panel * 0x10`.  When the array is shorter than four
//     entries the second read goes past its end.  That is reproduced here.
//   * MSVC copied all four words of that entry into the frame at 0x0074D9D1
//     through 0x0074D9EE and read only the last of them back.  The other
//     three stores are dead and are not written out here; nothing observes
//     them.
void NFS_THISCALL CarRenderInfo_UpdateWheelYRenderOffset(void* self) {
    auto* const car_render_info = static_cast<::nfs::world::CarRenderInfo*>(self);
    if (car_render_info->field_88 == nullptr) {
        car_render_info->field_110 = 0.0f;
        car_render_info->field_114 = 0.0f;
        car_render_info->field_118 = 0.0f;
        car_render_info->field_11c = 0.0f;
        return;
    }

    for (unsigned panel = 0; panel < 4u; ++panel) {
        void* const record = At<void*>(self, 0x17b4u);
        const unsigned late = (panel >= 2u) ? 1u : 0u;

        const float* entry;
        if (panel < static_cast<const Array*>(record)->Count()) {
            entry = reinterpret_cast<const float*>(
                Bytes(record, 0x10u + panel * 0x10u));
        } else {
            entry = static_cast<const float*>(
                DefaultValuePtr(0x10));
        }

        float& reading = At<float>(self, 0x110u + panel * 4u);
        reading = -entry[1];

        unsigned pick = 0;
        void* const owner = At<void*>(At<void*>(self, 0x84u), 0xa4u);
        if (owner != nullptr) {
            const unsigned short handle = At<unsigned short>(owner, 0xau);
            if (handle != 0xffffu) {
                void* const registry = ::nfs::world::VehiclePartRegistry().registry;
                const short* const heads =
                    static_cast<const short*>(At<void*>(registry, 0x14u));
                const int total = heads[handle];
                if (total > 0) {
                    const unsigned char* const table =
                        static_cast<const unsigned char*>(
                            At<void*>(registry, 0x1cu));
                    const short* const walk = heads + handle + 1;
                    for (int step = 0; step < total; ++step) {
                        const unsigned char* const candidate =
                            table + static_cast<int>(walk[step]) * 8;
                        if (*reinterpret_cast<const unsigned*>(candidate) !=
                            0x796c0cb0u) {
                            continue;
                        }
                        if (candidate != nullptr) {
                            pick = *reinterpret_cast<const unsigned*>(
                                candidate + 4);
                        }
                        break;
                    }
                }
            }
        }

        unsigned amount;
        const unsigned forced =
            Global<unsigned>(late == 0 ? NFS_AT(bss_009B0960) : NFS_AT(bss_009B0964));
        if (forced != 0) {
            amount = forced;
        } else {
            const unsigned header = (late == 0) ? 0x10eu : 0x100u;
            const unsigned first = (late == 0) ? 0x116u : 0x108u;
            const unsigned char* source;
            if (pick < reinterpret_cast<const Array*>(Bytes(record, header))->Count()) {
                source = Bytes(record, first) + pick;
            } else {
                source = static_cast<const unsigned char*>(
                    DefaultValuePtr(1));
            }
            amount = *source;
        }

        long double bump = static_cast<long double>(static_cast<int>(amount)) *
                           0.001f;
        if (!(reading > 0.0f)) {
            bump = -bump;
        }
        reading = static_cast<float>(bump + reading);

        const float against = At<float>(self, 0x120u + late * 4u);
        const float other = At<float>(self, 0x128u + late * 4u);

        const float* scaleSource;
        if (panel < reinterpret_cast<const Array*>(Bytes(record, 0xd4u))->Count()) {
            scaleSource =
                reinterpret_cast<const float*>(Bytes(record, 0xdcu + panel * 4u));
        } else {
            scaleSource = static_cast<const float*>(
                DefaultValuePtr(4));
        }
        const float scale = *scaleSource;

        const float* pair;
        if (pick < reinterpret_cast<const Array*>(Bytes(record, 0x50u))->Count()) {
            pair = reinterpret_cast<const float*>(
                Bytes(record, 0x58u + pick * 8u));
        } else {
            pair = static_cast<const float*>(
                DefaultValuePtr(8));
        }

        const float measured = static_cast<float>(
            static_cast<long double>(late == 0 ? pair[0] : pair[1]) * scale);

        const float* const raw =
            reinterpret_cast<const float*>(Bytes(record, 0x10u + panel * 0x10u));
        const float trailing = raw[3];

        if (against > 0.0f && measured > 0.0f) {
            At<float>(self, 0x130u + panel * 4u) =
                static_cast<float>(static_cast<long double>(measured) / against);
        } else {
            At<float>(self, 0x130u + panel * 4u) = 1.0f;
        }

        if (other > 0.0f && trailing > 0.0f) {
            At<float>(self, 0x140u + panel * 4u) =
                static_cast<float>(static_cast<long double>(trailing) / other);
        } else {
            At<float>(self, 0x140u + panel * 4u) = 1.0f;
        }
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0074d780, nfs::attrib::CarRenderInfo_UpdateWheelYRenderOffset);
NFS_DIAGNOSTIC_CODE(0x0074d780, nfs::attrib::CarRenderInfo_UpdateWheelYRenderOffset);
