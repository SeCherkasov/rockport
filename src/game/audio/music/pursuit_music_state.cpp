#include "game/audio/music/pursuit_music_state.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/music/pursuit_music_stream_state.h"
#include "game/audio/music/pursuit_music_plan.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/music/pursuit_state_envelope.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = PursuitMusicState::Word;
volatile Word& WordAt(void* object, Word offset) {
    // Both address arithmetic and the record-index product wrap at 32 bits.
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<Word>(object) + offset);
}
volatile Word& GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
void* Pointer(Word value) { return reinterpret_cast<void*>(value); }

class PursuitTurn {
public:
    explicit PursuitTurn(SFXObj_PFEATrax* owner) : owner_(owner) {}

    Word Flags() const { return WordAt(owner_, 0x114); }
    Word Mode() const {
        const Word index = WordAt(owner_, 0x13c);
        return WordAt(owner_, index * 0x74u + 0x60u);
    }
    void RotateIdentifier(Word flags, Word external) const {
        if ((flags & 0x10u) == 0) return;
        void* const world = Pointer(GlobalWord(NFS_AT(bss_00911FA8)));
        if (WordAt(world, 0x70) == 1 || (flags & 2u) != 0 || external != 0) return;

        const Word next = (WordAt(owner_, 0x144) + 1u) & 3u;
        WordAt(owner_, 0x144) = next;
        volatile auto& selector = pathfinder_voices::PursuitMusicSelector();
        selector = next;
        const Word value = WordAt(owner_, 0x144) + 1u;
        const Word sink = WordAt(owner_, 0x4c);
        AudioGroupRegistry::SetNamedValue(sink,
            reinterpret_cast<const char*>(NFS_AT(rdata_00896E94)), value);
        // The callback can replace the flags; clear only the fresh rotate bit.
        WordAt(owner_, 0x114) = WordAt(owner_, 0x114) & 0xffffffefu;
    }
    Word PublishWeights(bool armed) const {
        if (!armed) return SetWeights(0, 0, 0);
        const Word selector = WordAt(owner_, 0x148);
        if (selector > 3u) return selector;
        if (selector == 0) return SetWeights(0x7fff, 0, 0);
        if (selector == 2) return SetWeights(0, 0, 0x7fff);
        return SetWeights(0, 0x7fff, 0);
    }
    Word PlanOrStep(volatile Word& actualStep) const {
        const Word plan = WordAt(owner_, 0x150);
        // Native loads its original S+4 here, then holds it across either call.
        const Word heldStep = actualStep;
        if (plan == 0xffffffffu && PlansAreIdle()) {
            const int selected = PursuitMusicPlan::Select(owner_);
            WordAt(owner_, 0x150) = static_cast<Word>(selected);
        } else {
            PursuitMusicStreamState::Advance(owner_, heldStep);
        }
        return static_cast<Word>(PursuitStateEnvelope::Update(owner_, heldStep));
    }
private:
    Word SetWeights(Word first, Word second, Word third) const {
        void* const firstBlock = Pointer(WordAt(owner_, 0x0c));
        WordAt(firstBlock, 0x18) = first;
        // Each publication reloads the block: an earlier store may alias it.
        const Word secondBlock = WordAt(owner_, 0x0c);
        WordAt(Pointer(secondBlock), 0x1c) = second;
        void* const thirdBlock = Pointer(WordAt(owner_, 0x0c));
        WordAt(thirdBlock, 0x20) = third;
        // The native early-exit EAX is the second block, not the last store.
        return secondBlock;
    }
    static bool PlansAreIdle() {
        return GlobalWord(NFS_AT(bss_00911EF4)) == 0 &&
            GlobalWord(NFS_AT(bss_00911EF8)) == 0 &&
            GlobalWord(NFS_AT(bss_00911F00)) == 0 &&
            GlobalWord(NFS_AT(bss_00911EFC)) == 0 &&
            GlobalWord(NFS_AT(bss_00911F10)) == 0;
    }
    SFXObj_PFEATrax* owner_;
};
static_assert(sizeof(Word) == 4);
static_assert(offsetof(SFXObj_PFEATrax, field_c) == 0x0c);
static_assert(offsetof(SFXObj_PFEATrax, field_4c) == 0x4c);
static_assert(offsetof(SFXObj_PFEATrax, field_114) == 0x114);
static_assert(offsetof(SFXObj_PFEATrax, field_13c) == 0x13c);
static_assert(offsetof(SFXObj_PFEATrax, field_144) == 0x144);
static_assert(offsetof(SFXObj_PFEATrax, field_148) == 0x148);
static_assert(offsetof(SFXObj_PFEATrax, field_150) == 0x150);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned PursuitMusicState::UpdateIncoming(SFXObj_PFEATrax* owner,
                                          volatile Word* stepBits) {
    const PursuitTurn turn(owner);
    const Word flags = turn.Flags();
    const Word external = flags & 0x800u;
    bool armed = false;
    if (external == 0) {
        const Word mode = turn.Mode();
        armed = mode == 5 || mode == 6 || mode == 2;
    }
    const Word modeAgain = turn.Mode();
    if (modeAgain == 3 && external == 0) return 0;

    turn.RotateIdentifier(flags, external);
    const Word weightReply = turn.PublishWeights(armed);
    if (GlobalWord(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0) return weightReply;
    const Word freshFlags = turn.Flags();
    if ((freshFlags & 0x2000u) != 0) return freshFlags;
    return turn.PlanOrStep(*stepBits);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL PursuitMusicState::Update(SFXObj_PFEATrax*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PursuitMusicState::UpdateIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004e79a0, nfs::audio::PursuitMusicState::Update);
NFS_DIAGNOSTIC_CODE(0x004e79a0, nfs::audio::PursuitMusicState::Update);
