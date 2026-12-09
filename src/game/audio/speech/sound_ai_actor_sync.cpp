#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/memory/legacy/memory.h"
// 0x00720DC0 -- the speech AI walks the pursuit actors once a tick: the
// nearest distance of the first actor list against the tuning at +0x184, then
// every actor of the second list tallied (counts at +0x1F8, +0x148, +0x1F0,
// the nearest distance at +0x13C) and its voice at +0x58 kept in step, and
// actors without a voice collected and enlisted afterwards. Callers:
// 0x00721560. zSpeech.obj in the reference map.
//
// Original SEH frame (0x008804D8) only unwinds the local vector at esp+0x64; its
// release is written out where the original makes it.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL AttachVoice_70da60(void* self, void* actor);
void NFS_THISCALL Remove_7159d0(void* self, unsigned key);
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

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

inline float RoundToFloat(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline long double Widen(float value) {
    return static_cast<long double>(value);
}

// Slots; arity from the caller's side (a push before each is gone after it).
using RealFn = long double NFS_THISCALL(void* self);
using PointerFn = void* NFS_THISCALL(void* self);
using ByteFn = unsigned char NFS_THISCALL(void* self);
using WordFn = unsigned NFS_THISCALL(void* self);
using PlainFn = void NFS_THISCALL(void* self);
using TakeFn = void NFS_THISCALL(void* self, unsigned value);
using AskFn = void* NFS_THISCALL(void* self, unsigned value);

// 0x007125F0 -- thiscall, one word, `ret 4`.
using ReserveFn = void NFS_THISCALL(void* vector, unsigned count);
// 0x005D0370 -- thiscall, three words, `ret 0xC`.
// 0x005D59F0 -- thiscall, one word, `ret 4`.
using FindFn = void* NFS_THISCALL(void* list, unsigned key);
// 0x007153B0 -- thiscall, two words, `ret 8`.
// 0x00704E00 -- thiscall, no words, bare `ret`.
using RoadblockFn = void* NFS_THISCALL(void* self);
// 0x0040FE20 -- cdecl, two words, bare `ret`.
using NormaliseFn = float* (const float* source, float* destination);

// 0x004CCA50 -- thiscall, one word, `ret 4`.
using VoiceFn = void* NFS_THISCALL(void* map, unsigned key);
// 0x007159D0 -- thiscall, one word, `ret 4`.
using RemoveFn = void NFS_THISCALL(void* self, unsigned key);
// 0x007138C0 -- thiscall, one word, `ret 4`.
using AppendFn = void NFS_THISCALL(void* vector, void* const* item);
// 0x0070DA60 -- thiscall, one word, `ret 4`.
using AttachFn = void NFS_THISCALL(void* self, void* actor);
// 0x005D51F0 -- cdecl, three words, bare `ret`.
using SearchFn = void* (const void* first, const void* last, unsigned key);

}  // namespace

// 0x00720DC0: void thiscall0, RET0. The raw collection retains the old
// explicit normal-path releases. Original SEH 0x008804D8/vector cleanup
// remains an inherited boundary; these stages add no RAII/throw cleanup.
void NFS_THISCALL SoundAI::SynchronizeActors(SoundAI* self) {
    unsigned char vector[16];
    PrepareActorCollection(vector);
    self->UpdateNearestActorState(vector);
    self->SynchronizeActorVoices(vector);
    void** first = self->EnlistCollectedActors(vector);
    self->RemoveFirstStaleActorVoice();
    self->FinalizeActorCollection(vector, first);
}

void SoundAI::PrepareActorCollection(unsigned char* vector) {
    At<void**>(vector, 0x4) = nullptr;
    At<void**>(vector, 0x8) = nullptr;
    At<void**>(vector, 0xc) = nullptr;
    ::nfs::CodeAt<ReserveFn>(0x007125f0u)(vector, 0x1e);
    if (At<void**>(vector, 0x4) != nullptr) {
        void** const first = At<void**>(vector, 0x4);
        const unsigned size = static_cast<unsigned>(
                                  (reinterpret_cast<int>(
                                       At<void**>(vector, 0xc)) -
                                   reinterpret_cast<int>(first)) >>
                                  2)
                              << 2;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, first, size, nullptr);
    }
}

