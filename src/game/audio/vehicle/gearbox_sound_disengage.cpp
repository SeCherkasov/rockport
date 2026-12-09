#if defined(__x86_64__)
#include "game/audio/vehicle/gearbox_sound.h"
namespace nfs::audio {
void GearboxSound::PlayDisengage() { PlayGearboxDisengage(*this, false); }
void GearboxSound::PlaySecondDisengage() { PlayGearboxDisengage(*this, true); }
}
#else
#include "game/audio/original_data/rev_event_names.h"
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/vehicle/gearbox_sound_construction.h"
#include "game/audio/vehicle/gearbox_sound.h"
#include "game/attrib/instances/default_value.h"
#include "game/audio/curves/sound_curves.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio { unsigned NFS_THISCALL EAXSound_SetCsisName(void*,unsigned);  }
namespace nfs::audio {
namespace {
using RawWord __attribute__((may_alias)) = unsigned;

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline int TruncateToInt(long double value) {
    return math::IntegerConversion::ToInt32(value);
}

inline int Clamp(int value, int limit) {
    if (value < 0) {
        return 0;
    }
    return value > limit ? limit : value;
}

using SubmitFn = int(unsigned owner, const int* block, void* self);
using PokeFn = void NFS_THISCALL(void* owner, unsigned token);

inline constexpr unsigned kKey = 0x34beca33u;
inline constexpr auto kOwner = NFS_DATA_LOCATION(bss_009147EC);
inline constexpr auto kToken = NFS_DATA_LOCATION(data_008F0250);

}  // namespace

void GearboxSound::PlayDisengage() {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }

    const float level = At<float>(base.car, 0x64);
    if (level < Constant(NFS_AT(sharedNumeric7000))) {
        return;
    }

    void* weighted = attributes->ValuePointer(kKey, 0);
    if (weighted == nullptr) {
        weighted = attrib::DefaultValuePtr(4u);
    }
    const int weight = At<int>(weighted, 0);

    const int amount =
        TruncateToInt(
            sound_curves::Gearbox().Sample(__builtin_bit_cast(unsigned, level))) *
        weight >> 15;

    int share = 0;
    if (PackedState() != nullptr) {
        share = At<int>(PackedState(), 0x8) & 0x7fff;
    }
    const int mixed = share * amount >> 15;

    EAXSound_SetCsisName(nullptr, NFS_AT(rdata_008990EC));
    void* const made = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x20u);
    if (made == nullptr) {
        disengageVoice = nullptr;
        return;
    }

    gearbox_detail::ConstructNode(made, [&] {
        int span = 0;
        void* const source = PackedState();
        if (source != nullptr) {
            void* const holder = At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24);
            const int gate = *reinterpret_cast<const volatile int*>(
                static_cast<const unsigned char*>(holder) + 0x24);
            const unsigned first = *static_cast<const volatile RawWord*>(source);
            if (gate != 0) {
                span = static_cast<int>(first & 0xffffu);
            }
        }

        void* const carrier = base.car;
        void* const described = At<void*>(carrier, 0xd8);
        const float pitch = At<float>(carrier, 0x64);

        int* const block = &At<int>(made, 0x4);
        block[0] = 0;
        block[1] = Clamp(At<int>(described, 0x94), 0x64);
        block[2] = Clamp(TruncateToInt(pitch), 0x2710);
        block[3] = Clamp(mixed, 0x8013);
        block[4] = Clamp(span, 0x10000);
        block[5] = 0;
        block[6] = 0;

        if (::nfs::CodeAt<SubmitFn>(0x00831a8au)(NFS_LOCATION_ADDRESS(kOwner), block, made) < 0) {
            ::nfs::CodeAt<PokeFn>(0x0083198bu)(
                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kOwner)), NFS_LOCATION_ADDRESS(kToken));
            ::nfs::CodeAt<SubmitFn>(0x00831a8au)(NFS_LOCATION_ADDRESS(kOwner), block, made);
        }

        });
    disengageVoice = made;
}

void GearboxSound::PlaySecondDisengage() {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }

    const float level = At<float>(shifting, 0x68);
    if (level < Constant(NFS_AT(sharedNumeric7000))) {
        return;
    }

    void* weighted = attributes->ValuePointer(kKey, 0);
    if (weighted == nullptr) {
        weighted = ::nfs::attrib::DefaultValuePtr(4u);
    }
    const int weight = At<int>(weighted, 0);

    const int amount =
        TruncateToInt(
            sound_curves::Gearbox().Sample(__builtin_bit_cast(unsigned, level))) *
        weight >> 15;

    int share = 0;
    if (PackedState() != nullptr) {
        share = (At<int>(PackedState(), 0x4) >> 16) & 0x7fff;
    }
    const int mixed = share * amount >> 15;

    EAXSound_SetCsisName(nullptr, NFS_AT(shiftDisengageEventName));
    void* const made = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x20u);
    if (made == nullptr) {
        secondDisengageVoice = nullptr;
        return;
    }

    gearbox_detail::ConstructNode(made, [&] {
        int span = 0;
        void* const source = PackedState();
        if (source != nullptr) {
            void* const holder = At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24);
        const int gate = *reinterpret_cast<const volatile int*>(
            static_cast<const unsigned char*>(holder) + 0x24);
            const unsigned first = *static_cast<const volatile RawWord*>(source);
            if (gate != 0) {
                span = static_cast<int>(first & 0xffffu);
            }
        }

        void* const carrier = base.car;
        void* const described = At<void*>(carrier, 0xd8);
        const float pitch = At<float>(carrier, 0x64);

        int* const block = &At<int>(made, 0x4);
        block[0] = 1;
        block[1] = Clamp(At<int>(described, 0x94), 0x64);
        block[2] = Clamp(TruncateToInt(pitch), 0x2710);
        block[3] = Clamp(mixed, 0x8013);
        block[4] = Clamp(span, 0x10000);
        block[5] = 0;
        block[6] = 0;

        if (::nfs::CodeAt<SubmitFn>(0x00831a8au)(NFS_LOCATION_ADDRESS(kOwner), block, made) < 0) {
            ::nfs::CodeAt<PokeFn>(0x0083198bu)(
                reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kOwner)), NFS_LOCATION_ADDRESS(kToken));
            ::nfs::CodeAt<SubmitFn>(0x00831a8au)(NFS_LOCATION_ADDRESS(kOwner), block, made);
        }

        });
    secondDisengageVoice = made;
}
}  // namespace nfs::audio

#endif
