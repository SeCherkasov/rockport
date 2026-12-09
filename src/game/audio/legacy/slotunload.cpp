#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/streams/stream_header_parser.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int CheckSlot_823e53(int index);
}  // namespace nfs::audio



// 0x0081F86B: unload one slot of the registry at 0x009C21F8, or every slot
// when the index is -1.
//
// The registry is eight bytes to the entry -- a pointer at +0x00 and a byte at
// +0x04 that says the slot is taken -- and the number of slots is the word at
// 0x009C2044. 0x008222A1 is what fills a slot in (`mov [esi],edi;
// mov BYTE PTR [esi+0x4],0x1`), and it also writes this very address into
// 0x009C21E4, so the library knows how to undo what it just did.
//
// Three answers: -10 when the library is down, -8 when the index does not
// name a taken slot, 0 otherwise. The -8 is flatter than what it is told:
// 0x00823E53 separates "no such index" (-8) from "the slot's byte is not
// clear" (-18, `neg al; sbb eax,eax; and eax,0xffffffee`), and this body
// throws that apart away -- it tests the answer against zero and pushes its
// own -8.
//
// Between the lock and the unlock it does three things. It stops every channel
// of the table at 0x009C21F4 whose owner word (+0x12, signed) names this slot;
// it walks the record the slot points at, entry by entry, and drains each
// entry's pending events through 0x00822240; and it clears the slot.
//
// Every count in the body is re-read on every turn, and that is not thrift on
// the original's part: the recursion at 0x0081F89B runs this whole body for
// each slot in turn, 0x0081F39D stops channels, and 0x00822240 drains objects
// -- all three are free to change what they are counted over.
//
// The database glues 0x0081F98A onto the end of this body. That is a separate
// function: this one ends on the `ret` at 0x0081F989.


namespace nfs::audio {
}  // namespace nfs::audio

namespace nfs::audio {


namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The block 0x00823E83 fills in. The size is the callee's: it takes the block
// as its second stack word (the frame is displaced -- `lea ebp,[esp-0x70]`, so
// the arguments sit at [ebp+0x78] and [ebp+0x7C]) and writes as far out as
// [esi+0xC8], which is 0xCC bytes. The same 0xCC shows in this frame too: the
// `sub esp,0xd8` leaves twelve bytes of locals above the block at [ebp-0xD8].
constexpr unsigned kEventBlockSize = 0xccu;

// 0x00823E53, cdecl, one word: 0 when the index names a taken slot, -8 when it
// names nothing, -18 when the slot's byte is not clear. Not ours.
using ValidateFn = int(int index);


// The lock pair around everything the library touches; neither is ours.
using LockFn = int ();
using UnlockFn = int();

}  // namespace

// Outside the unnamed namespace on purpose: a replacement declared there
// carries no external symbol at all, and `make abi` reports it missing from
// the module.
int UnloadSlot_81f86b(int index) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }

    if (index == -1) {
        // 0x0081F88C. The first test is a 16-bit unsigned one against si=0 and
        // the rest are 32-bit signed against the widened word; both say the
        // same thing, because the word is widened without sign.
        int slot = 0;
        while (slot < static_cast<int>(Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.entryCount)))) {
            UnloadSlot_81f86b(slot);
            ++slot;
        }
        return 0;
    }

    if (::nfs::Named<ValidateFn>(&::nfs::audio::CheckSlot_823e53)(index) != 0) {
        return -8;
    }

    ::nfs::audio::AudioLibraryMutex::Enter();

    const unsigned place = static_cast<unsigned>(index) * 8u;
    void* const record = At<void*>(Global<void*>(NFS_AT(bss_009C21F8)), place);

    // Every channel whose owner names this slot is stopped. The table base and
    // the count are both re-read on every turn.
    int channel = 0;
    unsigned offset = 0;
    while (channel < static_cast<int>(Global<short>(NFS_ADDR(AudioCallbackState().library.voiceCount)))) {
        void* const entry = static_cast<unsigned char*>(
                                Global<void*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()))) + offset;
        if (static_cast<int>(At<short>(entry, 0x12)) == index) {
            VoiceDescriptionTable::StopGroup(At<int>(entry, 0x0));
        }
        ++channel;
        offset += 0x90u;
    }

    // Then the record's own entries. The word at +0x06 is how many there are,
    // and it too is re-read every turn.
    int which = 0;
    while (which < static_cast<int>(At<unsigned short>(record, 0x6))) {
        void* const found = ::nfs::audio::MessageBankLayout::RelativeEntry(record, which);
        if (found != nullptr) {
            unsigned char* cursor = static_cast<unsigned char*>(found) + 4;
            unsigned char block[kEventBlockSize];
            int more;
            do {
                more = StreamHeaderParser::Parse(&cursor, block);
                VoiceGroupPlayback::FlushPendingBankEvents(block, -1, 2);
            } while (more != 0);
        }
        ++which;
    }

    // The slot itself. The registry base is read again for each of the two
    // stores, exactly as the original reads it on 0x0081F96B and 0x0081F974.
    At<void*>(Global<void*>(NFS_AT(bss_009C21F8)), place) = nullptr;
    At<unsigned char>(Global<void*>(NFS_AT(bss_009C21F8)), place + 4u) = 0u;
    ::nfs::audio::AudioLibraryMutex::Leave();
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081f86b, nfs::audio::UnloadSlot_81f86b);
NFS_DIAGNOSTIC_CODE(0x0081f86b, nfs::audio::UnloadSlot_81f86b);
