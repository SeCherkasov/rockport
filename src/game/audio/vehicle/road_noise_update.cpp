#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/voices/stitch_loop.h"
#include "game/audio/vehicle/road_noise_voice.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/attrib/instances/default_value.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/vehicle/road_noise_sound.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::audio {
unsigned char g_EAXIsPaused();
void NFS_THISCALL cStichWrapper_Update(void*, const void*);
int NFS_THISCALL Guarded_831782(void* self);

int RegisterUnderMutex(void* fn);

}  // namespace nfs::audio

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

int ClampLevel(int value, int top) {
    if (value < 0) {
        return 0;
    }
    return value > top ? top : value;
}

}  // namespace

using SubmitParameters = void NFS_THISCALL(void* bank, void* entry);
using ReadVoiceCount = void NFS_THISCALL(void* bank, int* out);

using DeleteStitch = void NFS_THISCALL(void* stitch, int flags);

namespace {

unsigned* AttributeWord(void* handle, unsigned key) {
    unsigned* found = static_cast<unsigned*>(
        static_cast<attrib::CollectionHandle*>(handle)->ValuePointer(key, 0));
    if (found == nullptr) {
        found = static_cast<unsigned*>(attrib::DefaultValuePtr(4));
    }
    return found;
}

void* CarState(void* self) {
    auto* const source = static_cast<EaxCar*>(
        static_cast<volatile RoadNoiseSound*>(self)->base.owner);
    return static_cast<volatile EaxCar*>(source)->record;
}

struct TerrainPair {
    void* sound;
    int wheel;
    bool compareKinds;
    attrib::CollectionHandle current;
    attrib::CollectionHandle previous;
    volatile unsigned completed;
    bool changed;
};
void ReleaseCurrentTerrain(void* payload) {
    auto& work = *static_cast<TerrainPair*>(payload);
    if (work.completed == 1) {
        work.completed = 0;
        work.current.Release();
    }
}
void ReleasePreviousTerrain(void* payload) {
    auto& work = *static_cast<TerrainPair*>(payload);
    work.previous.Release();
}
void ReleaseTerrainPair(void* payload) {
    auto& work = *static_cast<TerrainPair*>(payload);
    if (work.completed == 2) {
        work.completed = 1;
        platform::RunWithRuntimeCleanup(
            ReleasePreviousTerrain, ReleaseCurrentTerrain, &work);
    } else {
        ReleaseCurrentTerrain(&work);
    }
}
void ReadTerrainPair(void* payload) {
    auto& work = *static_cast<TerrainPair*>(payload);
    auto* current = static_cast<VehicleSoundState*>(CarState(work.sound))
        ->BindWheelTerrain(&work.current, work.wheel);
    work.completed = 1;
    auto* previous = static_cast<VehicleSoundState*>(CarState(work.sound))
        ->BindPreviousWheelTerrain(&work.previous, work.wheel);
    work.completed = 2;
    if (work.compareKinds) {
        const unsigned* kind = AttributeWord(current, 0x2907c135u);
        const unsigned* oldKind = AttributeWord(previous, 0x2907c135u);
        work.changed = *kind != *oldKind;
    } else {
        const unsigned oldKey = previous->Key();
        work.changed = current->Key() != oldKey;
    }
    ReleaseTerrainPair(&work);
}
bool TerrainChanged(void* sound, int wheel) {
    TerrainPair pair{sound, wheel, false, {}, {}, 0, false};
    platform::RunWithRuntimeCleanup(ReadTerrainPair, ReleaseTerrainPair, &pair);
    if (!pair.changed) {
        return false;
    }
    pair.compareKinds = true;
    platform::RunWithRuntimeCleanup(ReadTerrainPair, ReleaseTerrainPair, &pair);
    return pair.changed;
}
struct TerrainSound {
    void* sound;
    int wheel;
    bool previous;
    attrib::CollectionHandle handle;
    volatile bool completed;
    int value;
};
void ReleaseTerrainSound(void* payload) {
    auto& work = *static_cast<TerrainSound*>(payload);
    if (work.completed) {
        work.completed = false;
        work.handle.Release();
    }
}
void ReadTerrainSound(void* payload) {
    auto& work = *static_cast<TerrainSound*>(payload);
    auto* state = static_cast<VehicleSoundState*>(CarState(work.sound));
    auto* handle = work.previous
        ? state->BindPreviousWheelTerrain(&work.handle, work.wheel)
        : state->BindWheelTerrain(&work.handle, work.wheel);
    work.completed = true;
    work.value = static_cast<int>(*AttributeWord(
        handle, work.previous ? 0xcdf83544u : 0xb4c1b2cfu));
    ReleaseTerrainSound(&work);
}
int TransitionKind(void* sound, int wheel, bool previous) {
    TerrainSound work{sound, wheel, previous, {}, false, 0};
    platform::RunWithRuntimeCleanup(ReadTerrainSound, ReleaseTerrainSound, &work);
    return work.value;
}

bool HasSkidTransition(const unsigned char* state, unsigned first, unsigned second,
                 unsigned char kind) {
    if (state[first] == kind && state[first + 1] != kind) {
        return true;
    }
    return state[second] == kind && state[second + 1] != kind;
}

int PackedLevel(const int* table, int index, int mask) {
    return (table[index >> 1] >> ((index & 1) << 4)) & mask;
}

int PackedPitch(const int* table, int side) {
    if (table == nullptr) {
        return 0;
    }
    // 4f3c6c reads the packed word even when the later pan gate is disabled.
    const int word = static_cast<const volatile int*>(table)[side >> 1];
    if (At<int>(At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24), 0x24) == 0) {
        return 0;
    }
    return (word >> ((side & 1) << 4)) & 0xffff;
}

}  // namespace

