#include "game/audio/state/vehicle_sound_registries.h"
#include "game/containers/policy_array.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/audio/vehicle/engine_audio_selection.h"
#include "game/audio/vehicle/wheel_surface_handle.h"

#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::attrib {
float PeakSampleAndCursor_66c3a0(void* source, float* cursor);
}
namespace nfs::audio {
void* NFS_THISCALL Register_4c0a90(void* self);

void NFS_THISCALL __attribute__((force_align_arg_pointer))
UnregisterVehicleSoundState(VehicleSoundState* state) {
    auto* const entries = &::nfs::audio::PlayerCarSoundRegistry();
    entries->RemoveValues(reinterpret_cast<unsigned>(state));
}

namespace {
using attrib::CollectionHandle;
template <class T> T& At(void* base, unsigned offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset); }
template <class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
constexpr unsigned kEngine = 0xf1f5fbc7u;
constexpr unsigned kTransmission = 0x07a7a3e5u;
constexpr unsigned kEngineAudio = 0x50eab0e6u;
constexpr unsigned kUnnamed = 0xb12ccb69u;
int ClampToFour(int value) { return value <= 0 ? 0 : (value > 4 ? 4 : value); }

struct VehicleLifetime {
    VehicleSoundState* state;
    attrib::Collection* source;
    int kind;
    void* registryKey;
    void* context;
    CollectionHandle bound;
    CollectionHandle engine;
    CollectionHandle gearbox;
    volatile unsigned completed;
};

void ReleaseMember(void* payload) {
    auto& lifetime = *static_cast<VehicleLifetime*>(payload);
    const unsigned member = lifetime.completed;
    lifetime.completed = member - 1;
    if (member == 10) lifetime.gearbox.Release();
    else if (member == 9) lifetime.engine.Release();
    else if (member == 8) lifetime.bound.Release();
    else if (member == 7) lifetime.state->audio.Release();
    else if (member == 6) lifetime.state->owner.Release();
    else if (member >= 2) lifetime.state->wheels[member - 2].Destroy();
    else UnregisterVehicleSoundState(lifetime.state);
}

void UnwindMembers(void* payload) {
    if (static_cast<VehicleLifetime*>(payload)->completed != 0) {
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindMembers, payload);
    }
}

