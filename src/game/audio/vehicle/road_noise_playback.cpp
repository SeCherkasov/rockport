#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/voices/stitch_loop.h"
#include "game/audio/vehicle/road_noise_voice.h"
#include "game/audio/vehicle/road_noise_construction.h"
#include "game/audio/curves/sound_curves.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/vehicle/road_noise_sound.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int Constant_4b0b70(unsigned selector);
int NFS_THISCALL Guarded_831782(void* self);
int NFS_THISCALL Guarded_83198b(void* self, void* argument);
int RegisterUnderMutex(void* fn);
void NFS_THISCALL SetCsisName_4b8db0(void* /*self*/, void* object);
}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Native channel selectors use unchecked, wrapping 32-bit address arithmetic.
// Keep that boundary explicit instead of assuming a valid C++ array index.
using RawPointer __attribute__((may_alias)) = void*;
void* volatile& ChannelSlot(RoadNoiseSound* sound, unsigned member, int side) {
    return *reinterpret_cast<volatile RawPointer*>(
        reinterpret_cast<unsigned>(sound) + member + static_cast<unsigned>(side) * 4u);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

void* LockedAlloc(unsigned size) {
    return ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(size);
}

void LockedFree(void* block) {
    RegisterUnderMutex(block);
}

void LockedDestroy(void* object) {
    Guarded_831782(object);
}

int LockedBuild(void* list, void* input, void* out) {
    return ::nfs::CodeAt<int(void*, void*, void*)>(0x00831a8au)(list, input, out);
}

void LockedRequest(void* list, void* request) {
    Guarded_83198b(list, request);
}

void LockedRead(void* object, unsigned* out) {
    MessageBankNodeLists::ReadReferenceCount(object, out);
}

void Announce(void* subject) {
    SetCsisName_4b8db0(nullptr, subject);
}

void ShutDownPair(void* object) {
    Destroy_4b0e30(object);
}

void* BindToKey(void* object, unsigned key) {
    return ConstructStitchLoop_4cfd10(
        object, key);
}

void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

void Release(void* block) {
    ::nfs::memory::runtime::Release(block);
}

int ScaleOfMode(unsigned mode) {
    return Constant_4b0b70(mode);
}

float ReadCurve(RangeCurve& curve, float value) {
    return curve.Sample(__builtin_bit_cast(unsigned, value));
}

__attribute__((always_inline)) inline int Clamp(int value, int low, int high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

__attribute__((always_inline)) inline void ReleaseNode(void* node) {
    if (road_noise_detail::VoiceAt(node).handle != nullptr) {
        LockedDestroy(road_noise_detail::VoiceAt(node).handle);
    }
    LockedFree(node);
}

}  // namespace

void RoadNoiseSound::PlaySurface(int mode, int index) {
    void* const self = this;
    // 0x004DB01F
    {
        void* const held = ChannelSlot(this, offsetof(RoadNoiseSound, surfaceVoices), index);
        if (held != nullptr) {
            ReleaseNode(held);
        }
    }

    // 0x004DB03D
    {
        void* const held = ChannelSlot(this, offsetof(RoadNoiseSound, surfaceLoops), index);
        if (held != nullptr) {
            ShutDownPair(held);
            Release(held);
        }
    }

    // 0x004DB059
    if (mode >= 8) {
        void* const object = Allocate(0x14);
        road_noise_detail::Construct(object, [&] {
            void* const completed = object != nullptr
                ? BindToKey(object, 0x4b41dec8u) : nullptr;
            ChannelSlot(this, offsetof(RoadNoiseSound, surfaceLoops), index) = completed;
        }, road_noise_detail::FreeLoopAllocation);
        return;
    }

    // 0x004DB0BC
    Announce(self);

    void* node = LockedAlloc(0x30);
    void* inner;
    road_noise_detail::Construct(node, [&] {
        if (node != nullptr) {
            road_noise_detail::VoiceAt(node).mode = Clamp(mode, 0, 0xf);
            road_noise_detail::VoiceAt(node).level = 0;
            road_noise_detail::VoiceAt(node).pitch = 0x1000;
            road_noise_detail::VoiceAt(node).pan = 0;
            road_noise_detail::VoiceAt(node).unk_14 = 0;
            road_noise_detail::VoiceAt(node).unk_18 = 0;
            road_noise_detail::VoiceAt(node).unk_1c = 0;
            road_noise_detail::VoiceAt(node).unk_20 = 0x61a8;
            road_noise_detail::VoiceAt(node).unk_24 = 0;
            road_noise_detail::VoiceAt(node).unk_28 = 0x7fff;
            road_noise_detail::VoiceAt(node).trailing = 0;

            void* const list = reinterpret_cast<void*>(NFS_AT(bss_00914A4C));
            if (LockedBuild(list, Field(node, 0x04), node) < 0) {
                LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0278)));
                LockedBuild(list, Field(node, 0x04), node);
            }
        }
        ChannelSlot(this, offsetof(RoadNoiseSound, surfaceVoices), index) = node;
        // Native state one also covers the unconditional inner read.
        inner = *static_cast<RawPointer const volatile*>(::nfs::Opaque(node));
    }, road_noise_detail::FreeLibraryNode);
    if (inner != nullptr) {
        unsigned reading = 0;
        LockedRead(inner, &reading);
    }
}