void SoundAI::UpdateNearestActorState(unsigned char* vector) {
    At<unsigned char>(this, 0x15d) = Global<unsigned char>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(3u)));
    void** cursor = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(3u)));
    At<void**>(vector, 0x4) = nullptr;
    At<void**>(vector, 0x8) = nullptr;
    At<void**>(vector, 0xc) = nullptr;

    // 0x00720E48..0x00720E92: the nearest of the first list.
    float nearest = 65535.0f;
    while (cursor != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(3u))) +
                         Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(3u)))) {
        void* const actor = *cursor;
        void* const found = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(actor, 0x4), CodeAddress(0x00404ff0u));
        if (found != nullptr) {
            const long double reach =
                Slot<RealFn>(found, 0x18)(found);
            if (reach < Widen(nearest)) {
                nearest = RoundToFloat(reach);
            }
        }
        ++cursor;
    }

    // 0x00720E94..0x00720ED6: `test ah,0x41; jp` -- set when the nearest is
    // within the tuning's reach (ordered), else a flag already set wakes a
    // cop first.
    if (Widen(nearest) <=
        Widen(At<float>(field_184, 0x44))) {
        At<unsigned>(this, 0x54) |= 0x800u;
    } else {
        if ((At<unsigned>(this, 0x54) & 0x800u) != 0) {
            void* const cop =
                ::nfs::audio::PursuitSpeechFlow::SelectActive(this, 0, 0);
            if (cop != nullptr) {
                Slot<PlainFn>(cop, 0x13c)(cop);
            }
        }
        At<unsigned>(this, 0x54) &= ~0x800u;
    }
}

