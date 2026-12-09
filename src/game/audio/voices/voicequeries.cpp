#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
unsigned AdvanceCounter_81eb58();
}  // namespace nfs::audio



// Small questions and resets the sound driver (the EA audio library band
// around 0x0081xxxx-0x0082xxxx) puts to its voice tables: the per-voice
// records at 0x009C2014 (0x88 bytes each), the slot table at 0x009C21F8
// and the effect nodes the stream code hands around.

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

unsigned char* VoiceRecord(int index) {
    return Global<unsigned char*>(NFS_AT(bss_009C2014)) + index * 0x88;
}

}  // namespace

// 0x0081EB58 AdvanceCounter_81eb58 (audio/devicetables.cpp): cdecl, no
// words, answers the next value of the generator.
using Counter819a0fFn = unsigned();

// 0x00819A0F, 35 bytes. Entry 7 of the table at 0x0090BC40. A range
// record: with +0xC clear it answers the held value at +0x8; otherwise it
// draws the generator (0x0081EB58), takes the remainder by the span at
// +0x4 (`xor edx,edx; div`, unsigned), adds the base at +0x0, stores the
// result at +0x8 and answers it. cdecl, one word, bare `ret`.
unsigned Pick_819a0f(void* range) {
    if (At<unsigned>(range, 0xc) == 0) {
        return At<unsigned>(range, 0x8);
    }
    const unsigned draw = ::nfs::Named<Counter819a0fFn>(&::nfs::audio::AdvanceCounter_81eb58)();
    const unsigned value =
        At<unsigned>(range, 0x0) + draw % At<unsigned>(range, 0x4);
    At<unsigned>(range, 0x8) = value;
    return value;
}

// The callback at +0x80 of a voice record: cdecl, one word (+0x68).
using Position81f7ffFn = int(unsigned held);

// 0x0081F7FF, 27 bytes. The play position of voice record `index`: the
// callback at +0x80 with the record's +0x68, called unguarded; its eax is
// the answer (audio/aemsplayerupdate.cpp reads it). cdecl, one word, bare
// `ret`.
int Position_81f7ff(int index) {
    unsigned char* const record = VoiceRecord(index);
    return At<Position81f7ffFn*>(record, 0x80)(At<unsigned>(record, 0x68));
}

// 0x00823E0B, 34 bytes. The first free slot of the table at 0x009C21F8
// (eight bytes per slot, free when its first word is 0) among the count
// held in the word at 0x009C2044; -9 when every slot is taken. The table
// pointer is read again on each pass, as the original does. cdecl, no
// words, bare `ret`.
int FreeSlot_823e0b() {
    const int count = Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.entryCount));
    for (int slot = 0; slot < count; ++slot) {
        unsigned char* const table =
            *static_cast<unsigned char* volatile*>(
                &Global<unsigned char*>(NFS_AT(bss_009C21F8)));
        if (At<unsigned>(table, slot * 8) == 0) {
            return slot;
        }
    }
    return -9;
}

// 0x00824491, 27 bytes. The reset handed to the effect nodes
// (audio/streameffects.cpp): clears +0x8, +0xC, +0x10, +0x14, the byte at
// +0x1B and +0x1C, and answers 0. cdecl, one word, bare `ret`.
int ResetNode_824491(void* node) {
    At<unsigned>(node, 0x8) = 0;
    At<unsigned>(node, 0xc) = 0;
    At<unsigned>(node, 0x10) = 0;
    At<unsigned>(node, 0x14) = 0;
    At<unsigned char>(node, 0x1b) = 0;
    At<unsigned>(node, 0x1c) = 0;
    return 0;
}

// 0x0081EAE9 RemoveRecord_81eae9: cdecl, one word, answers a pointer.

// 0x008257BF, 18 bytes. Stores the second argument times the float at
// 0x00897670 (`fild`, `fmul`, one `fstp`) into the float at +0x24 of the
// first. cdecl, two words, bare `ret`.
void SetScaled_8257bf(void* self, int value) {
    At<float>(self, 0x24) = static_cast<float>(
        static_cast<long double>(value) *
        static_cast<long double>(Global<const float>(NFS_AT(rdata_00897670))));
}

// 0x0081F7CB ValidateHandle_81f7cb: cdecl, one word, the slot index of the
// handle or a negative error.
using Validate8263a6Fn = int(int handle);

// 0x008263A6, 33 bytes. -10 while the driver is down (byte 0x009C2188
// clear); otherwise 1 when the handle does not validate (0x0081F7CB
// answers negative) and 0 when it does. cdecl, one word, bare `ret`.
int Invalid_8263a6(int handle) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    const int slot = ::nfs::Named<Validate8263a6Fn>(&::nfs::audio::ValidateHandle_81f7cb)(handle);
    return slot < 0 ? 1 : 0;
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x00819a0f, nfs::audio::Pick_819a0f);
NFS_DIAGNOSTIC_CODE(0x00819a0f, nfs::audio::Pick_819a0f);
NFS_BIND_CODE(0x0081f7ff, nfs::audio::Position_81f7ff);
NFS_DIAGNOSTIC_CODE(0x0081f7ff, nfs::audio::Position_81f7ff);
NFS_BIND_CODE(0x00823e0b, nfs::audio::FreeSlot_823e0b);
NFS_DIAGNOSTIC_CODE(0x00823e0b, nfs::audio::FreeSlot_823e0b);
NFS_BIND_CODE(0x00824491, nfs::audio::ResetNode_824491);
NFS_DIAGNOSTIC_CODE(0x00824491, nfs::audio::ResetNode_824491);
NFS_BIND_CODE(0x008257bf, nfs::audio::SetScaled_8257bf);
NFS_DIAGNOSTIC_CODE(0x008257bf, nfs::audio::SetScaled_8257bf);
NFS_BIND_CODE(0x008263a6, nfs::audio::Invalid_8263a6);
NFS_DIAGNOSTIC_CODE(0x008263a6, nfs::audio::Invalid_8263a6);
