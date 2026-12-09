#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/streams/sound_header_decoder.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int CheckSlot_823e53(int index);
}  // namespace nfs::audio



// Reading a sound header out of a loaded bank of the sound library: the
// bank table at the pointer 0x009C21F8 (eight bytes a bank, the bank's
// block at +0), SoundHeaderDecoder::Decode under the
// library lock (audio/librarylock.cpp). Called from 0x0082A7A1.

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

}  // namespace

// 0x00823E53: the state of bank `bank` -- below zero when it is not
// usable. Cdecl, one word.
using BankState6fFn = int(int bank);
// 0x00823E2D (MessageBankLayout::RelativeEntry): the entry of a block, or null. Cdecl, two
// words.
// 0x0081BCCB / 0x0081BCD9: enter and leave the library lock, cdecl.
using Lock6fFn = int();
// 0x0081EAE9 (RemoveRecord_81eae9): cdecl, one word.

// 0x00862FBB, 162 bytes. With the library not up (byte 0x009C2188 clear)
// the answer is -10. A bank whose state (0x00823E53) is negative, or an
// entry the bank's block does not hold, answers -8. Otherwise, under the
// library lock, the header of the entry is parsed into `format`,
// `stream` and `layout` with the bank's block as the base (the table
// pointer read again after the lock is taken); then for each of the
// format's channels (the byte +2, read again every turn) a record key
// held in the stream's word +0x18 + 4i is removed (0x0081EAE9) and that
// word and the one 0x18 bytes past it cleared. Answers 0. Cdecl, five
// words, `ret`.
int ReadHeader_862fbb(int bank, int entry, unsigned char* format,
                      unsigned char* stream, void* layout) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    if (::nfs::Named<BankState6fFn>(&::nfs::audio::CheckSlot_823e53)(bank) < 0) {
        return -8;
    }
    const unsigned slot = static_cast<unsigned>(bank) << 3;
    void* const data = ::nfs::audio::MessageBankLayout::RelativeEntry(
        At<void*>(Global<unsigned char*>(NFS_AT(bss_009C21F8)), slot), entry);
    if (data == nullptr) {
        return -8;
    }
    ::nfs::audio::AudioLibraryMutex::Enter();
    SoundHeaderDecoder::Decode(
        reinterpret_cast<unsigned>(At<void*>(Global<unsigned char*>(NFS_AT(bss_009C21F8)), slot)), data, format,
        stream, layout, nullptr);
    if (format[2] != 0) {
        unsigned* key = &At<unsigned>(stream, 0x18);
        int i = 0;
        do {
            if (*key != 0u) {
                ::nfs::audio::AudioRecordArena::Release(*key);
                key[0] = 0u;
                key[6] = 0u;
            }
            ++i;
            ++key;
        } while (i < static_cast<int>(format[2]));
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00862fbb, nfs::audio::ReadHeader_862fbb);
NFS_DIAGNOSTIC_CODE(0x00862fbb, nfs::audio::ReadHeader_862fbb);
