#include "game/sim/interface_list_storage.h"
#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"
#include "core/original_data/shared/objects.h"

// PickPair, zSpeech.obj.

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

}  // namespace

// ---------------------------------------------------------------------------
// 0x00704E70 -- thiscall, bare `ret`; its only caller, SoundAI::SyncPursuit
// (0x00720850), reads nothing back. Keeps the pair of targets at +0x130 and
// +0x134 against the table at 0x0092FD2C (count at 0x0092FD34).
//
// Two flags are taken first: the first slot holds and still answers +0x8C
// (kept in bx), the second slot holds and no longer answers it (the word at
// [esp+0x8]). The walk runs only while the first flag is down; a candidate
// answering +0x8C fills the first slot, any other fills the second, and each
// flag goes up the moment its slot is claimed -- even when the candidate is
// the one already held. Both table words are re-read at each turn.
//
// The members at +0x2C and +0x38 are embedded objects with their own vtable
// (`lea ecx,[esi+0x2C]`): slot +0xC of +0x38 is asked first, and +0xC or +0x8
// of +0x2C is used as it answers. All three are thiscall, `ret 0x4`, al.
using AskObjectFn = unsigned char NFS_THISCALL(void* self);
using TakeObjectFn = unsigned char NFS_THISCALL(void* self, void* target);

void NFS_THISCALL PickPair_704e70(void* self) {
    auto* const soundai = static_cast<::nfs::audio::SoundAI*>(self);
    void* const watched = static_cast<unsigned char*>(self) + 0x38;
    void* const owned = static_cast<unsigned char*>(self) + 0x2c;
    void* const first = soundai->field_130;
    bool firstSet =
        first != nullptr && Slot<AskObjectFn>(first, 0x8c)(first) != 0;
    void* const second = soundai->field_134;
    bool secondSet =
        second != nullptr && Slot<AskObjectFn>(second, 0x8c)(second) == 0;
    const unsigned count = NFS_OBJ(pursuitParticipantRegistry, .count);
    if (count != 0 && !firstSet) {
        void** cursor = Global<void**>(NFS_AT(pursuitParticipantRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
        if (cursor != cursor + count) {
            do {
                void* const target = *cursor;
                if (Slot<AskObjectFn>(target, 0x8c)(target) != 0 &&
                    !firstSet) {
                    void* const current = soundai->field_130;
                    firstSet = true;
                    if (current != target) {
                        ++soundai->field_158;
                        if (current == nullptr) {
                            soundai->field_228 =
                                Global<unsigned>(NFS_AT(publishedWorldClockTicks));
                        } else {
                            if (Slot<TakeObjectFn>(watched, 0xc)(watched,
                                                                 current))
                                Slot<TakeObjectFn>(owned, 0xc)(
                                    owned, soundai->field_130);
                            soundai->field_130 = nullptr;
                        }
                        if (!Slot<TakeObjectFn>(watched, 0xc)(watched,
                                                              target))
                            Slot<TakeObjectFn>(owned, 0x8)(owned, target);
                        soundai->field_130 = target;
                    }
                } else if (!secondSet) {
                    void* const current = soundai->field_134;
                    secondSet = true;
                    if (current != target) {
                        if (current != nullptr) {
                            if (Slot<TakeObjectFn>(watched, 0xc)(watched,
                                                                 current))
                                Slot<TakeObjectFn>(owned, 0xc)(
                                    owned, soundai->field_134);
                            soundai->field_134 = nullptr;
                        }
                        // 0x00704FD6 tests the answer of +0x8 and stores
                        // the target on both of its edges.
                        if (!Slot<TakeObjectFn>(watched, 0xc)(watched,
                                                              target))
                            Slot<TakeObjectFn>(owned, 0x8)(owned, target);
                        soundai->field_134 = target;
                    }
                }
                ++cursor;
            } while (cursor != Global<void**>(NFS_AT(pursuitParticipantRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data))) +
                                   NFS_OBJ(pursuitParticipantRegistry, .count));
        }
    }
    if (!firstSet) {
        soundai->field_130 = nullptr;
        soundai->field_228 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        soundai->field_1d4 = 2;
    }
    if (!secondSet) {
        const int phase = soundai->field_1d4;
        soundai->field_134 = nullptr;
        if (phase == 3 && soundai->field_130 == nullptr)
            soundai->field_1d4 = 2;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00704e70, nfs::audio::PickPair_704e70);
NFS_DIAGNOSTIC_CODE(0x00704e70, nfs::audio::PickPair_704e70);
