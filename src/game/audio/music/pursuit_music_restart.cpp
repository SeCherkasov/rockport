#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/effects/playback_gain.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/music/pursuit_music_restart.h"
#include "game/audio/music/music_request_storage.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/active_race.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// Borrowed original S-4 through S+4. The positive timer path overwrites S-4;
// the native epilogue restores that word into ECX, not necessarily the owner.
struct PursuitMusicRestart::Incoming {
    volatile Word nativeScratch;
    volatile Word returnAddress;
    volatile Word restartBits;
};

namespace {
using Word = PursuitMusicRestart::Word;
using Incoming = PursuitMusicRestart::Incoming;

Word GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile Word& WordAt(void* object, Word offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<Word>(object) + offset);
}
void* Pointer(Word value) { return reinterpret_cast<void*>(value); }
Word World() { return GlobalWord(NFS_AT(bss_00911FA8)); }

// The provider's ST0 reply remains F80 until the native FCOMP F32 pops it.
unsigned short VolumeStatus(Word sound) {
    const long double volume = PlaybackGain(reinterpret_cast<const EAXSound*>(sound));
    const auto* zero = reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("fcomps (%2)\n\tfnstsw %%ax"
        : "=a"(status) : "t"(volume), "r"(zero) : "st", "memory");
    return status;
}
bool IsGreater(unsigned short status) { return (status & 0x4100u) == 0; }
bool IsPositiveOrUnordered(unsigned short status) {
    const unsigned relation = status & 0x4100u;
    return relation == 0 || relation == 0x4100u;
}

class RestartTurn {
public:
    RestartTurn(SFXObj_PFEATrax* owner, Incoming* incoming)
        : owner_(owner), incoming_(incoming) {}

