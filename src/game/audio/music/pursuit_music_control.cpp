#include "game/time/published_clock_ticks.h"
#include "game/audio/music/pursuit_music_control.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/music/pursuit_music_event_table.h"
#include "game/attrib/profiles/licensed_music_catalogue.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
alignas(16) constinit PursuitMusicEventTable pursuitMusicEvents = {{
    {
        {0x00000199u, 0u},
        {0x0000006au, 1u},
        {0x00000132u, 2u},
        {0x000000d5u, 3u},
        {0x00000000u, 4u},
        {0x00000189u, 5u},
        {0x0000017fu, 6u},
        {0x0000018fu, 7u},
        {0x0000019cu, 8u},
        {0x01c3fa91u, 9u},
        {0x01c0dc6fu, 10u},
        {0x01e9222fu, 11u},
        {0x01518c15u, 12u},
        {0x01b39639u, 13u},
        {0x01e2814eu, 14u},
        {0x014c6876u, 15u},
        {0x01c53fc7u, 16u},
        {0x016e7282u, 17u},
        {0x0190b6dcu, 18u},
        {0x0122e859u, 19u},
        {0x012bba48u, 20u},
    },
    {
        {0x000002e1u, 0u},
        {0x00000217u, 1u},
        {0x00000297u, 2u},
        {0x00000265u, 3u},
        {0x000001abu, 4u},
        {0x000002cdu, 5u},
        {0x000002c1u, 6u},
        {0x000002d7u, 7u},
        {0x000002e4u, 8u},
        {0x01c3fa91u, 9u},
        {0x01c0dc6fu, 10u},
        {0x01e9222fu, 11u},
        {0x01518c15u, 12u},
        {0x01b39639u, 13u},
        {0x01e2814eu, 14u},
        {0x014c6876u, 15u},
        {0x01c53fc7u, 16u},
        {0x016e7282u, 17u},
        {0x0190b6dcu, 18u},
        {0x0122e859u, 19u},
        {0x012bba48u, 20u},
    },
    {
        {0x00000456u, 0u},
        {0x0000033cu, 1u},
        {0x000003dfu, 2u},
        {0x00000379u, 3u},
        {0x000002f3u, 4u},
        {0x00000442u, 5u},
        {0x00000436u, 6u},
        {0x0000044cu, 7u},
        {0x00000459u, 8u},
        {0x01c3fa91u, 9u},
        {0x01c0dc6fu, 10u},
        {0x01e9222fu, 11u},
        {0x01518c15u, 12u},
        {0x01b39639u, 13u},
        {0x01e2814eu, 14u},
        {0x014c6876u, 15u},
        {0x01c53fc7u, 16u},
        {0x016e7282u, 17u},
        {0x0190b6dcu, 18u},
        {0x0122e859u, 19u},
        {0x012bba48u, 20u},
    },
    {
        {0x000005bdu, 0u},
        {0x000004a9u, 1u},
        {0x00000577u, 2u},
        {0x0000050du, 3u},
        {0x00000467u, 4u},
        {0x000005a9u, 5u},
        {0x0000059fu, 6u},
        {0x000005b3u, 7u},
        {0x000005c0u, 8u},
        {0x01c3fa91u, 9u},
        {0x01c0dc6fu, 10u},
        {0x01e9222fu, 11u},
        {0x01518c15u, 12u},
        {0x01b39639u, 13u},
        {0x01e2814eu, 14u},
        {0x014c6876u, 15u},
        {0x01c53fc7u, 16u},
        {0x016e7282u, 17u},
        {0x0190b6dcu, 18u},
        {0x0122e859u, 19u},
        {0x012bba48u, 20u},
    },
}};

void NFS_THISCALL SFXObj_PFEATrax_SendPathEvent(void*);

