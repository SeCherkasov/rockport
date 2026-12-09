#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/legacy/class_008959e8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep39 {
void NFS_THISCALL BlendSignatureFrames_49dac0(void* self, float amount, int firstFrame, int secondFrame, void* result, const unsigned* mask);
void NFS_THISCALL DecodeSignatureFrame_49ddd0(void* self, int frame, void* result, const unsigned* mask);
}  // namespace nfs::sweep39



// Decode, DecodeAt, Play, zEAXSound.obj.

// zEAXSound.obj: decode a signature at a fractional frame.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x0049DDD0 -- decodes one frame: thiscall, `ret 0xc`.
using Decode4a82c0Fn = void NFS_THISCALL(void* self, int frame, void* result,
                                         const unsigned* mask);
// 0x0049DAC0 -- blends two frames: thiscall, `ret 0x14`.
using Blend4a82c0Fn = void NFS_THISCALL(void* self, float amount, int first,
                                        int second, void* result,
                                        const unsigned* mask);

}  // namespace

// 0x004A82C0, 172 bytes. The frame is the position truncated by _ftol. A
// negative frame decodes frame 0, a frame at or past the last (count at
// +0x0C less one, signed `jl` at 0x004A82F5) decodes the last one. Else the
// fraction `position - frame` is rounded by the `fstp` back into the
// argument slot; when it is not exactly 0.0 (0x00890968; `test ah,0x44` /
// `jnp` sends only "equal" away, so a NaN blends) and `blend` is set, the
// frame and the next are blended by the fraction (0x0049DAC0); otherwise the
// frame alone is decoded (0x0049DDD0). Both callers (0x004A9940,
// 0x004A9960) use its eax as nothing but the callee's leftover, and both
// callees are void in the tree. thiscall, four stack words, `ret 0x10`.
void NFS_THISCALL DecodeAt_4a82c0(void* self, float position, void* result,
                                  bool blend, const unsigned* mask) {
    const int frame = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(position));
    if (frame < 0) {
        ::nfs::Named<Decode4a82c0Fn>(&::nfs::sweep39::DecodeSignatureFrame_49ddd0)(self, 0, result, mask);
        return;
    }
    const int last = At<int>(self, 0xc) - 1;
    if (frame >= last) {
        ::nfs::Named<Decode4a82c0Fn>(&::nfs::sweep39::DecodeSignatureFrame_49ddd0)(self, last, result, mask);
        return;
    }
    volatile float slot = position - static_cast<long double>(frame);
    const float fraction = slot;
    if (fraction != NFS_OBJ(sharedFloatZero) && blend) {
        ::nfs::Named<Blend4a82c0Fn>(&::nfs::sweep39::BlendSignatureFrames_49dac0)(self, fraction, frame,
                                                  frame + 1, result, mask);
        return;
    }
    ::nfs::Named<Decode4a82c0Fn>(&::nfs::sweep39::DecodeSignatureFrame_49ddd0)(self, frame, result, mask);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using DecodeFn_4a9940 = void NFS_THISCALL(void* self, unsigned position,
                                          void* result, unsigned blend,
                                          const void* mask);

}  // namespace

// 0x004A9940, 29 bytes, slot 3 of 0x008959E8. Decodes the channel at
// +0x0C (0x004A82C0, thiscall `ret 0x10`) at the second word into the
// third, with byte +0x10 as blend and no mask; the first word is never
// read (0x004A994F loads [esp+0x10] after two pushes, the second word).
// Thiscall, three stack words, `ret 0xc`.
void NFS_THISCALL Decode_4a9940(void* self, unsigned /*unused*/,
                                unsigned position, void* result) {
    auto* const channel = static_cast<::nfs::anim::Class_008959E8*>(self);
    ::nfs::CodeAt<DecodeFn_4a9940>(0x004a82c0u)(
        channel->field_c, position, result,
        channel->field_10, nullptr);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A82C0: thiscall on the object at +0xC, `ret 0x10`.
using Play4a9960Fn = void NFS_THISCALL(void* player, unsigned first,
                                       unsigned second, unsigned flag,
                                       unsigned third);

// 0x004A9960, 34 bytes. Hands the three words on to 0x004A82C0 on the
// object at +0xC, with the byte +0x10 (zero-extended) slid in before the
// third, and answers 1. Thiscall, `ret 0xc`, al.
bool NFS_THISCALL Play_4a9960(void* self, unsigned first, unsigned second,
                              unsigned third) {
    auto* const channel = static_cast<::nfs::anim::Class_008959E8*>(self);
    ::nfs::CodeAt<Play4a9960Fn>(0x004a82c0u)(
        channel->field_c, first, second,
        static_cast<unsigned>(channel->field_10), third);
    return true;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a82c0, nfs::audio::DecodeAt_4a82c0);
NFS_DIAGNOSTIC_CODE(0x004a82c0, nfs::audio::DecodeAt_4a82c0);
NFS_BIND_CODE(0x004a9940, nfs::audio::Decode_4a9940);
NFS_DIAGNOSTIC_CODE(0x004a9940, nfs::audio::Decode_4a9940);
NFS_BIND_CODE(0x004a9960, nfs::audio::Play_4a9960);
NFS_DIAGNOSTIC_CODE(0x004a9960, nfs::audio::Play_4a9960);