    unsigned char Run() const {
        if (*reinterpret_cast<volatile unsigned char*>(reinterpret_cast<Word>(owner_) + 0x118u) != 0)
            return 0;
        if ((WordAt(owner_, 0x114) & 0x800u) != 0) return 0;

        const unsigned short status = VolumeStatus(World());
        // Reload unconditionally after the provider, including the silent path.
        const Word heldSound = World();
        if (IsGreater(status) && SoundState(heldSound, 0x2c) == 1u && HasPlanBank())
            return AudiblePlan(heldSound);
        return SilentPlan(heldSound);
    }
private:
    bool Requested() const {
        return *reinterpret_cast<volatile unsigned char*>(&incoming_->restartBits) != 0;
    }
    static Word SoundState(Word sound, Word offset) {
        const Word state = WordAt(Pointer(sound), 0x24);
        return WordAt(Pointer(state), offset);
    }
    static bool FrontEndMusicBlocked() {
        const Word owner = GlobalWord(NFS_AT(bss_0091CF90));
        return (WordAt(Pointer(owner), 0x12c) & 0x200u) != 0;
    }
    bool HasPlanBank() const {
        const Word index = WordAt(owner_, 0x150);
        return GlobalWord(MusicRequestAddress(index)) != 0;
    }
    void StopCurrentPath() const {
        const Word index = WordAt(owner_, 0x13c);
        const Word path = WordAt(owner_, index * 0x74u + 0x4cu);
        AudioGroupRegistry::StopTracks(path);
    }
    void RestartStream(bool clearPrevious = false) const {
        // In the silent arm the table is held before +128 is cleared, while
        // slot +40 is read afterwards. The store can alias that slot.
        const auto& dispatch = owner_->StreamDispatch();
        if (clearPrevious) WordAt(owner_, 0x128) = 0;
        dispatch.selectTarget(owner_, 0);
    }
    static bool RaceExcludesRestart() {
        const auto* const parameters = race::ActiveRaceParameters();
        if (parameters == nullptr || !parameters->DependenciesReady()) return false;
        if (static_cast<unsigned char>(parameters->ReadFlag(0x8cb01abfu, 4u)) != 0) return true;
        return race::IsDragRaceActive() != 0;
    }
    bool TimerHasElapsed() const {
        const Word startedBits = WordAt(owner_, 0x168);
        const auto* scale = reinterpret_cast<const float*>(NFS_AT(sharedQuarterMillisecond));
        const auto* threshold = reinterpret_cast<const int*>(NFS_AT(data_008EFD04));
        unsigned short status;
        if (__builtin_bit_cast(int, startedBits) > 0) {
            const Word now = GlobalWord(NFS_AT(publishedWorldClockTicks));
            incoming_->nativeScratch = now - startedBits;
            // FILD consumes the signed low32 wrap from the original S-4 home.
            asm volatile("fildl %1\n\tfmuls (%2)\n\tfildl (%3)\n\t"
                         "fxch %%st(1)\n\tfcompp\n\tfnstsw %%ax"
                : "=a"(status)
                : "m"(incoming_->nativeScratch), "r"(scale), "r"(threshold)
                : "st", "st(1)", "memory");
        } else {
            const auto* fallback = reinterpret_cast<const float*>(NFS_AT(sharedFloat65535));
            asm volatile("flds (%1)\n\tfildl (%2)\n\t"
                         "fxch %%st(1)\n\tfcompp\n\tfnstsw %%ax"
                : "=a"(status) : "r"(fallback), "r"(threshold)
                : "st", "st(1)", "memory");
        }
        return IsGreater(status);
    }
    unsigned char AudiblePlan(Word heldSound) const {
        if (WordAt(Pointer(heldSound), 0x70) == 1u) {
            if (FrontEndMusicBlocked()) return 0;
            if (Requested()) {
                StopCurrentPath();
                RestartStream();
            }
            return 1;
        }
        if (RaceExcludesRestart()) return 0;
        if (WordAt(owner_, 0x148) == 2u) {
            if (!TimerHasElapsed()) return 0;
            if (Requested()) RestartStream();
            WordAt(owner_, 0x168) = 0;
            return 1;
        }
        if (Requested()) RestartStream();
        return 1;
    }
    unsigned char SilentPlan(Word heldSound) const {
        if (WordAt(owner_, 0x148) == 1u) {
            if (!IsGreater(VolumeStatus(heldSound))) return 0;
            if (SoundState(World(), 0x28) != 0) return 0;
            StopCurrentPath();
            if (SoundState(World(), 0x2c) == 0) return 0;
            RestartStream(true);
            return 1;
        }
        if (WordAt(Pointer(heldSound), 0x70) != 1u || FrontEndMusicBlocked())
            return 0;
        const unsigned short status = VolumeStatus(heldSound);
        // The result is still AL=0, but the native positive/unordered branch
        // performs these fresh reads and preserves the x87 comparison above.
        if (IsPositiveOrUnordered(status)) {
            const Word world = World();
            const Word state = WordAt(Pointer(world), 0x24);
            const Word ignored = WordAt(Pointer(state), 0x2c);
            (void)ignored;
        }
        return 0;
    }
    SFXObj_PFEATrax* owner_;
    Incoming* incoming_;
};
static_assert(sizeof(Word) == 4);
static_assert(offsetof(Incoming, nativeScratch) == 0);
static_assert(offsetof(Incoming, restartBits) == 8);
static_assert(offsetof(SFXObj_PFEATrax, field_118) == 0x118);
static_assert(offsetof(SFXObj_PFEATrax, field_128) == 0x128);
static_assert(offsetof(SFXObj_PFEATrax, field_168) == 0x168);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned char PursuitMusicRestart::CheckIncoming(SFXObj_PFEATrax* owner, Incoming* incoming) {
    return RestartTurn(owner, incoming).Run();
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL PursuitMusicRestart::Check(SFXObj_PFEATrax*, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea (%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "ret $4\n\t" : : "i"(&PursuitMusicRestart::CheckIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004df490, nfs::audio::PursuitMusicRestart::Check);
NFS_DIAGNOSTIC_CODE(0x004df490, nfs::audio::PursuitMusicRestart::Check);
