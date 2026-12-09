#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/banks/audio_module_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x0081AD4D, 792 bytes, cdecl -- the body opens on `mov al,ds:0x9C1AC8` and
// ends on `pop ebx; ret`, so nothing is cleaned and no frame slot is read: it
// takes no arguments. The answer is not one either -- the only caller that goes
// on to use eax, 0x0081B169, overwrites it two instructions later.
//
// It is one step of a ten-state loader driven by the byte at 0x009C1AC8, and it
// re-registers itself as its own continuation at the end (0x0081B050 pushes
// 0x0081AD4D, its own address, to 0x0081BA76). Every state that finishes writes
// the next number into 0x009C1AC8 and falls straight into that state's body,
// which is why the chain of `cmp al,N` reads bottom-up as one `switch` with
// fall-through rather than ten separate branches. Two states skip a state
// outright -- 3 goes to 5 and 5 goes to 7 when there is nothing to fetch --
// and those are the only two jumps that are not a fall-through.
//
// The states:
//   0 -- ask the transfer at 0x009C1AD8 whether it is done. Done: take its
//        answer as the handle at 0x009C1AE4 and start a 0x5C-byte read of the
//        header into 0x009C1AF4. Still running (answer zero): come back later.
//        Failed (anything else): mark 0x009C1AC0 with 0xED and give up.
//   1 -- header read: hand the header's `+0x18` to the allocator at 0x009C1AE0
//        and start a read of that many bytes into what comes back. The block
//        that comes back becomes the record at 0x009C1AB8, replacing the header
//        buffer that was put there a moment earlier (0x0081AE25).
//   2 -- collect that read.
//   3 -- with the record's `+0x20` set, probe it through 0x0081F9B6 and keep
//        the answer at 0x009C1ABC; with nothing there, go straight to 5.
//   4 -- wait for the probe (0x0081F9BE); a non-positive answer means come back
//        later.
//   5, 6 -- the same pair again for the record's `+0x28`, kept at 0x009C1ACC.
//   7 -- start the read of the record's body: `+0x30` into the file, `+0x14`
//        less `+0x30` bytes.
//   8 -- collect it, close the handle through 0x00862AE7, bind the module with
//        0x0081AB36, write the two probe answers and 0x009C1AE8 into the
//        record's `+0x40`, `+0x44` and `+0x3C`, and release the two scratch
//        records.
//   9 -- collect the close, unregister the continuation and clear 0x009C1BF3.
//
// 0x0081F9B6 and 0x0081F9BE are both `push -15; pop eax; ret` in the retail
// build, so states 4 and 6 always come back later and states 3 and 5 always
// record -15. That is what the image does; it is transcribed, not corrected.
//
// The give-up path of state 0 jumps to 0x0081AD14, which the base counts as
// part of 0x0081AB36. It is not: 0x0081AB36's own `ret` stands at 0x0081AD13,
// one byte above it, and nothing else reaches 0x0081AD14. It is a tail shared
// between that function and this one, and since 0x0081AB36 is already ours the
// jump cannot be written as a jump; the six instructions are written out below.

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

// 0x00862AB1 and 0x00862AD5 are thunks -- `push ebp; mov ebp,esp; pop ebp` and
// a jump to 0x00862BDA and 0x00862C07. Both cdecl, one stack word. Not
// restored.
using PollFn = int(unsigned transfer);
using TakeFn = unsigned(unsigned transfer);

// 0x00862AF0, a thunk to 0x00862C2B, cdecl. Six stack words at all three call
// sites: the handle, the offset into the file, the buffer, the length, the
// value at 0x009C1AD0 and a zero. Not restored.
using ReadFn = unsigned(unsigned handle, unsigned offset, void* buffer,
                        unsigned length, unsigned owner, int zero);

// 0x00862AE7, a thunk to 0x00862C22, cdecl, three stack words. Not restored.
using CloseFn = unsigned(unsigned handle, unsigned owner, int zero);

// 0x0081F9B6 and 0x0081F9BE. Both are `push 0xFFFFFFF1; pop eax; ret` in the
// retail build. Five stack words and none. Not restored.
using ProbeFn = int(unsigned first, unsigned where, void* header,
                    unsigned scratch, unsigned allocator);
using PumpFn = int();

// 0x0081BCCB and 0x0081BCD9: the pair that steps the depth at 0x009C2189 and
// calls through the two import slots at 0x0090BCE8 and 0x0090BCEC. Both cdecl
// and neither takes anything. Not restored.
using GuardFn = int ();