void SoundAI::SynchronizeActorVoices(unsigned char* vector) {
    // 0x00720ED9..0x0072140C: the second list.
    unsigned char heard = 0;     // original esp+0x13
    unsigned char near = 0;      // original esp+0x14
    unsigned char spoken = 0;    // original esp+0x15
    unsigned char ahead = 0;     // original esp+0x16
    float closest = 65535.0f;    // original esp+0x24
    void** walk = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
    while (walk != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) +
                       Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)))) {
        void* const actor = *walk;
        void* const pushed = actor;  // original esp+0x30
        void* const listener = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(actor, 0x4), CodeAddress(0x00404ff0u));
        void* const owner = Slot<PointerFn>(actor, 0x4)(actor);
        const unsigned handle = Slot<WordFn>(owner, 0x34)(owner);
        unsigned char facing = 0;     // original BL
        unsigned char close = 0;      // original esp+0x2c
        unsigned char forward = 0;    // original esp+0x18
        unsigned char blocking = 0;   // original esp+0x17

        void* const roadblock =
            ::nfs::Named<RoadblockFn>(&::nfs::audio::GetRoadblock_704e00)(this);
        if (roadblock != nullptr &&
            Slot<AskFn>(roadblock, 0x58)(roadblock, handle) == actor) {
            blocking = 1;
        }

        if (Slot<WordFn>(actor, 0x58)(actor) != 2) {
            ++walk;
            continue;
        }

        void* gauge = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(actor, 0x4), CodeAddress(0x004038e0u));  // original esp+0x1c

        const unsigned* const kind =
            static_cast<const unsigned*>(
                Slot<PointerFn>(actor, 0x44)(actor));
        if (*kind == NFS_OBJ(carVehicleKindHash)) {
            // 0x00720FA2..0x00720FFE.
            if (listener != nullptr &&
                Slot<ByteFn>(listener, 0x4)(listener) != 0) {
                ++heard;
                facing = 1;
            }
            if (Slot<ByteFn>(actor, 0x88)(actor) != 0 &&
                gauge != nullptr) {
                const long double level =
                    Slot<RealFn>(gauge, 0x74)(gauge);
                // `test ah,0x5; jnp` -- taken on "less" only.
                if (level < Widen(NFS_OBJ(earlySharedFloat0p05)) ||
                    (blocking != 0 && facing != 0)) {
                    ++near;
                    close = 1;
                }
            }

            // 0x00721002..0x00721051: own position, the actor's, own
            // heading.
            float own[3];
            own[0] = field_10c;
            own[1] = field_110;
            own[2] = field_114;
            const float* const there = static_cast<const float*>(
                Slot<PointerFn>(actor, 0xc)(actor));
            float spot[3];
            spot[0] = there[0];
            spot[1] = there[1];
            spot[2] = there[2];
            float heading[3];
            heading[0] = field_118;
            heading[1] = field_11c;
            heading[2] = field_120;

            bool look = Slot<ByteFn>(actor, 0x88)(actor) != 0;
            if (!look && listener != nullptr) {
                look = Slot<ByteFn>(listener, 0x4)(listener) != 0;
            }
            if (look) {
                // 0x0072106E..0x007210CD: ahead when the unit direction
                // to the actor has a positive dot with the heading
                // (`test ah,0x41; jne` falls through on "greater" only).
                float toward[3];
                toward[0] = RoundToFloat(Widen(spot[0]) -
                                         Widen(own[0]));
                toward[1] = RoundToFloat(Widen(spot[1]) -
                                         Widen(own[1]));
                toward[2] = RoundToFloat(Widen(spot[2]) -
                                         Widen(own[2]));
                ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(toward,
                                                              toward);
                const long double dot =
                    Widen(heading[2]) * Widen(toward[2]) +
                    Widen(heading[1]) * Widen(toward[1]) +
                    Widen(toward[0]) * Widen(heading[0]);
                if (dot > Widen(NFS_OBJ(sharedFloatZero))) {
                    forward = 1;
                }
            }
            facing = forward;

            if (Slot<ByteFn>(actor, 0x88)(actor) != 0) {
                // 0x007210E5..0x00721145: the distance, the closest kept.
                ++spoken;
                const long double dx =
                    Widen(spot[0]) - Widen(own[0]);
                const long double dy =
                    Widen(spot[1]) - Widen(own[1]);
                const long double dz =
                    Widen(spot[2]) - Widen(own[2]);
                const float squared =
                    RoundToFloat(dz * dz + dy * dy + dx * dx);
                const long double distance =
                    ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
                if (distance < Widen(closest)) {
                    closest = RoundToFloat(distance);
                }
                if (facing != 0) {
                    ++ahead;
                }
            }

            // 0x00721149..0x007212CF: the actor's voice.
            void* const voice = ::nfs::CodeAt<VoiceFn>(0x004cca50u)(
                reinterpret_cast<unsigned char*>(this) + 0x58, handle);
            if (voice == nullptr) {
                ::nfs::CodeAt<AppendFn>(0x007138c0u)(vector, &pushed);
                ++walk;
                continue;
            }
            if (Slot<ByteFn>(actor, 0x88)(actor) != 0) {
                if (Slot<ByteFn>(voice, 0x60)(voice) == 0) {
                    Slot<TakeFn>(voice, 0x64)(voice, 1);
                }
            } else if (Global<void*>(NFS_AT(bss_009922BC)) != nullptr) {
                const unsigned key = Slot<WordFn>(voice, 0x28)(voice);
                ::nfs::Named<RemoveFn>(&::nfs::audio::Remove_7159d0)(this, key);
            } else {
                Slot<TakeFn>(voice, 0x64)(voice, 0);
            }
            Slot<TakeFn>(voice, 0x74)(voice, close);
            Slot<TakeFn>(voice, 0x1e8)(voice, forward);
            Slot<PlainFn>(voice, 0x54)(voice);

            // 0x007211C2..0x00721231: `test ah,0x41; jne` goes on only
            // when the time since +0x1E4 is past the tuning's +0x38.
            const int elapsed =
                NFS_OBJ(publishedWorldClockTicks) - field_1e4;
            if (static_cast<long double>(elapsed) *
                    Widen(NFS_OBJ(sharedQuarterMillisecond)) >
                Widen(At<float>(field_184, 0x38))) {
                const long double level =
                    Slot<RealFn>(voice, 0x68)(voice);
                if (level < Widen(field_108) &&
                    facing == 0) {
                    RememberActorVoice(voice);
                }
            }

            // 0x00721237..0x007212CF.
            const long double reach = Slot<RealFn>(voice, 0x58)(voice);
            if (!(reach < Widen(field_1dc))) {
                ++walk;
                continue;
            }
            const long double level = Slot<RealFn>(voice, 0x68)(voice);
            if (!(level < Widen(field_108))) {
                ++walk;
                continue;
            }
            if (forward != 0) {
                ++walk;
                continue;
            }
            const long double again = Slot<RealFn>(voice, 0x68)(voice);
            const long double gap =
                Widen(field_108) - again;
            const long double limit =
                Widen(field_108) *
                Widen(NFS_OBJ(sharedFloatThreeQuarters));
            if (gap > limit) {
                RememberActorVoice(voice);
            }
        } else {
            // 0x007212E7..0x007213EB.
            const unsigned* const other = static_cast<const unsigned*>(
                Slot<PointerFn>(actor, 0x44)(actor));
            if (*other == ::nfs::car::HelicopterVehicleKind()) {
                if (field_e0 == nullptr) {
                    ::nfs::Named<AttachFn>(&::nfs::audio::AttachVoice_70da60)(this, actor);
                } else {
                    void* const who =
                        Slot<PointerFn>(actor, 0x4)(actor);
                    void* const held = field_e0;
                    const unsigned wanted =
                        Slot<WordFn>(who, 0x34)(who);
                    if (Slot<WordFn>(held, 0x28)(held) != wanted) {
                        void* const again =
                            Slot<PointerFn>(actor, 0x4)(actor);
                        TakeFn* const bind =
                            Slot<TakeFn>(field_e0, 0x2c);
                        const unsigned now =
                            Slot<WordFn>(again, 0x34)(again);
                        bind(field_e0, now);
                    }

                    // 0x0072134B..0x0072139E.
                    bool settled = false;
                    if (Slot<ByteFn>(actor, 0x88)(actor) != 0) {
                        void* const current = field_e0;
                        if (Slot<ByteFn>(current, 0x60)(current) ==
                            0) {
                            void* const target = field_e0;
                            Slot<TakeFn>(target, 0x64)(target, 1);
                            settled = true;
                        }
                    }
                    if (!settled &&
                        Slot<ByteFn>(actor, 0x88)(actor) == 0) {
                        void* const current = field_e0;
                        if (Slot<ByteFn>(current, 0x60)(current) !=
                            0) {
                            void* const target = field_e0;
                            Slot<TakeFn>(target, 0x64)(target, 0);
                        }
                    }

                    // 0x007213A1..0x007213E3: `test ah,0x5; jp` -- one on
                    // "less" only.
                    if (Slot<ByteFn>(actor, 0x88)(actor) != 0 &&
                        gauge != nullptr) {
                        const long double level =
                            Slot<RealFn>(gauge, 0x74)(gauge);
                        const unsigned low =
                            level < Widen(NFS_OBJ(earlySharedFloat0p05))
                                ? 1u
                                : 0u;
                        void* const target = field_e0;
                        Slot<TakeFn>(target, 0x74)(target, low);
                    }
                    void* const target = field_e0;
                    Slot<PlainFn>(target, 0x54)(target);
                }
            }
        }
        ++walk;
    }

    // 0x00721412..0x00721457.
    At<unsigned short>(this, 0x148) = near;
    field_1f8 = heard;
    ::nfs::StoreWord(this, 0x13c, closest);
    field_1f0 = spoken;
    if (spoken == ahead) {
        At<unsigned>(this, 0x54) |= 0x20u;
    } else {
        At<unsigned>(this, 0x54) &= ~0x20u;
    }
}

