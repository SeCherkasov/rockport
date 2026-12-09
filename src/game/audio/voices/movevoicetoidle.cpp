#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/formats/packed_integer.h"
#include "game/audio/voices/voice_player_playback.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/memory/byte_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void SetCell_822ea5(int row, int column, float value);
}  // namespace nfs::audio
namespace nfs::math {
}  // namespace nfs::math




namespace nfs::audio {

int ValidateHandle_81f7cb(int handle);
void ZeroFill_822050(void*, int);

}  // namespace nfs::audio


namespace nfs::sweep11 {


}  // namespace nfs::sweep11

namespace nfs::sweep16 {

using nfs::CodeAt;
using nfs::OriginalAt;
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The 0x90-byte record `index` of the table behind 0x009C21F4. The base is
// re-read on every call because the original re-reads it: a call made in the
// middle of one of these loops can replace the whole table.
unsigned char* Record(int index) {
    return Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + index * 0x90;
}

// The five seats below answer in eax; the named seats drop it.
using Answer81bcd9Fn = int();
using Answer821a5dFn = unsigned();

}  // namespace

// Forward declarations: the original's own call graph runs both ways through
// this file, and the order below is the order of the addresses, not of the
// calls.
int SwapVoiceBuffer_8221d3(void* fresh, int index);

// ---------------------------------------------------------------------------
// Streams and voices
// ---------------------------------------------------------------------------






// 0x008221D3. A voice buffer moves to new room: the size comes from the entry
// itself, the bytes are copied, and the table pointer is re-read before the new
// address is stored -- the copy can have moved the table.
int SwapVoiceBuffer_8221d3(void* fresh, int index) {
    if (Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    const int size = nfs::audio::VoiceDescriptionTable::DataBytes(index);
    if (size < 0) {
        return size;
    }
    void** const table = reinterpret_cast<void**>(Global<void*>(NFS_AT(bss_009C21F8)));
    ::nfs::memory::Copy(fresh, table[index * 2], static_cast<unsigned>(size));
    reinterpret_cast<void**>(Global<void*>(NFS_AT(bss_009C21F8)))[index * 2] = fresh;
    return 0;
}


// 0x0082235B. One record's level, in -127..127 and scaled by its own float at
// +0x48, spread over the channels with the per-channel weights that live at
// 0x009C2014 in 0x88-byte rows.
void BroadcastLevel_82235b(int index) {
    unsigned char* const record = Record(index);
    const unsigned char* const weights =
        Global<unsigned char*>(NFS_AT(bss_009C2014)) + index * 0x88;
    const float level = static_cast<float>(At<signed char>(record, 0x5f)) *
                        At<float>(record, 0x48) * NFS_OBJ(earlySharedFloatOneOver127);
    const int channels = NFS_OBJ(bss_009C1FD8, .field_00);
    for (int i = 0; i < channels; ++i) {
        ::nfs::Named<void(int, int, float)>(&::nfs::audio::SetCell_822ea5)(
            index, i,
            level * *reinterpret_cast<const float*>(weights + i * 4));
    }
}






// ---------------------------------------------------------------------------
// Node lists
// ---------------------------------------------------------------------------

// 0x00824540. A node taken out of a list linked through +8. Removing the head
// does not touch the back-pointer at +0x10 of what follows, and removing from
// the middle does; that asymmetry is the original's.
void ListRemove_824540(void** head, void* node) {
    void* walk = *head;
    if (node == walk) {
        *head = At<void*>(walk, 8);
        return;
    }
    while (At<void*>(walk, 8) != nullptr) {
        void* const next = At<void*>(walk, 8);
        if (next == node) {
            break;
        }
        walk = next;
    }
    void* const found = At<void*>(walk, 8);
    if (found == nullptr || found != node) {
        return;
    }
    void* const after = At<void*>(found, 8);
    if (after != nullptr) {
        At<void*>(after, 0x10) = walk;
    }
    At<void*>(walk, 8) = At<void*>(At<void*>(walk, 8), 8);
}


}  // namespace nfs::sweep16

NFS_BIND_CODE(0x008221d3, nfs::sweep16::SwapVoiceBuffer_8221d3);
NFS_DIAGNOSTIC_CODE(0x008221d3, nfs::sweep16::SwapVoiceBuffer_8221d3);
NFS_BIND_CODE(0x0082235b, nfs::sweep16::BroadcastLevel_82235b);
NFS_DIAGNOSTIC_CODE(0x0082235b, nfs::sweep16::BroadcastLevel_82235b);
NFS_BIND_CODE(0x00824540, nfs::sweep16::ListRemove_824540);
NFS_DIAGNOSTIC_CODE(0x00824540, nfs::sweep16::ListRemove_824540);
