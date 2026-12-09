#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/state/audio_resource_names.h"
#include "game/audio/device/sound_effect_box.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/controllers/tunnel_sound_controller.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/banks/effect_bank_catalog.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/music/music_playback.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash
namespace nfs::message {
void* NFS_THISCALL InitId_4ae340(void* self, unsigned payload);
}  // namespace nfs::message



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

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x004DEAB0. Slot 182 of the table at 0x00899664: thiscall (self), plain
// `ret`. Marks the stream at +0x10 (its +0x3C) and looks up the twelve named
// sounds at 0x008EFCC0 in the table at 0x00912270, keeping for each one the
// word at 0x00912880 into its 0x68-byte record, from 0x00914260 on. A missing
// one clears the ready byte at +0x08 and stops. Otherwise the byte is set,
// the box at 0x00914290 is released and created afresh, and fed the word at
// 0x0091426C in mode 1 of the sound object at 0x00911FA8 (+0x70), or the word
// at 0x00914280 in any other mode, where the tunnel reverb of +0x28 is also
// set to type 8.
using WideHashFn = unsigned long long(const char* text);
using NarrowHashFn = unsigned(const char* text);
using ReverbTypeFn = void NFS_THISCALL(void* self, unsigned type, int now);

void NFS_THISCALL LoadNamedSounds_4deab0(void* self) {
    auto* const obj = static_cast<::nfs::audio::MusicPlayback*>(self);
    if (At<void*>(self, 0x10u) != nullptr) {
        At<unsigned>(At<void*>(self, 0x10u), 0x3cu) = 1u;
    }
    unsigned* const kept = ::nfs::OpaqueAt<unsigned>(NFS_AT(bss_00914260));
    std::size_t index = 0;
    for (const char* name : EffectBankNames()) {
        const unsigned long long wide =
            ::nfs::Named<WideHashFn>(&::nfs::hash::Hash64String)(name);
        const unsigned narrow = ::nfs::Named<NarrowHashFn>(&::nfs::HashString)(name);
        const int found = ::nfs::audio::AemsManager::Global()->FindLoadedListing(static_cast<unsigned>(wide), static_cast<unsigned>(wide >> 32), narrow, reinterpret_cast<unsigned>(name));
        if (found < 0) {
            At<unsigned char>(self, 0x8u) = 0u;
            return;
        }
        kept[index++] = SoundLoadListings::Records()[found].dataWord;
    }
    At<unsigned char>(self, 0x8u) = 1u;
    const bool first_mode = At<int>(NFS_OBJ(bss_00911FA8, .field_00), 0x70u) == 1;
    if (NFS_OBJ(bss_00914290) != nullptr) {
        ::nfs::audio::SoundEffectBox::Release(NFS_OBJ(bss_00914290));
        NFS_OBJ(bss_00914290) = nullptr;
    }
    ::nfs::audio::SoundEffectBox::Create(
        0, 0, reinterpret_cast<void**>(NFS_AT(bss_00914290)));
    if (first_mode) {
        ::nfs::audio::SoundEffectBox::Start(NFS_OBJ(bss_00914290),
            Global<void*>(NFS_AT(bss_0091426C)));
        return;
    }
    ::nfs::audio::SoundEffectBox::Start(NFS_OBJ(bss_00914290),
        Global<void*>(NFS_AT(bss_00914280)));
    static_cast<TunnelSoundController*>(obj->soundController)->RequestReverb(8u, 0);
}
// 0x004DF1C0, slot 15 of vtable 0x00899B80 (the pursuit object of
// 0x004DFAA0 above). Thiscall (self, id), `ret 0x4`. Only a started pursuit
// (+0x114 bit 0x04) that is neither bit 0x08 nor bit 0x800 is touched: its
// identifier (+0x144, logged one higher) goes to the "PursuitID" log at
// +0x4C, the counter at +0x148 moves to +0x14C and restarts at one, stream
// events are cleared, the stream of the current slot (+0x13C, 0x74-byte
// slots from +0x4C) is paused when its voice at 0x009121D8 is in state
// three, the main stream stops and slot zero is marked. The "Init" message
// then goes out under the caller's id, or 0x016E7282 when +0x12C is zero or
// minus one, and bit 0x100 is raised.
using PursuitMessageFn = void* NFS_THISCALL(void* message, unsigned id);

void NFS_THISCALL Slot15_4df1c0(void* self, unsigned id) {
    auto* const sfxobj_pfeatrax = static_cast<::nfs::audio::SFXObj_PFEATrax*>(self);
    const unsigned flags = sfxobj_pfeatrax->field_114;
    if ((flags & 0x4u) == 0 || (flags & 0x8u) != 0 ||
        (flags & 0x800u) != 0) {
        return;
    }
    ::nfs::audio::AudioGroupRegistry::SetNamedValue(
        reinterpret_cast<unsigned>(At<void*>(self, 0x4c)), reinterpret_cast<const char*>(NFS_AT(rdata_00896E94)),
        At<unsigned>(self, 0x144) + 1);
    At<unsigned>(self, 0x14c) = At<unsigned>(self, 0x148);
    At<unsigned>(self, 0x148) = 1;
    SoundTrackCommands::ClearEvents(0x0f000000u);
    const int current = At<int>(self, 0x13c);
    void* const voice = pathfinder_voices::Slot(static_cast<unsigned>(current));
    if (voice != nullptr && At<int>(voice, 0x38) == 3) {
        AudioGroupRegistry::SetTracksPaused(
            At<unsigned>(self, current * 0x74 + 0x4c), 0);
    }
    At<int>(self, 0x13c) = 0;
    AudioGroupRegistry::StopTracks(At<unsigned>(self, 0x4c));
    At<unsigned char>(self, At<int>(self, 0x13c) * 0x74 + 0x2c) = 1;
    const int state = At<int>(self, 0x12c);
    const unsigned sender =
        (state == -1 || state == 0) ? 0x016e7282u : id;
    const unsigned name = ::nfs::Named<unsigned(const char*)>(&::nfs::HashString)(
        ::nfs::audio::resource_names::Initialize());
    unsigned char message[0x14];
    void* const built =
        ::nfs::Named<PursuitMessageFn>(&::nfs::message::InitId_4ae340)(message, sender);
    At<unsigned>(built, 0x4) = name;
    ::nfs::Named<PlainFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
    sfxobj_pfeatrax->field_114 = sfxobj_pfeatrax->field_114 | 0x100u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004deab0, nfs::audio::LoadNamedSounds_4deab0);
NFS_DIAGNOSTIC_CODE(0x004deab0, nfs::audio::LoadNamedSounds_4deab0);
NFS_BIND_CODE(0x004df1c0, nfs::audio::Slot15_4df1c0);
NFS_DIAGNOSTIC_CODE(0x004df1c0, nfs::audio::Slot15_4df1c0);
