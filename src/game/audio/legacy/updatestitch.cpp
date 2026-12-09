#include "game/anim/skeleton/skeleton_pose.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int RegisterUnderMutex(void* fn);;
using RegisterUnderMutexFn = int(void* fn);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL SetCsisName_4b8db0(void* /*self*/, void* object);
void NFS_THISCALL cStichWrapper_Update(void* self, const void* settings);
}  // namespace nfs::audio
namespace nfs::math {
void* BlendFourAndNormalize(float amount, const void* first, const void* second, void* result);
void TurnPointByQuaternion(const void* quaternion, const void* vector, void* result);
}  // namespace nfs::math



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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004EFA80. Thiscall, no stack words, bare `ret`. The words +0x2C and
// +0x34 of the part at +0x0C are zeroed. Nothing more unless the source
// at +0x48 is live (byte +0x38) and there is a stitch at +0x44. From the
// shape at +0x10, when there is one: the pitch multiplier of the low half
// of its +0x1C (0x004EA620) goes to +0x34; its first word's low half goes
// to +0x38 while the sound manager's +0x24 has a nonzero +0x24; the
// fifteen-bit field picked by the source kind at +0x50 (through the
// original's switch table at 0x004EFBAC: two words per slot, low half
// first) goes to +0x30; and the high half of +0x1C, fifteen bits, to
// +0x40. Without a shape all four are zero. The stitch is then updated
// with the block at +0x2C (0x004CD570).
using StitchPitchFn = int(int packed);
using StitchUpdateFn = void NFS_THISCALL(void* self, const void* settings);
namespace {

// The switch at 0x004EFADE, source kind to field index.
unsigned StitchField(int kind) {
    switch (kind) {
    case 2: return 2;
    case 3: return 8;
    case 4: return 4;
    case 5: return 5;
    case 6: return 6;
    case 7: return 7;
    case 8: return 3;
    case 10: return 9;
    case 12: return 10;
    default: return 1;
    }
}

}  // namespace

void NFS_THISCALL UpdateStitch_4efa80(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(At<void*>(at, 0x0c), 0x2c) = 0;
    At<unsigned>(At<void*>(at, 0x0c), 0x34) = 0;
    void* const source = At<void*>(at, 0x48);
    if (At<unsigned char>(source, 0x38) == 0)
        return;
    void* const stitch = At<void*>(at, 0x44);
    if (stitch == nullptr)
        return;
    unsigned char* const shape = At<unsigned char*>(at, 0x10);
    int pitch = 0;
    if (shape != nullptr)
        pitch = ::nfs::CodeAt<StitchPitchFn>(0x004ea620u)(
            static_cast<int>(At<unsigned>(shape, 0x1c) & 0xffffu));
    const unsigned field = StitchField(At<int>(source, 0x50));
    unsigned first = 0;
    if (shape != nullptr &&
        At<int>(At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24), 0x24) != 0)
        first = At<unsigned>(shape, 0) & 0xffffu;
    At<unsigned>(at, 0x38) = first;
    unsigned value = 0;
    if (shape != nullptr)
        value = (At<unsigned>(shape, (field >> 1) * 4u) >>
                 ((field & 1u) << 4)) &
                0x7fffu;
    At<unsigned>(at, 0x30) = value;
    At<int>(at, 0x34) = pitch;
    At<unsigned>(at, 0x40) =
        shape != nullptr ? (At<unsigned>(shape, 0x1c) >> 16) & 0x7fffu : 0u;
    ::nfs::Named<StitchUpdateFn>(&::nfs::audio::cStichWrapper_Update)(stitch, at + 0x2c);
}
// The Csis calls the two bodies below share: 0x004B8DB0 is stdcall with
// one word and ignores the ecx it is handed; 0x00831667 allocates;
// 0x00831A8A and 0x0083198B are the create-and-retry pair brakemash.cpp
// names; 0x00831782 releases an inner handle, 0x00831682 frees, and
// 0x008311AA reads a handle's word out.
using CsisNoteFn = void NFS_THISCALL (void* /*self*/, void* object);
using CsisAllocFn = void*(unsigned bytes);
using CsisSubmitFn = int(unsigned owner, const int* block, void* self);
using CsisPokeFn = void NFS_THISCALL(void* owner, unsigned token);
using CsisReleaseFn = void* NFS_THISCALL(void* self);
using CsisFreeFn = int (void* block);
using CsisAskFn = int NFS_THISCALL(void* self);
using CsisTellFn = void NFS_THISCALL(void* self, int value);
namespace {

// The nine words after the handle: the clamped first, then 0, 0, 0, 0,
// 25000, 0, 32767, 0; submitted under the class at `owner`, and once
// more after 0x0083198B with `token` when the first attempt fails.
void CreateCsis(unsigned char* object, int first, unsigned owner,
                unsigned token) {
    int* const block = reinterpret_cast<int*>(object + 4);
    block[0] = first;
    block[1] = 0;
    block[2] = 0;
    block[3] = 0;
    block[4] = 0;
    block[5] = 0x61a8;
    block[6] = 0;
    block[7] = 0x7fff;
    block[8] = 0;
    if (::nfs::CodeAt<CsisSubmitFn>(0x00831a8au)(owner, block, object) < 0) {
        ::nfs::CodeAt<CsisPokeFn>(0x0083198bu)(reinterpret_cast<void*>(owner),
                                        token);
        ::nfs::CodeAt<CsisSubmitFn>(0x00831a8au)(owner, block, object);
    }
}

}  // namespace

