#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/field.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_008958b8.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

void* BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* result);
                       // 0x0048D7D0
void QuaternionFromEulerAngles(const float* angles, float* result);
                       // 0x0048DEC0
void NFS_THISCALL UnpackTwelveBitQuad(const void* self, float* result);
  // 0x00496D90
void NFS_THISCALL UnpackSixBitQuad(const void* self, const float* table,
                                   float* result);

}  // namespace nfs::math

namespace nfs::sweep39 {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// ---------------------------------------------------------------------------
// 3. Reading a track and blending it
// ---------------------------------------------------------------------------

// The animation tracks in this band have a fixed element of forty-eight bytes:
// three floats at the head, a quaternion at +0x10, and three more floats at
// +0x20. The blenders below all walk that stride; which of the three parts
// they touch is the only thing that separates them.

// 0x004995D0. Three floats taken from the cursor, each scaled by the constant
// at 0x0089551C, and turned into a quaternion. The cursor is advanced one word
// at a time and written back after every step, not once at the end -- that is
// how the original carries it and the writes are kept where they are.
void ReadEulerTripleAsQuaternion_4995d0(const float** cursor, float* result);

// 0x00499690. Two euler triples, the first into the scratch quaternion at
// 0x0091133C and the second into the answer, then the two blended into the
// answer in place. 0x0048D7D0 reads all four components of both operands
// before it writes any of the answer, so the answer aliasing the second
// operand is safe and the original relies on it.
void ReadTwoEulerTriplesAndBlend_499690(float amount, const float** first,
                                        const float** second, float* result) {
    ReadEulerTripleAsQuaternion_4995d0(first,
                                       ::nfs::anim::AnimationQuaternionBlendScratch());
    ReadEulerTripleAsQuaternion_4995d0(second, result);
    nfs::math::BlendFourAndNormalize(amount, ::nfs::anim::AnimationQuaternionBlendScratch(),
                                     result, result);
}

// 0x004972F0. The pose rebuilt for a key, and the key remembered at +0x28 so
// that the same one asked for twice costs nothing.
//
// Which of the two ways it is rebuilt depends on where the key falls. The key
// shifted right by the descriptor's own shift at +0x10 names a block; when
// that block is the one the caller says is current, the frame inside it is
// unpacked from three-byte quads and added to the base pose at +0x24, and the
// answer goes to +0x30. When it is a different block the block's own key pose
// is unpacked whole from twelve-bit quads straight into +0x30, and the base
// pose is not consulted at all.
void NFS_THISCALL RebuildPoseForKey_4972f0(void* self, const void* descriptor,
                                           int key, int block, int frame) {
    auto* const obj = static_cast<::nfs::anim::Class_008958B8*>(self);
    if (key == obj->field_28) { return; }

    const int shifted = key >> At<unsigned char>(descriptor, 0x10);
    const unsigned char* cursor =
        static_cast<const unsigned char*>(At<const void*>(self, 0x14)) +
        obj->field_18 * shifted;
    const unsigned parts = At<unsigned char>(descriptor, 0x06);

    if (shifted != block) {
        if (parts == 0) {
            obj->field_28 = key;
            return;
        }
        unsigned offset = 0;
        for (unsigned part = 0;
             part < At<unsigned char>(descriptor, 0x06); ++part) {
            nfs::math::UnpackTwelveBitQuad(
                cursor, &At<float>(At<void*>(self, 0x30), offset));
            offset += 0x10;
            cursor += 6;
        }
        obj->field_28 = key;
        return;
    }

    cursor += 3u * ((static_cast<unsigned>(frame) + 2u) * parts);
    if (parts == 0) {
        obj->field_28 = key;
        return;
    }

    unsigned offset = 0;
    unsigned tableOffset = 0;
    for (unsigned part = 0; part < At<unsigned char>(descriptor, 0x06);
         ++part) {
        float unpacked[4];
        nfs::math::UnpackSixBitQuad(
            cursor,
            reinterpret_cast<const float*>(
                static_cast<char*>(At<void*>(self, 0x10)) + tableOffset),
            unpacked);

        At<float>(At<void*>(self, 0x30), offset + 0x0) =
            unpacked[0] + Wide(At<float>(At<void*>(self, 0x24), offset + 0x0));
        At<float>(At<void*>(self, 0x30), offset + 0x4) =
            unpacked[1] + Wide(At<float>(At<void*>(self, 0x24), offset + 0x4));
        At<float>(At<void*>(self, 0x30), offset + 0x8) =
            unpacked[2] + Wide(At<float>(At<void*>(self, 0x24), offset + 0x8));
        At<float>(At<void*>(self, 0x30), offset + 0xc) =
            unpacked[3] + Wide(At<float>(At<void*>(self, 0x24), offset + 0xc));

        cursor += 3;
        offset += 0x10;
        tableOffset += 0x20;
    }

    obj->field_28 = key;
}

}  // namespace nfs::sweep39

NFS_BIND_CODE(0x00499690, nfs::sweep39::ReadTwoEulerTriplesAndBlend_499690);
NFS_DIAGNOSTIC_CODE(0x00499690, nfs::sweep39::ReadTwoEulerTriplesAndBlend_499690);
NFS_BIND_CODE(0x004972f0, nfs::sweep39::RebuildPoseForKey_4972f0);
NFS_DIAGNOSTIC_CODE(0x004972f0, nfs::sweep39::RebuildPoseForKey_4972f0);