void RoadNoiseSound::PlayTransition(int mode, int index) {
    void* const self = this;
    auto* const roadnoise = this;
    // 0x004ED4DC..0x004ED514
    void* const vectors = At<void*>(roadnoise->base.owner, 0x34);
    const long double x = At<float>(vectors, 0x50);
    const long double y = At<float>(vectors, 0x54);
    const long double z = At<float>(vectors, 0x58);
    volatile float slot = static_cast<float>(
        ::nfs::SquareRoot(x * x + y * y + z * z) * Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond)));
    const float length = slot;

    // 0x004ED518
    const int scale = (ScaleOfMode(static_cast<unsigned>(mode)) * 0x7fff) >> 15;

    // 0x004ED523. One field of the packed record, chosen by the mode.
    int selected = 0;
    {
        void* const packed = reinterpret_cast<void*>(roadnoise->base.unk_10);
        if (packed != nullptr) {
            if (mode == 2) {
                selected = (At<int>(packed, 0x18) >> 16) & 0x7fff;
            } else if (mode == 3) {
                selected = At<int>(packed, 0x1c) & 0x7fff;
            } else {
                selected = At<int>(packed, 0x04) & 0x7fff;
            }
        }
    }
    const int level = (selected * scale) >> 15;

    // 0x004ED57E. Published before the node is built, and written a word at a
    // time so that the reads of the neighbouring pointer array below cannot be
    // moved across it.
    ::nfs::StoreWord(self, 0x60u + static_cast<unsigned>(index) * 4u, level);

    // 0x004ED582
    const int pitch = ::nfs::math::IntegerConversion::ToInt32(
        ReadCurve(sound_curves::RoadNoisePitch(), length));

    Announce(self);

    // 0x004ED59C
    {
        void* const held = ChannelSlot(this, offsetof(RoadNoiseSound, transitionVoices), index);
        if (held != nullptr) {
            ReleaseNode(held);
        }
    }

    void* const node = LockedAlloc(0x30);
    road_noise_detail::Construct(node, [&] {
        if (node != nullptr) {
            // 0x004ED5D8
            void* const packed = reinterpret_cast<void*>(roadnoise->base.unk_10);

            int trailing = 0;
            if (packed != nullptr) {
                trailing = (At<int>(packed, 0x1c) >> 16) & 0x7fff;
            }

            int pan = 0;
            if (packed != nullptr) {
                const unsigned word = *static_cast<const volatile unsigned*>(packed);
                void* const owner = At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24);
                const int gate = *reinterpret_cast<const volatile int*>(static_cast<unsigned char*>(owner) + 0x24);
                if (gate != 0) {
                    const int shift = index != 0 ? 16 : 0;
                    pan = static_cast<int>((word >> shift) & 0xffffu);
                }
            }

            road_noise_detail::VoiceAt(node).mode = Clamp(mode, 0, 0xf);
            road_noise_detail::VoiceAt(node).level = Clamp(level, 0, 0x7fff);
            road_noise_detail::VoiceAt(node).pitch = Clamp(pitch, 0, 0x1fff);
            road_noise_detail::VoiceAt(node).pan = Clamp(pan, 0, 0xffff);
            road_noise_detail::VoiceAt(node).unk_14 = 1;
            road_noise_detail::VoiceAt(node).unk_18 = 0;
            road_noise_detail::VoiceAt(node).unk_1c = 0;
            road_noise_detail::VoiceAt(node).unk_20 = 0x61a8;
            road_noise_detail::VoiceAt(node).unk_24 = 0;
            road_noise_detail::VoiceAt(node).unk_28 = 0x7fff;
            road_noise_detail::VoiceAt(node).trailing = Clamp(trailing, 0, 0x7fff);

            void* const list = reinterpret_cast<void*>(NFS_AT(bss_00914944));
            if (LockedBuild(list, Field(node, 0x04), node) < 0) {
                LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0280)));
                LockedBuild(list, Field(node, 0x04), node);
            }
        }
        ChannelSlot(this, offsetof(RoadNoiseSound, transitionVoices), index) = node;
    }, road_noise_detail::FreeLibraryNode);
}

}  // namespace nfs::audio