namespace {
using Word = PursuitMusicControl::Word;

volatile Word& WordAt(const void* base, Word offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<Word>(base) + offset);
}
Word MusicEventKey(Word bank, Word kind) {
    // The Event publishers use kinds 9 through 20; the owner keeps bank in [0, 3].
    const volatile auto& table = PursuitMusicEvents();
    return table.banks[bank][kind].pathKey;
}
volatile unsigned char& ByteAt(void* base, Word offset) {
    return *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<Word>(base) + offset);
}
Word GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
void* Pointer(Word value) { return reinterpret_cast<void*>(value); }
int SignedByte(unsigned char value) {
    return static_cast<int>(__builtin_bit_cast(signed char, value));
}

// Native compares F32 clock and F32 zero through x87, admitting greater and
// unordered. No C++ comparison or intermediate narrowing changes the flags.
bool ClockAdmitsMode() {
    const Word frontend = GlobalWord(NFS_AT(bss_0091CF90));
    const Word clock = WordAt(Pointer(frontend), 0x10);
    const auto* level = reinterpret_cast<const float*>(clock + 0x4cu);
    const auto* zero = reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    asm volatile("flds (%1)\n\tfcomps (%2)\n\tfnstsw %%ax"
        : "=a"(status) : "r"(level), "r"(zero) : "st", "memory");
    const unsigned relation = status & 0x4100u;
    return relation == 0 || relation == 0x4100u;
}

class ControlTurn {
public:
    explicit ControlTurn(SFXObj_PFEATrax* owner) : owner_(owner) {}