void RoadNoiseSound::Update() {
    void* const self = this;
    auto& sound = *static_cast<volatile RoadNoiseSound*>(this);
    At<int>(sound.base.output, 0x0) = 0;
    for (int side = 0; side < 2; ++side) {
        // 0x004F3636..0x004F3683: the side's two terrain handles.
        auto* const car = sound.wheels;
        auto* const terrain = &car->surfaces[side];
        auto* const last = &car->surfaces[side + 2];
        bool enabled = true;
        int level = 0;
        int rate = 0;
        bool skidOne = false;
        bool skidTwo = false;
        int changedWheel = -1;
        if (side == 0) {
            // 0x004F3689..0x004F384D: front wheels 0 and 3.
            enabled = car->endPairActive != 0;
            level = sound.endLevel;
            rate = sound.endRate;
            const unsigned char* const state =
                static_cast<const unsigned char*>(CarState(self));
            skidOne = HasSkidTransition(state, 0xfc, 0x1c8, 1);
            skidTwo = HasSkidTransition(state, 0xfc, 0x1c8, 2);
            for (int wheel = 0; wheel <= 3; wheel += 3) {
                if (TerrainChanged(self, wheel)) {
                    changedWheel = wheel;
                }
            }
        } else if (side == 1) {
            // 0x004F385B..0x004F3A17: wheels 1 and 2.
            enabled = car->middlePairActive != 0;
            level = sound.middleLevel;
            rate = sound.middleRate;
            const unsigned char* const state =
                static_cast<const unsigned char*>(CarState(self));
            skidOne = HasSkidTransition(state, 0x140, 0x184, 1);
            skidTwo = HasSkidTransition(state, 0x140, 0x184, 2);
            for (int wheel = 1; wheel <= 2; ++wheel) {
                if (TerrainChanged(self, wheel)) {
                    changedWheel = wheel;
                }
            }
        }

        // 0x004F3A1D..0x004F3ACC: a new surface under the side. The same
        // sound as before ends the whole update.
        const unsigned lastCollection =
            static_cast<attrib::CollectionHandle*>(last)->Key();
        if (lastCollection !=
            static_cast<attrib::CollectionHandle*>(terrain)->Key()) {
            if (sound.surfaceKinds[side] ==
                *AttributeWord(terrain, 0x2907c135u)) {
                return;
            }
            sound.surfaceKinds[side] =
                *AttributeWord(terrain, 0x2907c135u);
            At<int>(sound.base.output, 0x0) = 0x7fff;
            const int kind = static_cast<int>(sound.surfaceKinds[side]);
            if (kind != -1) {
                PlaySurface(kind, side);
            } else {
                void* const voice = sound.surfaceVoices[side];
                if (voice != nullptr) {
                    void* const head = road_noise_detail::VoiceAt(voice).handle;
                    if (head != nullptr) {
                        Guarded_831782(head);
                    }
                    RegisterUnderMutex(voice);
                }
                sound.surfaceVoices[side] = nullptr;
            }
        }

        // 0x004F3AD0..0x004F3BB2: the transition between the two terrains.
        if (enabled && changedWheel != -1) {
            const int into = TransitionKind(self, changedWheel, false);
            const int outOf = TransitionKind(self, changedWheel, true);
            if (outOf != 4 && into != 4) {
                if (into != -1) {
                    PlayTransition(into, side);
                } else if (outOf != -1) {
                    PlayTransition(outOf, side);
                }
            }
        }

        // 0x004F3BB2..0x004F3BD6: the two skid transitions.
        if (skidOne) {
            PlayTransition(2, side);
        }
        if (skidTwo) {
            PlayTransition(3, side);
        }

        // 0x004F3BD6..0x004F3C1B: the volume from the sound's level.
        const int index = LevelIndex(static_cast<int>(sound.surfaceKinds[side]));
        int volume;
        {
            const int* const table = reinterpret_cast<int*>(sound.base.unk_10);
            const int word =
                table != nullptr ? PackedLevel(table, index, 0x7fff) : 0;
            volume = (word * level) >> 15;
        }
        if (!enabled) {
            volume = 0;
        }

        // 0x004F3C1B..0x004F3D1E: the main voice at +0x40.
        if (void* voice = sound.surfaceVoices[side]; voice != nullptr) {
            road_noise_detail::VoiceAt(voice).level = ClampLevel(volume, 0x7fff);
            road_noise_detail::VoiceAt(sound.surfaceVoices[side]).pitch =
                ClampLevel(rate, 0x1fff);
            road_noise_detail::VoiceAt(sound.surfaceVoices[side]).pan =
                ClampLevel(PackedPitch(reinterpret_cast<int*>(sound.base.unk_10), side), 0xffff);
            {
                const int* const table = reinterpret_cast<int*>(sound.base.unk_10);
                const int word =
                    table != nullptr ? (table[7] >> 16) & 0x7fff : 0;
                road_noise_detail::VoiceAt(sound.surfaceVoices[side]).trailing =
                    ClampLevel(word, 0x7fff);
            }
            if (static_cast<attrib::CollectionHandle*>(terrain)->Key() ==
                    0xd929e923u ||
                static_cast<attrib::CollectionHandle*>(terrain)->Key() ==
                    0xc1c577d6u) {
                void* const again = sound.surfaceVoices[side];
                if (again != nullptr) {
                    road_noise_detail::VoiceAt(again).unk_18 = 1;
                }
            }
            unsigned char* const block =
                static_cast<unsigned char*>(sound.surfaceVoices[side]);
            void* const bank = road_noise_detail::VoiceAt(block).handle;
            if (bank != nullptr) {
                ::nfs::CodeAt<SubmitParameters>(0x0083179cu)(bank, block + 0x4);
            }
        }

        // 0x004F3D1E..0x004F3D9D: the stitched loop at +0x48.
        if (void* loop = sound.surfaceLoops[side]; loop != nullptr) {
            const int* const table = reinterpret_cast<int*>(sound.base.unk_10);
            const int blend =
                table != nullptr ? (table[7] >> 16) & 0x7fff : 0;
            const int pitch = PackedPitch(table, side);
            int parameters[6];
            parameters[0] = 0;
            parameters[1] = volume;
            parameters[2] = 0;
            parameters[3] = pitch;
            parameters[4] = 0;
            parameters[5] = blend;
            cStitchLoop_Update(
                loop, parameters,
                __builtin_bit_cast(float, Global<unsigned>(NFS_AT(bss_009142D8))));
        }

        // 0x004F3D9D..0x004F3E6E: the voice at +0x38, at its own share.
        if (void* voice = sound.textureVoices[side]; voice != nullptr) {
            const int share = (Global<int>(NFS_AT(data_008EE66C)) * level) >> 15;
            const int* const table = reinterpret_cast<int*>(sound.base.unk_10);
            const int word =
                table != nullptr ? (table[1] >> 16) & 0x7fff : 0;
            road_noise_detail::VoiceAt(voice).level = ClampLevel((word * share) >> 15, 0x7fff);
            road_noise_detail::VoiceAt(sound.textureVoices[side]).pitch =
                ClampLevel(rate, 0x1fff);
            road_noise_detail::VoiceAt(sound.textureVoices[side]).pan =
                ClampLevel(PackedPitch(reinterpret_cast<int*>(sound.base.unk_10), side), 0xffff);
            unsigned char* const block =
                static_cast<unsigned char*>(sound.textureVoices[side]);
            void* const bank = road_noise_detail::VoiceAt(block).handle;
            if (bank != nullptr) {
                ::nfs::CodeAt<SubmitParameters>(0x0083179cu)(bank, block + 0x4);
            }
        }

        // 0x004F3E6E..0x004F3EC1: the voice at +0x50 silenced while paused.
        if (void* voice = sound.transitionVoices[side]; voice != nullptr) {
            void* const bank = road_noise_detail::VoiceAt(voice).handle;
            int count = 0;
            if (bank != nullptr) {
                MessageBankNodeLists::ReadReferenceCount(bank, &count);
                if (count > 1 && (g_EAXIsPaused() != 0)) {
                    road_noise_detail::VoiceAt(sound.transitionVoices[side]).level = 0;
                    road_noise_detail::VoiceAt(sound.transitionVoices[side]).pitch = 0x1000;
                    unsigned char* const block =
                        static_cast<unsigned char*>(sound.transitionVoices[side]);
                    void* const head = road_noise_detail::VoiceAt(block).handle;
                    if (head != nullptr) {
                        ::nfs::CodeAt<SubmitParameters>(0x0083179cu)(head, block + 0x4);
                    }
                }
            }
        }

        // 0x004F3EC1..0x004F3F6D: the stitch at +0x58, dropped once done.
        if (void* stitch = sound.transitionStitches[side];
            stitch != nullptr) {
            if (At<unsigned char>(stitch, 0x20) == 0) {
                Slot<DeleteStitch>(stitch, 0x0)(stitch, 1);
                sound.transitionStitches[side] = nullptr;
            } else {
                const int* const table = reinterpret_cast<int*>(sound.base.unk_10);
                const int blend =
                    table != nullptr ? (table[7] >> 16) & 0x7fff : 0;
                const int pitch = PackedPitch(table, side);
                const int gain = table != nullptr ? table[2] & 0x7fff : 0;
                int parameters[6];
                parameters[0] = 0;
                parameters[1] = gain;
                parameters[2] = 0;
                parameters[3] = pitch;
                parameters[4] = 0;
                parameters[5] = blend;
                cStichWrapper_Update(stitch, parameters);
            }
        }
    }
}

}  // namespace nfs::audio
