#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {

float CosineOfAngle(float angle);

}  // namespace nfs::math

namespace nfs::sweep16 {

using nfs::CodeAt;
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081FB38. Where `position` sits between `low` and `high`, taken to the
// quarter turn: the ratio times pi/2 goes through both the sine at 0x008243C5
// and the cosine at 0x00824349, and the pair lands in the caller's two floats.
// The multiplications by the degree-to-radian constant cancel; they are the
// original's and are kept.
void SinCosOfRatio_81fb38(float* answer, float high, float low,
                          float position) {
    const float scale = NFS_OBJ(rdata_008C5C94, .field_00);
    const float span = position * scale - low * scale;
    const float whole = high * scale - low * scale;
    const float angle = (span / whole) * NFS_OBJ(sharedHalfPi);
    answer[0] = ::nfs::CodeAt<float(float)>(0x008243c5u)(angle);
    answer[1] = nfs::math::CosineOfAngle(angle);
}

// 0x00822DBD. A 0x5C-byte mixer slot put back to the start of a block: the
// gain is cleared, the pending curve at +0x38 is copied over the live one at
// +0x34, the pending per-channel values at +0x1C are copied over +0x4, and the
// state byte says 2. Both curve pointers are re-read on every step because the
// original re-reads them.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
void ResetMixSlot_822dbd(int slot) {
    unsigned char* const cell = Global<unsigned char*>(
        NFS_ADDR(nfs::audio::MixerWorkingSetState().recordTable)) + slot * 0x5c;
    At<unsigned char>(cell, 1) = 0u;
    // `fstp DWORD PTR [eax+0x3c]` at 0x00822DD3, and the channel loop below
    // walks `0x1c + i*4` as `int`: at eight channels that index lands on this
    // very word. The two accesses are of different types, so the store goes
    // through memcpy and every later load is obliged to see it.
    ::nfs::StoreWord(cell, 0x3cu, 0.0f);
    const int width = Global<int>(NFS_ADDR(nfs::audio::AudioVoiceLaneState().channelCount));
    for (int i = 0; i < width; ++i) {
        const float* const from = At<const float*>(cell, 0x38);
        float* const to = At<float*>(cell, 0x34);
        to[i] = from[i];
    }
    const int channels = NFS_OBJ(bss_009C2319);
    for (int i = 0; i < channels; ++i) {
        At<int>(cell, 4 + i * 4) = At<int>(cell, 0x1c + i * 4);
    }
    At<unsigned char>(cell, 0) = 2u;
}

}  // namespace nfs::sweep16

NFS_BIND_CODE(0x0081fb38, nfs::sweep16::SinCosOfRatio_81fb38);
NFS_DIAGNOSTIC_CODE(0x0081fb38, nfs::sweep16::SinCosOfRatio_81fb38);
NFS_BIND_CODE(0x00822dbd, nfs::sweep16::ResetMixSlot_822dbd);
NFS_DIAGNOSTIC_CODE(0x00822dbd, nfs::sweep16::ResetMixSlot_822dbd);