// 0x0081EAE9, bare `ret`, cdecl, one stack word. Ours as
// nfs::audio::RemoveRecord_81eae9, hence CodeAt.

// 0x0081BA76, bare `ret`, cdecl, one stack word. Ours as
// nfs::audio::SoundCallbackRegistry::Remove; call the registry directly.

// The allocator whose address stands in 0x009C1AE0, one stack word.
using AllocateFn = void*(unsigned bytes);

// 0x0081AD14: the tail 0x0081AB36 and this body share.
void FinishAndUnregister() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::audio::AudioRecordArena::Release(NFS_OBJ(bss_009C1AF0));
    if (NFS_OBJ(bss_009C1AEC) != nullptr) {
        ::nfs::audio::AudioRecordArena::Release(
            reinterpret_cast<unsigned>(NFS_OBJ(bss_009C1AEC)));
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    ::nfs::audio::SoundCallbackRegistry::Remove(
        CodeAddress<SoundCallbackRegistry::Callback*>(0x0081ad4du));
    NFS_OBJ(bss_009C1BF3) = 0;
}

}  // namespace

void AdvanceModuleLoad_81ad4d() {
    int status = 0;
    void* record = nullptr;
    void* block = nullptr;
    unsigned where = 0;

    switch (Global<unsigned char>(NFS_AT(bss_009C1AC8))) {
    case 0:
        // 0x0081AD59.
        status = ::nfs::CodeAt<PollFn>(0x00862ab1u)(
            NFS_OBJ(bss_009C1AD8));
        if (status != 1) {
            if (status == 0) {
                return;
            }
            ::nfs::CodeAt<TakeFn>(0x00862ad5u)(
                NFS_OBJ(bss_009C1AD8));
            Global<unsigned char>(NFS_AT(bss_009C1AC0)) = 0xed;
            FinishAndUnregister();
            return;
        }
        Global<unsigned>(NFS_AT(bss_009C1AE4)) =
            ::nfs::CodeAt<TakeFn>(0x00862ad5u)(
                NFS_OBJ(bss_009C1AD8));
        NFS_OBJ(bss_009C1AD8) = ::nfs::CodeAt<ReadFn>(0x00862af0u)(
            Global<unsigned>(NFS_AT(bss_009C1AE4)), NFS_OBJ(bss_009C1ADC),
            NFS_OBJ(bss_009C1AF4), 0x5c,
            NFS_OBJ(bss_009C1AD0), 0);
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 1;
        [[fallthrough]];

    case 1:
        // 0x0081ADCB.
        if (::nfs::CodeAt<PollFn>(0x00862ab1u)(
                NFS_OBJ(bss_009C1AD8)) != 1) {
            return;
        }
        ::nfs::CodeAt<TakeFn>(0x00862ad5u)(NFS_OBJ(bss_009C1AD8));
        NFS_OBJ(bss_009C1AB8) = NFS_OBJ(bss_009C1AF4);
        block = Global<AllocateFn*>(NFS_AT(bss_009C1AE0))(
            At<unsigned>(NFS_OBJ(bss_009C1AB8), 0x18));
        NFS_OBJ(bss_009C1AD8) = ::nfs::CodeAt<ReadFn>(0x00862af0u)(
            Global<unsigned>(NFS_AT(bss_009C1AE4)), NFS_OBJ(bss_009C1ADC), block,
            At<unsigned>(NFS_OBJ(bss_009C1AB8), 0x18),
            NFS_OBJ(bss_009C1AD0), 0);
        NFS_OBJ(bss_009C1AB8) = block;
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 2;
        [[fallthrough]];

    case 2:
        // 0x0081AE3E.
        if (::nfs::CodeAt<PollFn>(0x00862ab1u)(
                NFS_OBJ(bss_009C1AD8)) != 1) {
            return;
        }
        ::nfs::CodeAt<TakeFn>(0x00862ad5u)(NFS_OBJ(bss_009C1AD8));
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 3;
        [[fallthrough]];

    case 3:
        // 0x0081AE6C.
        record = NFS_OBJ(bss_009C1AB8);
        where = At<unsigned>(record, 0x20);
        if (where == 0u) {
            Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 5;
            goto stateFive;
        }
        NFS_OBJ(bss_009C1ABC) =
            static_cast<unsigned>(::nfs::CodeAt<ProbeFn>(0x0081f9b6u)(
                NFS_OBJ(bss_009C1AF0),
                where + NFS_OBJ(bss_009C1ADC),
                NFS_OBJ(bss_009C1AF4), NFS_OBJ(bss_009C1AC4),
                Global<unsigned>(NFS_AT(bss_009C1AE0))));
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 4;
        [[fallthrough]];

    case 4:
        // 0x0081AEBA.
        if (::nfs::CodeAt<PumpFn>(0x0081f9beu)() <= 0) {
            return;
        }
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 5;
        [[fallthrough]];

    case 5:
    stateFive:
        // 0x0081AED4.
        record = NFS_OBJ(bss_009C1AB8);
        where = At<unsigned>(record, 0x28);
        if (where == 0u) {
            Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 7;
            goto stateSeven;
        }
        NFS_OBJ(bss_009C1ACC) =
            static_cast<unsigned>(::nfs::CodeAt<ProbeFn>(0x0081f9b6u)(
                NFS_OBJ(bss_009C1AF0),
                where + NFS_OBJ(bss_009C1ADC),
                NFS_OBJ(bss_009C1AF4), NFS_OBJ(bss_009C1AC4),
                Global<unsigned>(NFS_AT(bss_009C1AE0))));
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 6;
        [[fallthrough]];

    case 6:
        // 0x0081AF22.
        if (::nfs::CodeAt<PumpFn>(0x0081f9beu)() <= 0) {
            return;
        }
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 7;
        [[fallthrough]];

    case 7:
    stateSeven:
        // 0x0081AF3C.
        record = NFS_OBJ(bss_009C1AB8);
        where = At<unsigned>(record, 0x30);
        NFS_OBJ(bss_009C1AD8) = ::nfs::CodeAt<ReadFn>(0x00862af0u)(
            Global<unsigned>(NFS_AT(bss_009C1AE4)),
            where + NFS_OBJ(bss_009C1ADC),
            NFS_OBJ(bss_009C1AF4),
            At<unsigned>(record, 0x14) - where,
            NFS_OBJ(bss_009C1AD0), 0);
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 8;
        [[fallthrough]];

    case 8:
        // 0x0081AF81.
        if (::nfs::CodeAt<PollFn>(0x00862ab1u)(
                NFS_OBJ(bss_009C1AD8)) != 1) {
            return;
        }
        ::nfs::CodeAt<TakeFn>(0x00862ad5u)(NFS_OBJ(bss_009C1AD8));
        NFS_OBJ(bss_009C1AD8) = ::nfs::CodeAt<CloseFn>(0x00862ae7u)(
            Global<unsigned>(NFS_AT(bss_009C1AE4)), NFS_OBJ(bss_009C1AD0), 0);
        ::nfs::audio::AudioLibraryMutex::Enter();
        ::nfs::audio::AudioModuleRegistry::Bind(
            NFS_OBJ(bss_009C1AB8), NFS_OBJ(bss_009C1AF4),
            static_cast<const char*>(NFS_OBJ(bss_009C1AEC)),
            static_cast<int>(NFS_OBJ(bss_009C1AD4)));
        At<unsigned>(NFS_OBJ(bss_009C1AB8), 0x40) =
            NFS_OBJ(bss_009C1ABC);
        At<unsigned>(NFS_OBJ(bss_009C1AB8), 0x44) =
            NFS_OBJ(bss_009C1ACC);
        At<unsigned>(NFS_OBJ(bss_009C1AB8), 0x3c) =
            NFS_OBJ(bss_009C1AE8);
        ::nfs::audio::AudioRecordArena::Release(
            NFS_OBJ(bss_009C1AF0));
        if (NFS_OBJ(bss_009C1AEC) != nullptr) {
            ::nfs::audio::AudioRecordArena::Release(
                reinterpret_cast<unsigned>(NFS_OBJ(bss_009C1AEC)));
        }
        ::nfs::audio::AudioLibraryMutex::Leave();
        Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 9;
        [[fallthrough]];

    case 9:
        // 0x0081B034.
        if (::nfs::CodeAt<PollFn>(0x00862ab1u)(
                NFS_OBJ(bss_009C1AD8)) != 1) {
            return;
        }
        ::nfs::CodeAt<TakeFn>(0x00862ad5u)(NFS_OBJ(bss_009C1AD8));
        ::nfs::audio::SoundCallbackRegistry::Remove(
            CodeAddress<SoundCallbackRegistry::Callback*>(0x0081ad4du));
        NFS_OBJ(bss_009C1BF3) = 0;
        return;

    default:
        return;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081ad4d, nfs::audio::AdvanceModuleLoad_81ad4d);
NFS_DIAGNOSTIC_CODE(0x0081ad4d, nfs::audio::AdvanceModuleLoad_81ad4d);