void** SoundAI::EnlistCollectedActors(unsigned char* vector) {
    // 0x00721451..0x007214AB: the collected actors enlisted, the vector
    // released.
    void** first = At<void**>(vector, 0x4);
    if (first != nullptr) {
        void** const last = At<void**>(vector, 0x8);
        if (static_cast<unsigned>((reinterpret_cast<int>(last) -
                                   reinterpret_cast<int>(first)) >>
                                  2) != 0) {
            for (void** item = first; item != last; ++item) {
                SoundAI::EnlistPursuitVehicle(this, *item);
            }
            const unsigned size = static_cast<unsigned>(
                                      (reinterpret_cast<int>(
                                           At<void**>(vector, 0xc)) -
                                       reinterpret_cast<int>(first)) >>
                                      2) *
                                  4u;
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, first, size, nullptr);
            first = nullptr;
            At<void**>(vector, 0x4) = nullptr;
            At<void**>(vector, 0x8) = nullptr;
            At<void**>(vector, 0xc) = nullptr;
        }
    }
    return first;
}

void SoundAI::RemoveFirstStaleActorVoice() {
    // 0x007214AF..0x0072150E: the first voice still speaking whose key
    // no longer names a live entry of 0x0092FEB4 is removed.
    for (unsigned char* entry = At<unsigned char*>(this, 0x5c);
         entry != At<unsigned char*>(this, 0x60); entry += 8) {
        void* const voice = At<void*>(entry, 0x4);
        if (voice == nullptr) {
            continue;
        }
        if (Slot<ByteFn>(voice, 0x60)(voice) == 0) {
            continue;
        }
        const unsigned key = Slot<WordFn>(voice, 0x28)(voice);
        bool gone = key == 0;
        if (!gone) {
            unsigned char* const table =
                Global<unsigned char*>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
            void* const node = ::nfs::Named<SearchFn>(&::nfs::stl::FindPairByKey_5d51f0)(
                table, table + Global<unsigned>(NFS_AT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C))) * 8, key);
            gone = node == nullptr || At<void*>(node, 0x4) == nullptr;
        }
        if (gone) {
            const unsigned dead = Slot<WordFn>(voice, 0x28)(voice);
            ::nfs::Named<RemoveFn>(&::nfs::audio::Remove_7159d0)(this, dead);
            break;
        }
    }
}

