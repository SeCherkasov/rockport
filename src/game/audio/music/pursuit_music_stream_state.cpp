#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/effects/playback_gain.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/music/pursuit_music_stream_state.h"
#include "game/audio/music/pursuit_music_bank_identifiers.h"
#include "game/audio/music/pursuit_music_transitions.h"
#include "game/audio/music/pursuit_music_restart.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// Existing keeper boundary; its implementation remains separate.
bool NFS_THISCALL IsMusicActive_701070(void*);

namespace {
using Word = PursuitMusicStreamState::Word;

volatile Word& WordAt(void* base, Word offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<Word>(base) + offset);
}
Word GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
void* Pointer(Word value) { return reinterpret_cast<void*>(value); }
unsigned char ByteAt(void* base, Word offset) {
    return *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<Word>(base) + offset);
}

bool VolumeIsZero() {
    void* const world = Pointer(GlobalWord(NFS_AT(bss_00911FA8)));
    const long double level = PlaybackGain(static_cast<const EAXSound*>(world));
    const auto* zero = reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    // Native pushes F32 zero over the F80 reply, then compares/pops both.
    // C3 without C2 is ordered equality; unordered takes the nonzero arm.
    asm volatile("flds (%2)\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : "t"(level), "r"(zero) : "st", "st(1)", "memory");
    return (status & 0x4400u) == 0x4000u;
}

class StreamTurn {
public:
    StreamTurn(SFXObj_PFEATrax* owner, volatile Word* step)
        : owner_(owner), step_(step) {}

    void Run() const {
        if (ByteAt(owner_, 0x11a) != 0) return;
        const auto* collected = reinterpret_cast<const volatile unsigned char*>(
            &SoundChannelFlags::Masks().collected);
        if ((*collected & 1u) != 0)
            return;
        const Word flags = WordAt(owner_, 0x114);
        if ((flags & 0x800u) == 0) {
            if ((flags & 4u) == 0 || (flags & 0x400u) != 0) return;
            const Word index = WordAt(owner_, 0x13c);
            if (WordAt(owner_, index * 0x74u + 0x60u) == 3u) return;
            if (ByteAt(owner_, 0x118) != 0) return;
        }
        const Word index = WordAt(owner_, 0x13c);
        const Word row = reinterpret_cast<Word>(pathfinder_voices::Slot(index));
        // The directory pace is held across every subsequent callback.
        const Word pace = row != 0 ? WordAt(Pointer(row), 0x38) : 1u;
        switch (WordAt(owner_, 0x148)) {
        case 0: AdvanceIdle(pace); break;
        case 1: AdvancePlaying(pace); break;
        case 2: AdvancePending(pace); break;
        default: break;
        }
    }
private:
    void ApplyIncomingStep() const {
        // Native samples original S+4 here, after earlier callbacks/stores.
        (void)*step_;
        owner_->SelectMusicBank();
    }
    Word WantedIdentifier() const {
        const Word index = WordAt(owner_, 0x11c);
        return PursuitMusicBankIdentifiers::Read(index);
    }
    void Settle() const {
        ApplyIncomingStep();
        const Word wanted = WantedIdentifier();
        owner_->StreamDispatch().switchStream(owner_, wanted);
    }
    void AdvanceIdle(Word pace) const {
        if (PursuitMusicTransitions::Start(owner_) != 0) return;
        if (PursuitMusicTransitions::AdvancePhase(owner_) != 0) return;
        const unsigned char restarted = PursuitMusicRestart::Check(owner_, 0u);
        // Native reloads the flags even when the restart answer is false.
        const Word flags = WordAt(owner_, 0x114);
        if (restarted != 0) {
            if ((flags & 0x800u) != 0 || pace != 1u) return;
            owner_->StreamDispatch().selectTarget(owner_, 0);
            return;
        }
        if ((flags & 0x800u) != 0) return;
        Settle();
    }
    void AdvancePlaying(Word pace) const {
        const Word frontend = GlobalWord(NFS_AT(bss_0091CF90));
        const Word shared = WordAt(Pointer(frontend), 0x10);
        const Word active = WordAt(Pointer(shared), 0x74);
        if (active == 0 || VolumeIsZero()) {
            const Word index = WordAt(owner_, 0x13c);
            const Word path = WordAt(owner_, index * 0x74u + 0x4cu);
            AudioGroupRegistry::StopTracks(path);
            if (PursuitMusicRestart::Check(owner_, 1u) != 0) return;
        }
        if (PursuitMusicTransitions::AdvancePhase(owner_) != 0 || pace != 1u) return;
        WordAt(owner_, 0x128) = 0;
        void* const keeper = Pointer(GlobalWord(NFS_ADDR(::nfs::audio::CurrentSoundAI())));
        if (keeper == nullptr || IsMusicActive_701070(keeper) != 0) return;
        owner_->StreamDispatch().queueStream(owner_, 0x016e7282u);
    }
    void AdvancePending(Word pace) const {
        if (PursuitMusicTransitions::Start(owner_) != 0) return;
        if (PursuitMusicRestart::Check(owner_, 1u) != 0) return;
        if ((WordAt(owner_, 0x114) & 0x800u) != 0) return;
        if (pace == 1u) {
            const Word previous = WordAt(owner_, 0x128);
            const Word current = WordAt(owner_, 0x12c);
            if (previous == current) WordAt(owner_, 0x128) = 0;
            Settle();
            return;
        }
        ApplyIncomingStep();
        const Word wanted = WantedIdentifier();
        const Word previous = WordAt(owner_, 0x128);
        if (wanted != previous) owner_->StreamDispatch().switchStream(owner_, wanted);
    }
    SFXObj_PFEATrax* owner_;
    volatile Word* step_;
};
static_assert(sizeof(Word) == 4);
static_assert(offsetof(SFXObj_PFEATrax, field_11a) == 0x11a);
static_assert(offsetof(SFXObj_PFEATrax, field_114) == 0x114);
static_assert(offsetof(SFXObj_PFEATrax, field_13c) == 0x13c);
static_assert(offsetof(SFXObj_PFEATrax, field_128) == 0x128);
static_assert(offsetof(SFXObj_PFEATrax, field_148) == 0x148);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void PursuitMusicStreamState::AdvanceIncoming(SFXObj_PFEATrax* owner,
                                              volatile Word* stepBits) {
    StreamTurn(owner, stepBits).Run();
}

// Native thiscall1, RET4. Preserve the original S+4 cell across callbacks;
// EAX is opaque on native exits and is not a semantic return value.
__attribute__((naked, noipa))
void NFS_THISCALL PursuitMusicStreamState::Advance(SFXObj_PFEATrax*, Word) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        : : "i"(&PursuitMusicStreamState::AdvanceIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004e7770, nfs::audio::PursuitMusicStreamState::Advance);
NFS_DIAGNOSTIC_CODE(0x004e7770, nfs::audio::PursuitMusicStreamState::Advance);
