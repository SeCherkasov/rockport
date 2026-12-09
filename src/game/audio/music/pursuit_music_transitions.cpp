#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/effects/playback_gain.h"
#include "game/audio/music/pursuit_music_transitions.h"
#include "game/audio/music/pursuit_music_bank_identifiers.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/music/music_request_storage.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

bool NFS_THISCALL IsMusicActive_701070(void*);

namespace {
using Word = PursuitMusicTransitions::Word;

volatile Word& WordAt(void* base, Word offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<Word>(base) + offset);
}
Word GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
void* Pointer(Word value) { return reinterpret_cast<void*>(value); }
Word Sound() { return GlobalWord(NFS_AT(bss_00911FA8)); }

bool VolumeIsZero(Word sound) {
    const long double level = PlaybackGain(reinterpret_cast<const EAXSound*>(sound));
    const auto* zero = reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    // The reply stays F80; native pushes F32 zero over it and pops both.
    asm volatile("flds (%2)\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : "t"(level), "r"(zero) : "st", "st(1)", "memory");
    return (status & 0x4400u) == 0x4000u;
}
bool VolumeIsGreater(Word sound) {
    const long double level = PlaybackGain(reinterpret_cast<const EAXSound*>(sound));
    const auto* zero = reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("fcomps (%2)\n\tfnstsw %%ax"
        : "=a"(status) : "t"(level), "r"(zero) : "st", "memory");
    return (status & 0x4100u) == 0;
}

class TransitionTurn {
public:
    explicit TransitionTurn(SFXObj_PFEATrax* owner) : owner_(owner) {}

    unsigned char Start() const {
        // Hold the sound across its state probe and volume callback.
        const Word sound = Sound();
        const Word state = WordAt(Pointer(sound), 0x24);
        if (WordAt(Pointer(state), 0x28) == 0 || VolumeIsZero(sound)) return 0;
        const Word flags = WordAt(owner_, 0x114);
        if ((flags & 0x802u) != 0) return 0;
        const Word pursuit = GlobalWord(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (pursuit == 0) return 0;
        const Word phase = WordAt(Pointer(pursuit), 0x1d4);
        if (phase != 0 && phase != 1) return 0;

        // The table is held before publication, but its slot is sampled after.
        const auto& dispatch = owner_->StreamDispatch();
        WordAt(owner_, 0x128) = 0;
        dispatch.queueStream(owner_, 0x016e7282u);
        return 1;
    }

    unsigned char AdvancePhase() const {
        if ((WordAt(owner_, 0x114) & 0x800u) != 0) return 0;
        ApplyBaseline();
        const Word phase = WordAt(owner_, 0x148);
        if (phase == 1) {
            if (Playing()) return 0;
            Settle();
            return 1;
        }
        if (phase != 0) return 0;
        return AdvanceIdle();
    }
private:
    void ApplyBaseline() const {
        owner_->SelectMusicBank();
    }
    bool Playing() const {
        const Word keeper = GlobalWord(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (keeper == 0 || !IsMusicActive_701070(Pointer(keeper))) return false;
        if (!VolumeIsGreater(Sound())) return false;
        const Word sound = Sound();
        const Word state = WordAt(Pointer(sound), 0x24);
        return __builtin_bit_cast(int, WordAt(Pointer(state), 0x28)) > 0;
    }
    bool Holding(Word heldSound, Word& refreshedSound) const {
        if (VolumeIsZero(heldSound)) return false;
        // This value is also the receiver of the next volume callback.
        refreshedSound = Sound();
        const Word state = WordAt(Pointer(refreshedSound), 0x24);
        if (WordAt(Pointer(state), 0x2c) == 0) return false;
        const Word index = WordAt(owner_, 0x150);
        return GlobalWord(MusicRequestAddress(index)) != 0;
    }
    void StopCurrentPath() const {
        const Word index = WordAt(owner_, 0x13c);
        const Word path = WordAt(owner_, index * 0x74u + 0x4cu);
        AudioGroupRegistry::StopTracks(path);
    }
    void Settle() const {
        ApplyBaseline();
        const Word index = WordAt(owner_, 0x11c);
        const Word wanted = PursuitMusicBankIdentifiers::Read(index);
        owner_->StreamDispatch().switchStream(owner_, wanted);
    }
    unsigned char StopAndSettle() const {
        StopCurrentPath();
        Settle();
        return 1;
    }
    void PublishRapsheet() const {
        Word next = (WordAt(owner_, 0x144) + 1u) & 3u;
        if (next == 3u) next = 2u;
        const Word value = next + 1u;
        const Word sink = WordAt(owner_, 0x4c);
        AudioGroupRegistry::SetNamedValue(sink,
            reinterpret_cast<const char*>(NFS_AT(rdata_00898DA4)), value);
    }
    unsigned char AdvanceIdle() const {
        const Word sound = Sound();
        const Word mode = WordAt(Pointer(sound), 0x70);
        Word refreshedSound;
        if (mode != 1u) {
            if (Holding(sound, refreshedSound)) return 0;
            return StopAndSettle();
        }
        if (!Holding(sound, refreshedSound)) return StopAndSettle();
        Word afterSecondVolume;
        if (!Holding(refreshedSound, afterSecondVolume)) return StopAndSettle();
        const Word frontend = GlobalWord(NFS_AT(bss_0091CF90));
        if ((WordAt(Pointer(frontend), 0x12c) & 0x200u) == 0) return 0;
        PublishRapsheet();
        Settle();
        return 1;
    }
    SFXObj_PFEATrax* owner_;
};
static_assert(sizeof(Word) == 4);
static_assert(offsetof(SFXObj_PFEATrax, field_114) == 0x114);
static_assert(offsetof(SFXObj_PFEATrax, field_128) == 0x128);
static_assert(offsetof(SFXObj_PFEATrax, field_144) == 0x144);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned char NFS_THISCALL PursuitMusicTransitions::Start(SFXObj_PFEATrax* owner) {
    return TransitionTurn(owner).Start();
}
__attribute__((noipa, force_align_arg_pointer))
unsigned char NFS_THISCALL PursuitMusicTransitions::AdvancePhase(SFXObj_PFEATrax* owner) {
    return TransitionTurn(owner).AdvancePhase();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004e7500, nfs::audio::PursuitMusicTransitions::Start);
NFS_DIAGNOSTIC_CODE(0x004e7500, nfs::audio::PursuitMusicTransitions::Start);
NFS_BIND_CODE(0x004e7570, nfs::audio::PursuitMusicTransitions::AdvancePhase);
NFS_DIAGNOSTIC_CODE(0x004e7570, nfs::audio::PursuitMusicTransitions::AdvancePhase);
