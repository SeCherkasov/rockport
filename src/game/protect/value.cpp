#include "game/protect/value.h"

#include "core/hook.h"

namespace nfs::protect {
namespace {

// The inside half: the bits under the mask are replaced, and what they are
// replaced with is a function of the bits outside the mask only. Nothing
// outside the mask is touched, which is what makes this its own inverse.
unsigned MixInside(const Keys* keys, unsigned value) {
    const unsigned outside = value & ~keys->mask;
    const unsigned mixed = outside ^ ((outside + keys->add_1c) * keys->mul_18) ^
                           ((outside + keys->add_24) * keys->mul_20);
    return (mixed & keys->mask) ^ value;
}

// The outside half, the mirror of it.
unsigned MixOutside(const Keys* keys, unsigned value) {
    const unsigned inside = value & keys->mask;
    const unsigned mixed = inside ^ ((inside + keys->add_28) * keys->mul_2c) ^
                           ((inside + keys->add_30) * keys->mul_34);
    return (mixed & ~keys->mask) ^ value;
}

}  // namespace

unsigned Encode(const Keys* keys, unsigned value) {
    return MixOutside(keys, MixInside(keys, value));
}

unsigned Decode(const Keys* keys, unsigned value) {
    return MixInside(keys, MixOutside(keys, value));
}

}  // namespace nfs::protect

// Thirty copies of each, one per translation unit that needed one. The linker
// folded none of them, and the watermark is why: each copy carries its own
// address as an immediate, so no two are byte-identical. That immediate is the
// only thing that separates one copy from another -- it and its twin at the
// far end of the body are the whole of the difference, checked instruction by
// instruction against a copy that was read by hand.

NFS_BIND_CODE(0x005784d0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x005784d0, nfs::protect::Encode);
NFS_BIND_CODE(0x00578820, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00578820, nfs::protect::Encode);
NFS_BIND_CODE(0x00578c60, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00578c60, nfs::protect::Encode);
NFS_BIND_CODE(0x005e0510, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x005e0510, nfs::protect::Encode);
NFS_BIND_CODE(0x005e08e0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x005e08e0, nfs::protect::Encode);
NFS_BIND_CODE(0x005e0bf0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x005e0bf0, nfs::protect::Encode);
NFS_BIND_CODE(0x005e0f00, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x005e0f00, nfs::protect::Encode);
NFS_BIND_CODE(0x005e1240, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x005e1240, nfs::protect::Encode);
NFS_BIND_CODE(0x00655db0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00655db0, nfs::protect::Encode);
NFS_BIND_CODE(0x006560d0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006560d0, nfs::protect::Encode);
NFS_BIND_CODE(0x00656430, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00656430, nfs::protect::Encode);
NFS_BIND_CODE(0x00656740, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00656740, nfs::protect::Encode);
NFS_BIND_CODE(0x00656a90, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00656a90, nfs::protect::Encode);
NFS_BIND_CODE(0x00656da0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x00656da0, nfs::protect::Encode);
NFS_BIND_CODE(0x006570b0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006570b0, nfs::protect::Encode);
NFS_BIND_CODE(0x006573c0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006573c0, nfs::protect::Encode);
NFS_BIND_CODE(0x006cc850, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006cc850, nfs::protect::Encode);
NFS_BIND_CODE(0x006ccb60, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006ccb60, nfs::protect::Encode);
NFS_BIND_CODE(0x006ccee0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006ccee0, nfs::protect::Encode);
NFS_BIND_CODE(0x006cd1f0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006cd1f0, nfs::protect::Encode);
NFS_BIND_CODE(0x006cd500, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006cd500, nfs::protect::Encode);
NFS_BIND_CODE(0x006cd810, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006cd810, nfs::protect::Encode);
NFS_BIND_CODE(0x006cdb20, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006cdb20, nfs::protect::Encode);
NFS_BIND_CODE(0x006cdec0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006cdec0, nfs::protect::Encode);
NFS_BIND_CODE(0x006ce1d0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006ce1d0, nfs::protect::Encode);
NFS_BIND_CODE(0x006ce4e0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x006ce4e0, nfs::protect::Encode);
NFS_BIND_CODE(0x007a7fb0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x007a7fb0, nfs::protect::Encode);
NFS_BIND_CODE(0x007a82d0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x007a82d0, nfs::protect::Encode);
NFS_BIND_CODE(0x007a85f0, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x007a85f0, nfs::protect::Encode);
NFS_BIND_CODE(0x007a8910, nfs::protect::Encode);
NFS_DIAGNOSTIC_CODE(0x007a8910, nfs::protect::Encode);

NFS_BIND_CODE(0x00578650, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00578650, nfs::protect::Decode);
NFS_BIND_CODE(0x005789a0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x005789a0, nfs::protect::Decode);
NFS_BIND_CODE(0x00578de0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00578de0, nfs::protect::Decode);
NFS_BIND_CODE(0x005e0690, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x005e0690, nfs::protect::Decode);
NFS_BIND_CODE(0x005e0a60, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x005e0a60, nfs::protect::Decode);
NFS_BIND_CODE(0x005e0d70, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x005e0d70, nfs::protect::Decode);
NFS_BIND_CODE(0x005e1080, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x005e1080, nfs::protect::Decode);
NFS_BIND_CODE(0x005e13c0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x005e13c0, nfs::protect::Decode);
NFS_BIND_CODE(0x00655f30, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00655f30, nfs::protect::Decode);
NFS_BIND_CODE(0x00656250, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00656250, nfs::protect::Decode);
NFS_BIND_CODE(0x006565b0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006565b0, nfs::protect::Decode);
NFS_BIND_CODE(0x006568c0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006568c0, nfs::protect::Decode);
NFS_BIND_CODE(0x00656c10, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00656c10, nfs::protect::Decode);
NFS_BIND_CODE(0x00656f20, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00656f20, nfs::protect::Decode);
NFS_BIND_CODE(0x00657230, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00657230, nfs::protect::Decode);
NFS_BIND_CODE(0x00657540, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x00657540, nfs::protect::Decode);
NFS_BIND_CODE(0x006cc9d0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006cc9d0, nfs::protect::Decode);
NFS_BIND_CODE(0x006ccce0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006ccce0, nfs::protect::Decode);
NFS_BIND_CODE(0x006cd060, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006cd060, nfs::protect::Decode);
NFS_BIND_CODE(0x006cd370, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006cd370, nfs::protect::Decode);
NFS_BIND_CODE(0x006cd680, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006cd680, nfs::protect::Decode);
NFS_BIND_CODE(0x006cd990, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006cd990, nfs::protect::Decode);
NFS_BIND_CODE(0x006cdca0, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006cdca0, nfs::protect::Decode);
NFS_BIND_CODE(0x006ce040, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006ce040, nfs::protect::Decode);
NFS_BIND_CODE(0x006ce350, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006ce350, nfs::protect::Decode);
NFS_BIND_CODE(0x006ce660, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x006ce660, nfs::protect::Decode);
NFS_BIND_CODE(0x007a8130, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x007a8130, nfs::protect::Decode);
NFS_BIND_CODE(0x007a8450, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x007a8450, nfs::protect::Decode);
NFS_BIND_CODE(0x007a8770, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x007a8770, nfs::protect::Decode);
NFS_BIND_CODE(0x007a8a90, nfs::protect::Decode);
NFS_DIAGNOSTIC_CODE(0x007a8a90, nfs::protect::Decode);
