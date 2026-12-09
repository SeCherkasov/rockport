#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// ExpandStateToFloats, zPlatform.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

}  // namespace

// 0x006BFFD0. The state block at 0x0099434C refreshed for `which`, then spread
// into eight floats for the caller. The two ranges come out of one reciprocal:
// the block's first field is a fraction, `(1 - fraction) * scale` doubled is
// the span, and six and two hundred and fifty over that span are what the
// caller reads. The four bytes at 0x00994360 are a colour, and they land in
// the record back to front -- 0x62 at +0x10, 0x61 at +0x14, 0x60 at +0x18.
//
// A span at or under 1e-5 has no reciprocal worth taking, and the original
// then writes nothing but a zero at +8 and leaves the other seven fields as
// the caller left them.
void ExpandStateToFloats_6bffd0(int which, void* result) {
    ::nfs::CodeAt<void NFS_THISCALL(void*, int, int, int)>(0x0072a170u)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(bss_0099434C)), which, 1, 0);

    const long double half =
        (Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - NFS_OBJ(bss_0099434C, .field_00)) *
        NFS_OBJ(bss_0099435C);
    const long double span = half + half;
    if (!(span > Constant(NFS_AT_INT(sharedFloat1eMinus5)))) {
        ::nfs::StoreWord(result, 0x08, 0u);
        return;
    }

    const long double inverse = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / span;
    At<float>(result, 0x00) = Constant(NFS_AT_INT(rdata_008ADF84)) * inverse;
    At<float>(result, 0x04) = inverse * Constant(NFS_AT_INT(rdata_008ADF88));
    At<float>(result, 0x08) =
        Wide(static_cast<int>(*::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(bss_00994360, 0x3)))) *
        Constant(NFS_AT_INT(rdata_008AE8F4));
    At<float>(result, 0x0c) =
        Wide(NFS_OBJ(bss_00994354, .field_00)) * Constant(NFS_AT_INT(rdata_008ADF8C));

    // The first of the three colour bytes is read as a word and masked, the
    // other two with a byte load; the original spells them that way and the
    // values are the same either way.
    At<float>(result, 0x18) =
        Wide(static_cast<int>(Global<unsigned>(NFS_AT(bss_00994360)) & 0xffu)) *
        Constant(NFS_AT_INT(sharedUnsignedByteNormalizationScale));
    At<float>(result, 0x14) =
        Wide(static_cast<int>(*::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(bss_00994360, 0x1)))) *
        Constant(NFS_AT_INT(sharedUnsignedByteNormalizationScale));
    At<float>(result, 0x10) =
        Wide(static_cast<int>(*::nfs::OpaqueAt<unsigned char>(NFS_AT_INT(bss_00994360, 0x2)))) *
        Constant(NFS_AT_INT(sharedUnsignedByteNormalizationScale));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006bffd0, nfs::world::ExpandStateToFloats_6bffd0);
NFS_DIAGNOSTIC_CODE(0x006bffd0, nfs::world::ExpandStateToFloats_6bffd0);