// 0x004E0C60. Thiscall, no stack words, bare `ret`; the exception frame is
// not reproduced. Marks the shape at +0x10 (+0x3C = 1) when there is one,
// frees the instance at +0x28 (its inner handle released first), hands
// the voice at +0x40 what slot 0 of the settings at +0x44 of +0x14
// answers (slot 0x38) and then 0 (slot 0x40), names itself to the sound
// manager, and makes a new 0x28-byte instance of the class at 0x00914924
// whose first word is slot 4 of those settings clamped to 0..50.
void NFS_THISCALL InitSfx_4e0c60(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    void* const shape = At<void*>(at, 0x10);
    if (shape != nullptr)
        At<unsigned>(shape, 0x3c) = 1;
    void* const old = At<void*>(at, 0x28);
    if (old != nullptr) {
        void* const inner = At<void*>(old, 0);
        if (inner != nullptr)
            ::nfs::CodeAt<CsisReleaseFn>(0x00831782u)(inner);
        ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(old);
        At<void*>(at, 0x28) = nullptr;
    }
    void* const owner = At<void*>(at, 0x14);
    void* const settings = At<void*>(owner, 0x44);
    const int value = Slot<CsisAskFn>(settings, 0x00)(settings);
    void* const voice = At<void*>(at, 0x40);
    Slot<CsisTellFn>(voice, 0x38)(voice, value);
    void* const again = At<void*>(at, 0x40);
    Slot<CsisTellFn>(again, 0x40)(again, 0);
    ::nfs::Named<CsisNoteFn>(&::nfs::audio::SetCsisName_4b8db0)(nullptr, self);
    unsigned char* const object =
        static_cast<unsigned char*>(::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x28u));
    if (object == nullptr) {
        At<void*>(at, 0x28) = nullptr;
        return;
    }
    void* const source = At<void*>(owner, 0x44);
    int first = Slot<CsisAskFn>(source, 0x04)(source);
    if (first < 0)
        first = 0;
    else if (first > 0x32)
        first = 0x32;
    CreateCsis(object, first, NFS_AT(bss_00914924), NFS_AT(data_008F0288));
    At<void*>(at, 0x28) = object;
}
// 0x004A6A70. Thiscall, three stack words, `ret 0xC`, answers a byte. The
// shared pose at 0x00911800 is filled by the first channel at +0x18 (slot
// 0x18 with the first word); a refusal answers 0. Its rotation at +0x10
// is kept. With a blend weight at +0x28 of exactly zero (fucompp, mask
// 0x44 `jnp`) that rotation is used as it stands; otherwise the pose is
// reset to the skeleton's still pose (0x0049FF90 on +0x34), filled by the
// second channel at +0x1C with the second word (a refusal answers 0), and
// the kept rotation is blended toward the new one by the weight
// (0x0048D7D0). The result turns the vector (0, 1, 0, 1) (0x0048DEC0),
// and the third word takes its x -- through the FPU -- and its z. The
// answer is 1.
using PoseFillFn = unsigned char NFS_THISCALL(void* self, unsigned key,
                                              void* pose, int flag);
using PoseBlendFn = void*(float weight, const void* from, const void* to,
                         void* out);
using PoseTurnFn = void(const void* rotation, const void* vector,
                        void* out);

unsigned char NFS_THISCALL Heading_4a6a70(void* self, unsigned first,
                                          unsigned second, float* out) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    auto* const pose = static_cast<unsigned char*>(anim::AnimationScratchBuffers()[0].memory);
    void* const channel = At<void*>(at, 0x18);
    if (Slot<PoseFillFn>(channel, 0x18)(channel, first, pose, 0) == 0)
        return 0;
    unsigned kept[4];
    __builtin_memcpy(kept, pose + 0x10, 16);
    unsigned rotation[4];
    if (At<float>(at, 0x28) == Global<const float>(NFS_AT(sharedFloatZero))) {
        __builtin_memcpy(rotation, pose + 0x10, 16);
    } else {
        ::nfs::anim::SkeletonPose::GetStillPose(At<void*>(at, 0x34), pose, 0);
        void* const other = At<void*>(at, 0x1c);
        if (Slot<PoseFillFn>(other, 0x18)(other, second, pose, 0) == 0)
            return 0;
        unsigned target[4];
        __builtin_memcpy(target, pose + 0x10, 16);
        ::nfs::Named<PoseBlendFn>(&::nfs::math::BlendFourAndNormalize)(At<float>(at, 0x28), kept, target,
                                         rotation);
    }
    unsigned turned[4];
    kept[0] = 0;
    kept[1] = 0x3f800000u;
    kept[2] = 0;
    kept[3] = 0x3f800000u;
    ::nfs::Named<PoseTurnFn>(&::nfs::math::TurnPointByQuaternion)(rotation, kept, turned);
    float x;
    __builtin_memcpy(&x, &turned[0], 4);
    out[0] = x;
    __builtin_memcpy(&out[1], &turned[2], 4);
    return 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004efa80, nfs::audio::UpdateStitch_4efa80);
NFS_DIAGNOSTIC_CODE(0x004efa80, nfs::audio::UpdateStitch_4efa80);
NFS_BIND_CODE(0x004e0c60, nfs::audio::InitSfx_4e0c60);
NFS_DIAGNOSTIC_CODE(0x004e0c60, nfs::audio::InitSfx_4e0c60);
NFS_BIND_CODE(0x004a6a70, nfs::audio::Heading_4a6a70);
NFS_DIAGNOSTIC_CODE(0x004a6a70, nfs::audio::Heading_4a6a70);
