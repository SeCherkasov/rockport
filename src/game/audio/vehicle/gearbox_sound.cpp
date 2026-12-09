#if defined(__x86_64__)
#include "game/audio/vehicle/gearbox_sound.h"
namespace nfs::audio {
void GearboxSound::PlayShift() { PlayGearboxShift(*this); }
void GearboxSound::PlayAttributeShift() { PlayGearboxAttributeShift(*this); }
void GearboxSound::PlayWhine() { PlayGearboxWhine(*this); }
void GearboxSound::PlayBrakeMash() { PlayGearboxBrake(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/gearbox_sound_construction.h"
#include "game/audio/vehicle/gearbox_sound.h"
#include "game/attrib/instances/default_value.h"
#include "game/audio/curves/sound_curves.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int NFS_THISCALL Guarded_83179c(void*, void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
int RegisterUnderMutex(void*);
unsigned NFS_THISCALL EAXSound_SetCsisName(void*, unsigned);
}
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

void LockedApply(void* object, void* input) {
    Guarded_83179c(object, input);
}

void SetAllocLabel(unsigned label) {
    EAXSound_SetCsisName(nullptr, label);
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

__attribute__((always_inline)) inline int GatedLowHalf(const GearboxSound& sound) {
    void* const packed = sound.PackedState();
    if (packed == nullptr) {
        return 0;
    }
    void* const owner = At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24);
    const int gate = *reinterpret_cast<const volatile int*>(
        static_cast<const unsigned char*>(owner) + 0x24);
    using RawWord __attribute__((may_alias)) = unsigned;
    // Native reads the packed word before branching on the captured gate.
    const unsigned word = *static_cast<const volatile RawWord*>(packed);
    return gate == 0 ? 0 : static_cast<int>(word & 0xffffu);
}

__attribute__((always_inline)) inline bool InGear(int mode) {
    return mode == 1 || mode == 2 || mode == 3;
}

}  // namespace

void GearboxSound::PlayShift() {

    ShiftSoundController* const record = shifting;
    void* const owner = At<void*>(settings, 0x08);
    const int scale = InGear(record->state)
                          ? At<int>(owner, 0x38)
                          : At<int>(owner, 0x48);

    const int reading =
        math::IntegerConversion::ToInt32(At<float>(base.car, 0x64));
    const long double wide =
        (static_cast<long double>(reading) - Constant(NFS_AT(rdata_00897D90))) *
        Constant(NFS_AT(rdata_00899128));
    volatile float slot = static_cast<float>(wide);
    const float narrow = slot;

    long double shaped;
    if (wide > Constant(NFS_AT(sharedFloatZero))) {
        shaped = (Constant(NFS_AT(sharedUnitAndBaseInterface)) < narrow)
                     ? static_cast<long double>(Constant(NFS_AT(sharedUnitAndBaseInterface)))
                     : static_cast<long double>(narrow);
    } else {
        shaped = Constant(NFS_AT(sharedFloatZero));
    }

    const int index = math::IntegerConversion::ToInt32(
        (shaped * Constant(NFS_AT(sharedFloat0p9)) + Constant(NFS_AT(rdata_00897DB8))) *
            Constant(NFS_AT(rdata_008970A8)) +
        Constant(NFS_AT(rdata_008970AC)));
    const int gain = gainCurveStorage.ShapeWord(index).value_or(0);

    const int shifted = (gain * scale) >> 15;

    int voice = 0;
    {
        void* const packed = PackedState();
        if (packed != nullptr) {
            voice = InGear(record->state)
                        ? ((At<int>(packed, 0x00) >> 16) & 0x7fff)
                        : (At<int>(packed, 0x04) & 0x7fff);
        }
    }
    const int level = (voice * shifted) >> 15;

    {
        void* const held = shiftVoice;
        if (held != nullptr) {
            if (At<void*>(held, 0x00) != nullptr) {
                LockedDestroy(At<void*>(held, 0x00));
            }
            LockedFree(held);
            shiftVoice = nullptr;
        }
    }

    const int gear = InGear(shifting->state) ? 1 : 0;
    const int silent = At<int>(base.car, 0xc4) == 0 ? 1 : 0;

    SetAllocLabel(NFS_AT(rdata_00899118));
    void* const node = LockedAlloc(0x1c);
    if (node == nullptr) {
        shiftVoice = nullptr;
        return;
    }

    gearbox_detail::ConstructNode(node, [&] {
        const int gated = GatedLowHalf(*this);

        At<int>(node, 0x04) = Clamp(gear, 0, 2);
        At<int>(node, 0x08) = Clamp(level, 0, 0x7fff);
        At<int>(node, 0x0c) = 0x1000;
        At<int>(node, 0x10) = Clamp(gated, 0, 0xffff);
        At<int>(node, 0x14) = 0;
        At<int>(node, 0x18) = Clamp(silent, 0, 1);

        void* const list = reinterpret_cast<void*>(NFS_AT(bss_00914874));
        if (LockedBuild(list, Field(node, 0x04), node) < 0) {
            LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F02E8)));
            LockedBuild(list, Field(node, 0x04), node);
        }
        });
    shiftVoice = node;
}

