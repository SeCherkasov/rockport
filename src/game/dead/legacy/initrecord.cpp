#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"

namespace nfs::sweep05 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// Twins: 0x00498EE0 (vtable_00895998, kind 0x19) and 0x0049BD70
// (vtable_00895bb0, kind 0x16). Zeroes +4/+c/+10(word), stamps vtable and
// KindId.
template <auto Vtable, unsigned KindId>
void* NFS_THISCALL ConstructKindB(void* self) {
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = KindId;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned short>(self, 0x10) = 0;
    return self;
}

namespace {

// ---------------------------------------------------------------------------
// Group B: bit-packed record-layout arithmetic. A kind descriptor stores a
// bit width `bw` and one or more element counts as small fields; these
// functions compute the byte span a variable-width sub-array occupies, or
// the address of one block within it. `RoundDownEven` mirrors the
// `and x, 0xFFFFFFFE` the original ends each formula with.

inline unsigned RoundDownEven(unsigned x) { return x & ~1u; }

}  // namespace

// 0x00495C40: end-of-blocks for the wide (word-count, word-capacity-at-0xc)
// BlockSpan3 family, tail multiplier count*9, with the remainder- and
// count-zero corrections 0x00494FA0 also has.
void* NFS_THISCALL EndOfBlocks3Wide_495c40(void* self) {
    const unsigned bw = At<unsigned char>(self, 0x10);
    const unsigned cap = At<unsigned short>(self, 0xc);
    const unsigned count = At<unsigned short>(self, 0xe);
    const unsigned divisor = 1u << bw;
    const unsigned quotient = cap >> bw;
    const unsigned remainder = cap & (divisor - 1u);
    const unsigned span = RoundDownEven(((1u << bw) + 1u) * count * 3u + 1u);
    unsigned result = reinterpret_cast<unsigned>(self) + span * quotient + count * 9u * 4u + 0x14u;
    if (remainder != 0) {
        result = RoundDownEven(result + (remainder + 1u) * count * 3u + 1u);
    }
    if (At<unsigned short>(self, 0xe) == 0) {
        result = RoundDownEven(result + 1u);
    }
    return reinterpret_cast<void*>(result);
}

// ---------------------------------------------------------------------------
// Group I: struct copies, splits and initializers on the 0x492800/0x493960/
// 0x49a100 family of records.

// 0x00492800 (called by 0x004A2B90): copies an 0x21-byte-ish source record
// (skipping +0xc/+0x1c, which the original leaves at zero) plus a second
// 12-byte source into the tail, with a fixed 1.0f at the very end.
void* NFS_THISCALL ConstructFromTwoSources_492800(void* self, const void* posSource,
                                                   const void* extra) {
    At<unsigned>(self, 0x0) = At<unsigned>(posSource, 0x0);
    At<unsigned>(self, 0x4) = At<unsigned>(posSource, 0x4);
    At<unsigned>(self, 0x8) = At<unsigned>(posSource, 0x8);
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = At<unsigned>(posSource, 0xc);
    At<unsigned>(self, 0x14) = At<unsigned>(posSource, 0x10);
    At<unsigned>(self, 0x18) = At<unsigned>(posSource, 0x14);
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = At<unsigned>(posSource, 0x18);
    At<unsigned>(self, 0x24) = At<unsigned>(posSource, 0x1c);
    At<unsigned>(self, 0x28) = At<unsigned>(posSource, 0x20);
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = At<unsigned>(extra, 0x0);
    At<unsigned>(self, 0x34) = At<unsigned>(extra, 0x4);
    At<unsigned>(self, 0x38) = At<unsigned>(extra, 0x8);
    At<unsigned>(self, 0x3c) = 0x3f800000u;
    return self;
}

// 0x00499AA0 (called by 0x0049A1A0): cdecl -- `this` is unused, self and out
// come explicitly through the stack alongside the selector. Picks one of
// three vec3-plus-1.0f sources by selector (0/1/2 -> self+0/+0x10/+0x20);
// any other selector leaves `out` untouched, matching the original, which
// falls out the bottom without ever reaching a write.
void ExtractVec3_499aa0(void* self, void* out, unsigned selector) {
    unsigned* dest = static_cast<unsigned*>(out);
    unsigned base;
    if (selector == 0) {
        base = 0x0;
    } else if (selector == 1) {
        base = 0x10;
    } else if (selector == 2) {
        base = 0x20;
    } else {
        return;
    }
    dest[0] = At<unsigned>(self, base);
    dest[1] = 0;
    dest[2] = At<unsigned>(self, base + 0x8);
    dest[3] = 0x3f800000u;
}

}  // namespace nfs::sweep05

NFS_BIND_CODE(0x00498EE0, nfs::sweep05::ConstructKindB<NFS_COPY_LOCATION(rdata_00895908, 0x90), 0x19u>);
NFS_DIAGNOSTIC_CODE(0x00498EE0, nfs::sweep05::ConstructKindB<NFS_COPY_LOCATION(rdata_00895908, 0x90), 0x19u>);
NFS_BIND_CODE(0x0049BD70, nfs::sweep05::ConstructKindB<NFS_COPY_LOCATION(rdata_00895BB0), 0x16u>);
NFS_DIAGNOSTIC_CODE(0x0049BD70, nfs::sweep05::ConstructKindB<NFS_COPY_LOCATION(rdata_00895BB0), 0x16u>);

// Group B: bit-packed record-layout arithmetic.
NFS_BIND_CODE(0x00495C40, nfs::sweep05::EndOfBlocks3Wide_495c40);
NFS_DIAGNOSTIC_CODE(0x00495C40, nfs::sweep05::EndOfBlocks3Wide_495c40);

// Group I: struct copies, splits and initializers.
NFS_BIND_CODE(0x00492800, nfs::sweep05::ConstructFromTwoSources_492800);
NFS_DIAGNOSTIC_CODE(0x00492800, nfs::sweep05::ConstructFromTwoSources_492800);
NFS_BIND_CODE(0x00499AA0, nfs::sweep05::ExtractVec3_499aa0);
NFS_DIAGNOSTIC_CODE(0x00499AA0, nfs::sweep05::ExtractVec3_499aa0);
