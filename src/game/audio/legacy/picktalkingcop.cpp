#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/race/status/race_publication.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseVectorTable_70e570();
}  // namespace nfs::audio



// PickTalkingCop, zSpeech.obj.

// zSpeech.obj: pick a cop to talk and publish the speech level.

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

// Slot `offset` of the table in the object's first word.
template <class Fn>
Fn* Slot71a770(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(At<unsigned char*>(object, 0x0) + offset);
}


using Wide71a770Fn = long double NFS_THISCALL(void* self);
using Test71a770Fn = bool NFS_THISCALL(void* self);
using Plain71a770Fn = void NFS_THISCALL(void* self);
// 0x00709D00 -- cdecl, two stack words, answer in al.
// 0x006FF320 -- Speech::Manager::IsCopSpeechPlaying: cdecl, one word, al.
using Playing71a770Fn = unsigned char(int code);
// 0x005FC560 -- GRaceParameters::GetIsEpicPursuitRace: thiscall, al.
// 0x007153B0 -- SoundAI::GetRandomActiveCop: thiscall, `ret 0x8`.
// 0x0070E570 -- Speech::Manager::ClearPlayback: cdecl, no stack words.
using Clear71a770Fn = void();

// The checks at 0x0071A7AC..0x0071A809: any of them clears bit 6 of +0x4C.
bool Blocked_71a770() {
    if (::nfs::audio::SpeechCodeGroups::Contains(0x103, 4) != 0) {
        return true;
    }
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech != nullptr) {
        void* const playing = At<void*>(speech, 0x88);
        if (playing != nullptr && At<int>(playing, 0x8) == 0x103) {
            return true;
        }
    }
    if (::nfs::audio::SpeechCodeGroups::Contains(0xde, 4) != 0) {
        return true;
    }
    return ::nfs::CodeAt<Playing71a770Fn>(0x006ff320u)(0xde) != 0;
}

// 0x0071A80F..0x0071A851: in an epic pursuit race, code 0xCC allowed or
// playing skips the pick entirely.
bool EpicBusy_71a770() {
    void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    void* const parameters =
        status != nullptr ? At<void*>(status, 0x1968) : nullptr;
    if (parameters == nullptr ||
        !(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->Read<unsigned char>(0x4393f69bu) != 0)) {
        return false;
    }
    if (::nfs::audio::SpeechCodeGroups::Contains(0xcc, 4) != 0) {
        return true;
    }
    return ::nfs::CodeAt<Playing71a770Fn>(0x006ff320u)(0xcc) != 0;
}

}  // namespace

// 0x0071A770, 455 bytes. Called by 0x0071E8A0, which tests bit 6 of +0x4C
// right after. The level starts at 0; with an object at +0x130 of the
// manager 0x00993CC8 it is that object's slot 0x60 answer, kept by the
// `fst` at 0x0071A797 while the wide value is compared: unless it is above
// the float at 0x0089119C (`test ah,0x41` / `jne`), or when any check of
// Blocked_71a770 holds, bit 6 of +0x4C is cleared. Otherwise, unless the
// epic-pursuit check holds, bit 6 is set, a random active cop is picked
// (0x007153B0 with 0 and 1) and, if there is one, the speech object at
// 0x00992230 gets slot 0x48, playback is cleared (0x0070E570), and the
// manager's voice at +0xE0 gets slot 0x134 when it exists, its wide slot
// 0x58 answer is below the float at 0x00890FC8 (`test ah,0x5` / `jp`, so a
// NaN goes to the cop) and its slot 0x60 says yes; else the cop gets slot
// 0x134. Last, the speech object (the one read at 0x0071A86D when that was
// non-null, else read again) with a part at +0x44 gets at +0x14 of the
// part's +0x0C the level times the float at 0x008969BC, clamped to that
// float above and to 0.0 below (NaN kept), through _ftol. thiscall, no
// stack words, bare `ret`.
void NFS_THISCALL PickTalkingCop_71a770(void* self) {
    unsigned char* const manager = Global<unsigned char*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    volatile float level = 0.0f;
    void* speech = nullptr;
    void* const source = At<void*>(manager, 0x130);
    if (source != nullptr) {
        const long double wide = Slot71a770<Wide71a770Fn>(source, 0x60)(source);
        level = wide;
        if (!(wide > NFS_OBJ(sharedFloat0p8)) || Blocked_71a770()) {
            At<unsigned>(self, 0x4c) &= 0xffffffbfu;
        } else if (!EpicBusy_71a770()) {
            At<unsigned>(self, 0x4c) |= 0x40u;
            void* const cop =
                ::nfs::audio::PursuitSpeechFlow::SelectActive(manager, 0, 1);
            if (cop != nullptr) {
                speech = NFS_OBJ(bss_00992230);
                if (speech != nullptr) {
                    Slot71a770<Plain71a770Fn>(speech, 0x48)(speech);
                }
                ::nfs::Named<Clear71a770Fn>(&::nfs::audio::ReleaseVectorTable_70e570)();
                void* const voice = At<void*>(manager, 0xe0);
                bool voiced = false;
                if (voice != nullptr &&
                    Slot71a770<Wide71a770Fn>(voice, 0x58)(voice) <
                        NFS_OBJ(earlySharedFloatHundred, .value)) {
                    void* const again = At<void*>(manager, 0xe0);
                    if (Slot71a770<Test71a770Fn>(again, 0x60)(again)) {
                        void* const last = At<void*>(manager, 0xe0);
                        Slot71a770<Plain71a770Fn>(last, 0x134)(last);
                        voiced = true;
                    }
                }
                if (!voiced) {
                    Slot71a770<Plain71a770Fn>(cop, 0x134)(cop);
                }
            }
        }
    }
    if (speech == nullptr) {
        speech = NFS_OBJ(bss_00992230);
        if (speech == nullptr) {
            return;
        }
    }
    void* const part = At<void*>(speech, 0x44);
    if (part == nullptr) {
        return;
    }
    long double scaled =
        static_cast<long double>(level) * NFS_OBJ(rdata_008969BC, .field_00);
    if (scaled > NFS_OBJ(rdata_008969BC, .field_00)) {
        scaled = NFS_OBJ(rdata_008969BC, .field_00);
    } else if (scaled < NFS_OBJ(sharedFloatZero)) {
        scaled = NFS_OBJ(sharedFloatZero);
    }
    At<int>(At<void*>(part, 0xc), 0x14) = ::nfs::math::IntegerConversion::ToInt32(scaled);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071a770, nfs::audio::PickTalkingCop_71a770);
NFS_DIAGNOSTIC_CODE(0x0071a770, nfs::audio::PickTalkingCop_71a770);