void ConstructVehicle(void* payload) {
    auto& lifetime = *static_cast<VehicleLifetime*>(payload);
    auto* const carstate = lifetime.state;
    void* const self = carstate;
    attrib::Collection* const source = lifetime.source;
    const int kind = lifetime.kind;
    void* const third = lifetime.registryKey;
    void* const fourth = lifetime.context;
    Register_4c0a90(self);

    using RawWord = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile RawWord*>(&carstate->field_50) = 0;
    *reinterpret_cast<volatile RawWord*>(&carstate->field_54) = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_58 = 0;
    lifetime.completed = 1;
    static_cast<volatile VehicleSoundState*>(carstate)->field_60 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_80 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_a0 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_b0 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_b4 = 1;
    static_cast<volatile VehicleSoundState*>(carstate)->field_b8 = 0;

    for (unsigned index = 0; index != 4; ++index) {
        carstate->wheels[index].Initialize();
        lifetime.completed = index + 2;
    }
    // The iterator has returned; native arms the completed array at 4c9d78.
    lifetime.completed = 1;

    static_cast<volatile VehicleSoundState*>(carstate)->field_1cc = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1ce = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1d0 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1d4 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1d8 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1dc = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1e0 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1e4 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1e8 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1f0 = 1;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1ec = 0;
    lifetime.completed = 5;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1f4 = -1;
    static_cast<volatile VehicleSoundState*>(carstate)->field_1f8 = 0;

    CollectionHandle* const owner = &carstate->owner;
    CollectionHandle* const audio = &carstate->audio;
    handles::InitializeWithFallback(*owner, source, 0x50);
    lifetime.completed = 6;
    handles::InitializeWithFallback(*audio, nullptr, 0xa8);

    static_cast<volatile VehicleSoundState*>(carstate)->field_230 = third;
    static_cast<volatile VehicleSoundState*>(carstate)->field_228 = kind;
    static_cast<volatile VehicleSoundState*>(carstate)->field_22c = 1;
    static_cast<volatile VehicleSoundState*>(carstate)->field_22d = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_234 = fourth;
    static_cast<volatile VehicleSoundState*>(carstate)->field_238 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_23c = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_240 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_244 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_248 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_250 = -1;
    static_cast<volatile VehicleSoundState*>(carstate)->field_254 = 0;
    static_cast<volatile VehicleSoundState*>(carstate)->field_258 = 2;

    // Native 4c9e13 arms the audio credit after the loads, before FSTP.
    unsigned thirdWord;
    __asm__ volatile("flds %4\n\tflds %5\n\tmovl %6,%0\n\tfxch %%st(1)\n\tmovl $7,%3\n\tfstps %1\n\tfstps %2"
        : "=&r"(thirdWord), "=m"(carstate->field_70), "=m"(carstate->field_74), "=m"(lifetime.completed)
        : "m"(carstate->field_50), "m"(carstate->field_54), "m"(carstate->field_58) : "memory");
    static_cast<volatile VehicleSoundState*>(carstate)->field_78 = thirdWord;

    // Native identity stores leave no padding byte implicit.
    auto* const matrix = reinterpret_cast<volatile RawWord*>(carstate->pad_10);
    matrix[0] = 0x3f800000u;
    matrix[1] = 0u;
    matrix[2] = 0u;
    matrix[3] = 0u;
    matrix[4] = 0u;
    matrix[5] = 0x3f800000u;
    matrix[6] = 0u;
    matrix[7] = 0u;
    matrix[8] = 0u;
    matrix[9] = 0u;
    matrix[10] = 0x3f800000u;
    matrix[11] = 0u;
    matrix[12] = 0u;
    matrix[13] = 0u;
    matrix[14] = 0u;
    matrix[15] = 0x3f800000u;
    CollectionHandle& bound = lifetime.bound;
    handles::CopyWithFallback(bound, *owner, 0x50);
    lifetime.completed = 8;

    void* engine_ref = attrib::GetValuePtr(&bound, kEngine, 0);
    if (engine_ref == nullptr) {
        engine_ref = attrib::DefaultValuePtr(0xc);
    }
    CollectionHandle& engine = lifetime.engine;
    handles::InitializeReferenceWithFallback(engine, static_cast<attrib::CollectionRef*>(engine_ref), 0x60);
    lifetime.completed = 9;

    void* gearbox_ref = attrib::GetValuePtr(&bound, kTransmission, 0);
    if (gearbox_ref == nullptr) {
        gearbox_ref = attrib::DefaultValuePtr(0xc);
    }
    CollectionHandle& gearbox = lifetime.gearbox;
    handles::InitializeReferenceWithFallback(gearbox, static_cast<attrib::CollectionRef*>(gearbox_ref), 0x84);
    lifetime.completed = 10;

    static_cast<volatile VehicleSoundState*>(carstate)->field_1fc = static_cast<int>(attrib::ArrayGetCount(reinterpret_cast<const attrib::Array*>(gearbox.base)) - 1u);

    if (static_cast<volatile VehicleSoundState*>(carstate)->field_228 == 0) {
        void* wanted = attrib::GetValuePtr(owner, kUnnamed, 0);
        if (wanted == nullptr) {
            wanted = attrib::DefaultValuePtr(4);
        }
        const int asked = At<int>(wanted, 0x00);
        void* const base = reinterpret_cast<void*>(owner->base);
        const int room = ClampToFour(static_cast<int>(4u - At<unsigned>(base, 0x28)));
        Global<int>(NFS_AT(bss_00913C48)) = ClampToFour(ClampToFour(asked) + room);
    }

    const unsigned key = EngineAudioSelection::Select(carstate, Global<int>(NFS_AT(bss_00913C48)));
    audio->SetCollection(attrib::FindCollectionOrDefault(kEngineAudio, key));

    float cursor;
    static_cast<volatile VehicleSoundState*>(carstate)->field_0 =
        attrib::PeakSampleAndCursor_66c3a0(&engine, &cursor);

    void* const engine_base = reinterpret_cast<void*>(engine.base);
    static_cast<volatile VehicleSoundState*>(carstate)->field_4 = *reinterpret_cast<const volatile RawWord*>(static_cast<const unsigned char*>(engine_base) + 0x54);
    static_cast<volatile VehicleSoundState*>(carstate)->field_8 = *reinterpret_cast<const volatile RawWord*>(static_cast<const unsigned char*>(engine_base) + 0x5c);
    static_cast<volatile VehicleSoundState*>(carstate)->field_c = *reinterpret_cast<const volatile RawWord*>(static_cast<const unsigned char*>(engine_base) + 0x58);

    const int mode = static_cast<volatile VehicleSoundState*>(carstate)->field_228;
    if (mode == 3 || (mode > 4 && mode <= 6)) {
        static_cast<volatile VehicleSoundState*>(carstate)->field_22d = 1;
    }

    lifetime.completed = 9;
    gearbox.Release();
    lifetime.completed = 8;
    engine.Release();
    lifetime.completed = 7;
    bound.Release();
    // All permanent member credits now belong to the initialized object.
    lifetime.completed = 0;
}

void DestroyVehicle(void* payload) {
    auto& lifetime = *static_cast<VehicleLifetime*>(payload);
    while (lifetime.completed > 1) {
        // The outer cleanup owns every remaining member if this call throws.
        ReleaseMember(payload);
    }
    // Native 4ca06c retains its base scope across the ordinary base call.
    UnregisterVehicleSoundState(lifetime.state);
    lifetime.completed = 0;
}
}  // namespace

VehicleSoundState* VehicleSoundState::Initialize(attrib::Collection* source, int kind, void* registryKey, void* context) {
    VehicleLifetime lifetime;
    lifetime.state = this;
    lifetime.source = source;
    lifetime.kind = kind;
    lifetime.registryKey = registryKey;
    lifetime.context = context;
    lifetime.completed = 0;
    platform::RunWithRuntimeCleanup(ConstructVehicle, UnwindMembers, &lifetime);
    return this;
}

void VehicleSoundState::Destroy() {
    VehicleLifetime lifetime;
    lifetime.state = this;
    lifetime.completed = 7;
    platform::RunWithRuntimeCleanup(DestroyVehicle, UnwindMembers, &lifetime);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004c6ea0, nfs::audio::UnregisterVehicleSoundState);
NFS_DIAGNOSTIC_CODE(0x004c6ea0, nfs::audio::UnregisterVehicleSoundState);
NFS_BIND_CODE(0x004c9670, nfs::audio::UnregisterVehicleSoundState);
NFS_DIAGNOSTIC_CODE(0x004c9670, nfs::audio::UnregisterVehicleSoundState);