void GearboxSound::PlayAttributeShift() {

    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }

    using RawWord __attribute__((may_alias)) = unsigned;
    // Native 4ec892 transports this word unchanged across attribute callbacks.
    const unsigned reading = *reinterpret_cast<const volatile RawWord*>(&shifting->initialRpm);

    const int* value = static_cast<const int*>(attributes->ValuePointer(0x34beca33u, 0));
    if (value == nullptr) {
        value = static_cast<const int*>(attrib::DefaultValuePtr(4));
    }
    const int weight = *value;

    const int shaped = (math::IntegerConversion::ToInt32(
        sound_curves::Gearbox().Sample(reading)) * weight) >> 15;

    int voice = 0;
    {
        void* const packed = PackedState();
        if (packed != nullptr) {
            voice = (At<int>(packed, 0x08) >> 16) & 0x7fff;
        }
    }
    const int level = (voice * shaped) >> 15;

    void* const node = LockedAlloc(0x20);
    if (node == nullptr) {
        attributeVoice = nullptr;
        return;
    }

    gearbox_detail::ConstructNode(node, [&] {
        const int gated = GatedLowHalf(*this);

        void* const engine = base.car;
        const float speed = At<float>(engine, 0x64);
        const int volume = At<int>(At<void*>(engine, 0xd8), 0x94);

        At<int>(node, 0x04) = 1;
        At<int>(node, 0x08) = Clamp(volume, 0, 0x64);
        At<int>(node, 0x0c) = Clamp(math::IntegerConversion::ToInt32(speed), 0, 0x2710);
        At<int>(node, 0x10) = Clamp(level, 0, 0x8013);
        At<int>(node, 0x14) = Clamp(gated, 0, 0x10000);
        At<int>(node, 0x18) = 0;
        At<int>(node, 0x1c) = 0;

        void* const list = reinterpret_cast<void*>(NFS_AT(bss_009147EC));
        if (LockedBuild(list, Field(node, 0x04), node) < 0) {
            LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0250)));
            LockedBuild(list, Field(node, 0x04), node);
        }
        });
    attributeVoice = node;
}

void GearboxSound::PlayWhine() {

    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return;
    }

    if (whineVoice == nullptr) {
        SetAllocLabel(NFS_AT(rdata_008990E0));
        void* const fresh = LockedAlloc(0x28);
        if (fresh != nullptr) {
            gearbox_detail::ConstructNode(fresh, [&] {
                At<int>(fresh, 0x04) = 0;
                At<int>(fresh, 0x08) = 0;
                At<int>(fresh, 0x0c) = 0;
                At<int>(fresh, 0x10) = 0;
                At<int>(fresh, 0x14) = 0;
                At<int>(fresh, 0x18) = 0;
                At<int>(fresh, 0x1c) = 0x61a8;
                At<int>(fresh, 0x20) = 0;
                At<int>(fresh, 0x24) = 0x7fff;

                void* const list = reinterpret_cast<void*>(NFS_AT(bss_0091488C));
                if (LockedBuild(list, Field(fresh, 0x04), fresh) < 0) {
                    LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0258)));
                    LockedBuild(list, Field(fresh, 0x04), fresh);
                }
            });
        }
        whineVoice = fresh;

        if (fresh != nullptr && At<void*>(fresh, 0x00) != nullptr) {
            unsigned reading = 0;
            LockedRead(At<void*>(fresh, 0x00), &reading);
        }
    }

    void* const node = whineVoice;
    if (node == nullptr) {
        return;
    }

    int count = 0;
    {
        void* const packed = PackedState();
        if (packed != nullptr) {
            count = At<int>(packed, 0x10) & 0x7fff;
        }
    }

    void* const engine = base.car;
    void* const curve = At<void*>(engine, 0x34);
    const float span = At<float>(curve, 0x04);
    long double ratio;
    if (span > Constant(NFS_AT(sharedFloatZero))) {
        ratio = static_cast<long double>(At<float>(engine, 0x64)) / span;
    } else {
        ratio = Constant(NFS_AT(sharedFloatZero));
    }
    At<int>(node, 0x0c) =
        Clamp(math::IntegerConversion::ToInt32(ratio * count), 0, 0x8013);

    At<int>(node, 0x10) = Clamp(GatedLowHalf(*this), 0, 0x10000);

    At<int>(node, 0x08) =
        Clamp(math::IntegerConversion::ToInt32(At<float>(base.car, 0x64)), 0,
              0x2710);

    if (At<void*>(node, 0x00) != nullptr) {
        LockedApply(At<void*>(node, 0x00), Field(node, 0x04));
    }
}

void GearboxSound::PlayBrakeMash() {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0 ||
        static_cast<volatile GearboxSound*>(this)->brakeVoice != nullptr) {
        return;
    }

    void* const packed = PackedState();
    const int strength = packed != nullptr ? At<int>(packed, 0x14) & 0x7fff : 0;
    const int quiet = At<int>(base.car, 0xc4) == 0 ? 1 : 0;
    SetAllocLabel(NFS_AT(rdata_00899128, 4));
    void* const node = LockedAlloc(0x1c);
    if (node != nullptr) {
        gearbox_detail::ConstructNode(node, [&] {
            const int gated = GatedLowHalf(*this);
            auto* const parameters = reinterpret_cast<volatile int*>(
                static_cast<unsigned char*>(node) + 4);
            parameters[0] = 2;
            parameters[1] = Clamp(strength, 0, 0x7fff);
            parameters[2] = 0x1000;
            parameters[3] = Clamp(gated, 0, 0xffff);
            parameters[4] = 0;
            parameters[5] = Clamp(quiet, 0, 1);

            void* const list = reinterpret_cast<void*>(NFS_AT(bss_00914874));
            if (LockedBuild(list, Field(node, 4), node) < 0) {
                LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F02E8)));
                LockedBuild(list, Field(node, 4), node);
            }
        });
    }
    static_cast<volatile GearboxSound*>(this)->brakeVoice = node;

    if (node != nullptr) {
        void* const handle = At<void*>(node, 0);
        if (handle != nullptr) {
            unsigned held = 0;
            LockedRead(handle, &held);
        }
    }
}

}  // namespace nfs::audio

#endif