void SoundAI::FinalizeActorCollection(unsigned char* vector, void** first) {
    // 0x00721513..0x00721546.
    void* const tail = field_d8;
    if (tail != nullptr) {
        Slot<PlainFn>(tail, 0x54)(tail);
    }
    if (first != nullptr) {
        const unsigned size = static_cast<unsigned>(
                                  (reinterpret_cast<int>(
                                       At<void**>(vector, 0xc)) -
                                   reinterpret_cast<int>(first)) >>
                                  2)
                              << 2;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, first, size, nullptr);
    }
}

void SoundAI::RememberActorVoice(void* voice) {
    const long double level = Slot<RealFn>(voice, 0x68)(voice);
    const float gap =
        RoundToFloat(Widen(At<float>(this, 0x108)) - level);
    const long double reach = Slot<RealFn>(voice, 0x58)(voice);
    At<float>(this, 0x1dc) = RoundToFloat(reach);
    ::nfs::StoreWord(this, 0x1e0, gap);
    At<int>(this, 0x1e4) = NFS_OBJ(publishedWorldClockTicks);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00720dc0, nfs::audio::SoundAI::SynchronizeActors);
NFS_DIAGNOSTIC_CODE(0x00720dc0, nfs::audio::SoundAI::SynchronizeActors);