    void RestartRace() const {
        const Word phase = WordAt(owner_, 0x148);
        if (phase == 0 || phase == 1) {
            StopCurrentPath();
            SoundTrackCommands::ClearEvents(0x0f000000u);
            WordAt(owner_, 0x148) = 0;
            ByteAt(owner_, 0x11a) = 0;
        }
        WordAt(owner_, 0x168) = 0;
    }
    void RefreshSongs(const void* message) const {
        const Word kind = WordAt(message, 0x14);
        if (kind != 0xffffffffu) {
            nfs::attrib::LicensedMusicCatalogue::RebuildEntryMasks(0);
            return;
        }
        StopCurrentPath();
        nfs::attrib::LicensedMusicCatalogue::RebuildEntryMasks(1);
    }
    Word ConfigureStream(void* description) const {
        const Word kind = WordAt(description, 0x14);
        const bool retained = kind == 2 || kind == 3 || kind == 4 || kind == 0xcu || kind == 5;
        WordAt(owner_, 0x18) = retained ? reinterpret_cast<Word>(description) : 0;
        WordAt(owner_, 0x14) = reinterpret_cast<Word>(description);
        InitializeStreamDescription();
        Word mode = 0xffffffffu;
        if (ClockAdmitsMode()) {
            const Word sound = GlobalWord(NFS_AT(bss_00911FA8));
            mode = WordAt(Pointer(sound), 0x70) != 1u;
        }
        const Word flags = WordAt(owner_, 0x114) & 0xfffffff7u;
        WordAt(owner_, 0x150) = mode;
        WordAt(owner_, 0x114) = flags;
        return flags;
    }
    void ReceiveControl(const void* message) const {
        if (GlobalWord(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0 || WordAt(owner_, 0x148) != 1u)
            return;
        const unsigned char current = ByteAt(owner_, 0x138);
        const Word requested = WordAt(message, 0x18);
        if (requested == static_cast<Word>(SignedByte(current))) return;
        ByteAt(owner_, 0x139) = current;
        // +139 can alias the message. Sample its value again afterwards.
        const unsigned char next = static_cast<unsigned char>(WordAt(message, 0x18));
        const Word index = WordAt(owner_, 0x13c);
        ByteAt(owner_, 0x138) = next;
        const int level = SignedByte(next);
        // Native samples the row handle after publishing +138.
        const Word handle = WordAt(owner_, index * 0x74u + 0x54u);
        AudioGroupRegistry::SetEntryByte(handle, static_cast<Word>(level));
    }
    void ReceiveEvent(const void* message) const {
        if (GlobalWord(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0) return;
        const Word previous = WordAt(owner_, 0x128);
        const Word kind = WordAt(message, 0x14);
        const Word phase = WordAt(owner_, 0x148);
        if (phase != 0 && phase != 2 && phase != 3) {
            const Word row = WordAt(owner_, 0x144);
            const Word wanted = MusicEventKey(row, kind);
            WordAt(owner_, 0x128) = wanted;
        } else if (kind == 9u) {
            WordAt(owner_, 0x128) = 0x01c3fa91u;
        } else if (kind == 0x10u) {
            WordAt(owner_, 0x128) = 0x01c53fc7u;
        } else if (__builtin_bit_cast(int, kind) > 9) {
            return;
        }
        if (WordAt(owner_, 0x128) == previous) return;
        WordAt(owner_, 0x12c) = previous;
        const Word index = WordAt(owner_, 0x13c);
        WordAt(owner_, index * 0x74u + 0x34u) = 1;
        if (WordAt(owner_, 0x148) == 2u) {
            const Word freshIndex = WordAt(owner_, 0x13c);
            const Word path = WordAt(owner_, freshIndex * 0x74u + 0x4cu);
            AudioGroupRegistry::SetTracksPaused(path, 0);
        }
        SFXObj_PFEATrax_SendPathEvent(owner_);
        // The kind is held across callbacks; the flags are read only now.
        if (kind == 0x13u || kind == 0x14u)
            WordAt(owner_, 0x114) = WordAt(owner_, 0x114) | 0x10u;
    }
    void ReceivePartUpdate(const void* message) const {
        const Word slotBits = WordAt(message, 0x1c);
        WordAt(owner_, 0x160) = slotBits;
        ByteAt(owner_, 0x119) = 1;
        const int slot = __builtin_bit_cast(int, slotBits);
        if (slot < -1 || slot > 8) return;
        // The published slot and pending byte may alias the flags.
        const Word flags = WordAt(owner_, 0x114);
        if ((flags & 0x100u) != 0)
            WordAt(owner_, 0x114) = flags & 0xfffffeffu;
    }
    Word FinishInteractive() const {
        const Word completedAt = GlobalWord(NFS_AT(publishedWorldClockTicks));
        WordAt(owner_, 0x168) = completedAt;
        return completedAt;
    }
    void SwapInteractive() const {
        const Word tableIndex = WordAt(owner_, 0x144);
        const Word wanted = MusicEventKey(tableIndex, PursuitMusicEventTable::kInteractiveEvent);
        // Native holds the row offset before publishing either event word.
        const Word recordOffset = WordAt(owner_, 0x13c) * 0x74u;
        WordAt(owner_, 0x128) = wanted;
        WordAt(owner_, 0x12c) = 0;
        WordAt(owner_, recordOffset + 0x34u) = 1;
    }
private:
    void StopCurrentPath() const {
        const Word index = WordAt(owner_, 0x13c);
        const Word path = WordAt(owner_, index * 0x74u + 0x4cu);
        AudioGroupRegistry::StopTracks(path);
    }
    void InitializeStreamDescription() const {
        WordAt(owner_, 0x28) = 0xffffffffu;
        ByteAt(owner_, 0x2c) = 0;
        ByteAt(owner_, 0x2d) = 0;
        WordAt(owner_, 0x5c) = 0xffffffffu;
        WordAt(owner_, 0x30) = 2;
        WordAt(owner_, 0x38) = NFS_AT(rdata_008988A4);
        WordAt(owner_, 0x3c) = NFS_AT(rdata_00898894);
        WordAt(owner_, 0x40) = 0;
        WordAt(owner_, 0x44) = 0;
        WordAt(owner_, 0x4c) = 0x11000001u;
        WordAt(owner_, 0x50) = 0xffffffffu;
        WordAt(owner_, 0x54) = 0xffffffffu;
        WordAt(owner_, 0x58) = 0x000171ceu;
    }
    SFXObj_PFEATrax* owner_;
};
static_assert(sizeof(Word) == 4);
static_assert(offsetof(SFXObj_PFEATrax, field_114) == 0x114);
static_assert(offsetof(SFXObj_PFEATrax, field_138) == 0x138);
static_assert(offsetof(SFXObj_PFEATrax, field_13c) == 0x13c);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicControl::RestartRace(SFXObj_PFEATrax* owner) {
    ControlTurn(owner).RestartRace();
}
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicControl::RefreshSongs(SFXObj_PFEATrax* owner, const void* message) {
    ControlTurn(owner).RefreshSongs(message);
}
__attribute__((noipa, force_align_arg_pointer))
PursuitMusicControl::Word NFS_THISCALL PursuitMusicControl::ConfigureStream(
    SFXObj_PFEATrax* owner, void* description) {
    return ControlTurn(owner).ConfigureStream(description);
}
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicControl::ReceiveControl(SFXObj_PFEATrax* owner, const void* message) {
    ControlTurn(owner).ReceiveControl(message);
}
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicControl::ReceiveEvent(SFXObj_PFEATrax* owner, const void* message) {
    ControlTurn(owner).ReceiveEvent(message);
}
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicControl::ReceivePartUpdate(SFXObj_PFEATrax* owner, const void* message) {
    ControlTurn(owner).ReceivePartUpdate(message);
}
__attribute__((noipa, force_align_arg_pointer))
PursuitMusicControl::Word NFS_THISCALL PursuitMusicControl::FinishInteractive(
    SFXObj_PFEATrax* owner, unsigned) {
    return ControlTurn(owner).FinishInteractive();
}
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL PursuitMusicControl::SwapInteractive(SFXObj_PFEATrax* owner, unsigned) {
    ControlTurn(owner).SwapInteractive();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004df0b0, nfs::audio::PursuitMusicControl::RestartRace);
NFS_DIAGNOSTIC_CODE(0x004df0b0, nfs::audio::PursuitMusicControl::RestartRace);
NFS_BIND_CODE(0x004df420, nfs::audio::PursuitMusicControl::RefreshSongs);
NFS_DIAGNOSTIC_CODE(0x004df420, nfs::audio::PursuitMusicControl::RefreshSongs);
NFS_BIND_CODE(0x004df9f0, nfs::audio::PursuitMusicControl::ConfigureStream);
NFS_DIAGNOSTIC_CODE(0x004df9f0, nfs::audio::PursuitMusicControl::ConfigureStream);
NFS_BIND_CODE(0x004dfb80, nfs::audio::PursuitMusicControl::ReceiveControl);
NFS_DIAGNOSTIC_CODE(0x004dfb80, nfs::audio::PursuitMusicControl::ReceiveControl);
NFS_BIND_CODE(0x004f0770, nfs::audio::PursuitMusicControl::ReceiveEvent);
NFS_DIAGNOSTIC_CODE(0x004f0770, nfs::audio::PursuitMusicControl::ReceiveEvent);

NFS_BIND_CODE(0x004dfbe0, nfs::audio::PursuitMusicControl::ReceivePartUpdate);
NFS_DIAGNOSTIC_CODE(0x004dfbe0, nfs::audio::PursuitMusicControl::ReceivePartUpdate);
NFS_BIND_CODE(0x004dfc30, nfs::audio::PursuitMusicControl::FinishInteractive);
NFS_DIAGNOSTIC_CODE(0x004dfc30, nfs::audio::PursuitMusicControl::FinishInteractive);
NFS_BIND_CODE(0x004dfc40, nfs::audio::PursuitMusicControl::SwapInteractive);
NFS_DIAGNOSTIC_CODE(0x004dfc40, nfs::audio::PursuitMusicControl::SwapInteractive);
