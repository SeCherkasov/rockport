#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/attrib/profiles/licensed_track_count.h"
#include "game/attrib/profiles/licensed_music_storage.h"
#include "game/audio/music/music_request_storage.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
void NFS_THISCALL AdvanceVoiceRequest_4f4cd0(void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using PickBoundary = void NFS_THISCALL(void*);
using StageResult = unsigned long long;
StageResult Result(unsigned value, unsigned next) {
    return (static_cast<StageResult>(next) << 32) | value;
}
// S is the original stack after saving EBP, ESI and EDI. Pending call
// words remain at S-4/S-8; wanted stays at its incoming S+16 cell until
// the raw entry reads it after the native ClearEvents call.
struct SelectionFrame { unsigned savedEdi, savedEsi, savedEbp, returnAddress, wanted; };
class TrackSelection {
public:
    TrackSelection(SFXObj_PFEATrax* owner, SelectionFrame& frame)
        : owner_(owner), frame_(frame) {}
    StageResult Prepare(unsigned initialFlags) const {
        if ((initialFlags & 0x800u) == 0) {
            const unsigned pending = Field<unsigned>(owner_, 0x13c);
            if (pending != 0) {
                const unsigned handle = Field<unsigned>(owner_, pending * 0x74u + 0x4c);
                // The raw entry calls release on its native argument cell.
                return Result(handle, 2);
            }
            Field<unsigned>(owner_, 0x13c) = 0;
            Field<unsigned char>(owner_, 0x2c) = 1;
        }
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        const unsigned mode = Field<unsigned>(world, 0x70);
        if (mode != 1 && mode != 7) {
            const unsigned flags = Field<unsigned>(owner_, 0x114);
            bool inspectWorld;
            if ((flags & 1) != 0 && mode == 6) inspectWorld = true;
            else if ((flags & 1) != 0 && (flags & 0x200) == 0) inspectWorld = false;
            else if (mode != 6) return Result(mode, 1);
            else inspectWorld = true;
            if (inspectWorld && Field<unsigned>(Field<void*>(world, 0x24), 0x28) != 0)
                return Result(mode, 1);
        }
        const unsigned current = Field<unsigned>(owner_, 0x148);
        const unsigned flags = Field<unsigned>(owner_, 0x114);
        Field<unsigned>(owner_, 0x14c) = current;
        Field<unsigned>(owner_, 0x148) = 0;
        if ((flags & 0x800) != 0) return Result(mode, 1);
        return Result(0, 0);
    }
    void RememberPrevious() const {
        Field<unsigned>(owner_, 0x12c) = Field<unsigned>(owner_, 0x128);
        const unsigned selector = Field<unsigned>(owner_, 0x150);
        const unsigned previous = MusicRequestWord(selector, offsetof(MusicRequestSlot, selectedIndex));
        if (previous != ~0u)
            MusicRequestWord(selector, offsetof(MusicRequestSlot, previousIndex)) = previous;
    }
    unsigned FindWanted(unsigned wanted, int initialCount) const {
        unsigned answer = 0;
        bool found = false;
        if (initialCount > 0) {
            void* table = attrib::detail::licensedMusicStorage.first;
            unsigned index = 0;
            do {
                void* const entry = Field<void*>(table, index * 4u);
                if (Field<unsigned>(entry, 0x10) == wanted) {
                    MusicRequestWord(Field<unsigned>(owner_, 0x150),
                        offsetof(MusicRequestSlot, selectedIndex)) = index;
                    const unsigned chosenIndex = MusicRequestWord(Field<unsigned>(owner_, 0x150),
                        offsetof(MusicRequestSlot, selectedIndex));
                    void* const chosen = Field<void*>(table, chosenIndex * 4u);
                    answer = Field<unsigned>(chosen, 0x10);
                    const unsigned flags = Field<unsigned>(owner_, 0x114);
                    Field<unsigned>(owner_, 0x114) = flags & ~0x40u;
                    Field<unsigned>(owner_, 0x12c) = 0;
                    table = attrib::detail::licensedMusicStorage.first;
                    found = true;
                }
                // Native reloads the count before INC and the signed compare.
                const int count = Global<int>(::nfs::attrib::LicensedTrackCountAddress());
                ++index;
                if (__builtin_bit_cast(int, index) >= count) break;
            } while (true);
        }
        if (!found) {
            MusicRequestWord(Field<unsigned>(owner_, 0x150),
                        offsetof(MusicRequestSlot, selectedIndex)) = 0;
            auto& flag = MusicRequestWord(Field<unsigned>(owner_, 0x150),
                        offsetof(MusicRequestSlot, pendingMask));
            const unsigned previous = flag;
            flag = previous ^ 1u;
            answer = wanted;
        }
        return answer;
    }
    StageResult PickAutomatic() const {
        nfs::Named<PickBoundary>(&nfs::audio::AdvanceVoiceRequest_4f4cd0)(owner_);
        const unsigned index = MusicRequestWord(Field<unsigned>(owner_, 0x150),
                        offsetof(MusicRequestSlot, selectedIndex));
        if (index == ~0u) return Result(index, 1);
        void* const table = attrib::detail::licensedMusicStorage.first;
        void* const chosen = Field<void*>(table, index * 4u);
        const unsigned flags = Field<unsigned>(owner_, 0x114);
        const unsigned answer = Field<unsigned>(chosen, 0x10);
        Field<unsigned>(owner_, 0x114) = flags & ~0x40u;
        Field<unsigned>(owner_, 0x12c) = 0;
        return Result(answer, 0);
    }
    StageResult BeginPublication(unsigned answer) const {
        Field<unsigned>(owner_, 0x128) = answer;
        const unsigned band = Field<unsigned>(owner_, 0x13c);
        Field<unsigned>(owner_, 0x34) = 1;
        void* const voice = pathfinder_voices::Slot(band);
        if (voice != nullptr && Field<unsigned>(voice, 0x38) == 3) {
            const unsigned handle = Field<unsigned>(owner_, band * 0x74u + 0x4c);
            return Result(handle, 1);
        }
        return Result(band, 0);
    }
    unsigned FinishPublication(unsigned result) const {
        unsigned heldResult = result;
        asm volatile("" : "+r"(heldResult) : : "memory");
        unsigned selected = Field<unsigned>(owner_, 0x128);
        asm volatile("" : "+r"(selected) : : "memory");
        if (selected != Field<unsigned>(owner_, 0x12c)) {
            Field<unsigned char>(owner_, 0x118) = 1;
            Field<unsigned char>(owner_, 0x119) = 0;
        }
        return heldResult;
    }
private:
    SFXObj_PFEATrax* owner_;
    SelectionFrame& frame_;
};
__attribute__((noipa, force_align_arg_pointer)) StageResult NFS_THISCALL
PrepareSelection(SFXObj_PFEATrax* owner, SelectionFrame* frame, unsigned flags) {
    return TrackSelection(owner, *frame).Prepare(flags);
}
__attribute__((noipa, force_align_arg_pointer)) unsigned NFS_THISCALL
FindSelection(SFXObj_PFEATrax* owner, SelectionFrame* frame, unsigned wanted, int initialCount) {
    return TrackSelection(owner, *frame).FindWanted(wanted, initialCount);
}
__attribute__((noipa, force_align_arg_pointer)) StageResult NFS_THISCALL
PickSelection(SFXObj_PFEATrax* owner, SelectionFrame* frame) {
    return TrackSelection(owner, *frame).PickAutomatic();
}
__attribute__((noipa, force_align_arg_pointer)) StageResult NFS_THISCALL
PublishSelection(SFXObj_PFEATrax* owner, SelectionFrame* frame, unsigned answer) {
    return TrackSelection(owner, *frame).BeginPublication(answer);
}
__attribute__((noipa, force_align_arg_pointer)) void NFS_THISCALL
RememberSelection(SFXObj_PFEATrax* owner, SelectionFrame* frame) {
    TrackSelection(owner, *frame).RememberPrevious();
}
__attribute__((noipa, force_align_arg_pointer)) unsigned NFS_THISCALL
FinishSelection(SFXObj_PFEATrax* owner, SelectionFrame* frame, unsigned result) {
    return TrackSelection(owner, *frame).FinishPublication(result);
}
} // namespace
__attribute__((naked, noipa)) unsigned NFS_THISCALL
SFXObj_PFEATrax::SelectTarget(SFXObj_PFEATrax*, int) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 12\n\t.cfi_offset 6,-12\n\t"
        "mov %%ecx,%%esi\n\tmov 0x114(%%esi),%%eax\n\tpush %%edi\n\t"
        ".cfi_def_cfa_offset 16\n\t.cfi_offset 7,-16\n\t"
        "mov $0x800,%%edi\n\txor %%ebp,%%ebp\n\tmov %%esp,%%edx\n\t"
        "sub $32,%%esp\n\t.cfi_def_cfa_offset 48\n\tpush %%eax\n\t"
        ".cfi_def_cfa_offset 52\n\tpush %%edx\n\t.cfi_def_cfa_offset 56\n\t"
        "call %P0\n\t.cfi_def_cfa_offset 48\n\tadd $32,%%esp\n\t"
        ".cfi_def_cfa_offset 16\n\tcmp $2,%%edx\n\tje 5f\n\ttest %%edx,%%edx\n\tjne 4f\n\t"
        "push $0x0f000000\n\t.cfi_def_cfa_offset 20\n\tcall %P6\n\t"
        "add $4,%%esp\n\t.cfi_def_cfa_offset 16\n\tmov %%esp,%%edx\n\t"
        "sub $32,%%esp\n\t.cfi_def_cfa_offset 48\n\tpush %%edx\n\t"
        ".cfi_def_cfa_offset 52\n\tmov %%esi,%%ecx\n\tcall %P4\n\t"
        ".cfi_def_cfa_offset 48\n\tadd $32,%%esp\n\t.cfi_def_cfa_offset 16\n\t"
        "mov 0x10(%%esp),%%edi\n\txor %%eax,%%eax\n\ttest %%edi,%%edi\n\tje 1f\n\t"
        "mov " NFS_ASM_AT(data_008F42C4, +0x0, 0x008f42c4) ",%%edx\n\tpush %%ebx\n\t"
        ".cfi_def_cfa_offset 20\n\t.cfi_offset 3,-20\n\tlea 4(%%esp),%%eax\n\t"
        "sub $32,%%esp\n\t.cfi_def_cfa_offset 52\n\tpush %%edx\n\t"
        ".cfi_def_cfa_offset 56\n\tpush %%edi\n\t.cfi_def_cfa_offset 60\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 64\n\tmov %%esi,%%ecx\n\tcall %P1\n\t"
        ".cfi_def_cfa_offset 52\n\tadd $32,%%esp\n\t.cfi_def_cfa_offset 20\n\t"
        "pop %%ebx\n\t.cfi_def_cfa_offset 16\n\t.cfi_restore 3\n\tjmp 2f\n1:\n\t"
        "mov %%esp,%%edx\n\tsub $32,%%esp\n\t.cfi_def_cfa_offset 48\n\t"
        "push %%edx\n\t.cfi_def_cfa_offset 52\n\tmov %%esi,%%ecx\n\tcall %P2\n\t"
        ".cfi_def_cfa_offset 48\n\tadd $32,%%esp\n\t.cfi_def_cfa_offset 16\n\t"
        "test %%edx,%%edx\n\tjne 4f\n2:\n\tmov %%esp,%%edx\n\tsub $32,%%esp\n\t"
        ".cfi_def_cfa_offset 48\n\tpush %%eax\n\t.cfi_def_cfa_offset 52\n\t"
        "push %%edx\n\t.cfi_def_cfa_offset 56\n\tmov %%esi,%%ecx\n\tcall %P3\n\t"
        ".cfi_def_cfa_offset 48\n\tadd $32,%%esp\n\t.cfi_def_cfa_offset 16\n\t"
        "test %%edx,%%edx\n\tje 3f\n\tpush $0\n\t.cfi_def_cfa_offset 20\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 24\n\tcall %P[pause]"
        "\n\tadd $8,%%esp\n\t.cfi_def_cfa_offset 16\n3:\n\tmov %%esp,%%edx\n\t"
        "sub $32,%%esp\n\t.cfi_def_cfa_offset 48\n\tpush %%eax\n\t"
        ".cfi_def_cfa_offset 52\n\tpush %%edx\n\t.cfi_def_cfa_offset 56\n\t"
        "mov %%esi,%%ecx\n\tcall %P5\n\t.cfi_def_cfa_offset 48\n\tadd $32,%%esp\n\t"
        ".cfi_def_cfa_offset 16\n4:\n\t.cfi_remember_state\n\tpop %%edi\n\t"
        ".cfi_def_cfa_offset 12\n\t.cfi_restore 7\n\tpop %%esi\n\t"
        ".cfi_def_cfa_offset 8\n\t.cfi_restore 6\n\tpop %%ebp\n\t"
        ".cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret $4\n5:\n\t.cfi_restore_state\n\t"
        "push %%eax\n\t.cfi_def_cfa_offset 20\n\tcall %P[stop]"
        "\n\tadd $4,%%esp\n\t.cfi_def_cfa_offset 16\n\tpop %%edi\n\t"
        ".cfi_def_cfa_offset 12\n\t.cfi_restore 7\n\tmovl $0,0x13c(%%esi)\n\t"
        "pop %%esi\n\t.cfi_def_cfa_offset 8\n\t.cfi_restore 6\n\tpop %%ebp\n\t"
        ".cfi_def_cfa_offset 4\n\t.cfi_restore 5\n\tret $4"
        :: "i"(&PrepareSelection), "i"(&FindSelection), "i"(&PickSelection),
           "i"(&PublishSelection), "i"(&RememberSelection), "i"(&FinishSelection),
           "i"(&SoundTrackCommands::ClearEvents),
           [pause] "i"(&AudioGroupRegistry::SetTracksPaused),
           [stop] "i"(&AudioGroupRegistry::StopTracks));
    __builtin_unreachable();
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004f6c80, nfs::audio::SFXObj_PFEATrax::SelectTarget);
NFS_DIAGNOSTIC_CODE(0x004f6c80, nfs::audio::SFXObj_PFEATrax::SelectTarget);
