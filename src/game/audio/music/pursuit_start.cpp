#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/banks/aems_manager.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}

namespace nfs::audio {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Hash64Fn = unsigned long long(const char* text);
using Hash32Fn = unsigned(const char* text);
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void SFXObj_PFEATrax::PublishPursuitIdentifier() {
    void* const record = At<void*>(this, 0x10);
    if (record != nullptr) {
        At<unsigned>(record, 0x3c) = 1;
    }
    pathfinder_voices::PursuitMusicSelector() = At<unsigned>(this, 0x144);
    ::nfs::audio::AudioGroupRegistry::SetNamedValue(reinterpret_cast<unsigned>(At<void*>(this, 0x4c)), reinterpret_cast<const char*>(NFS_AT(rdata_00896E94)),
                                      At<unsigned>(this, 0x144) + 1);
}

__attribute__((noipa, force_align_arg_pointer))
void SFXObj_PFEATrax::InitializePursuitDefinition() {
    if ((field_114 & 8u) == 0) {
        const char* const name = At<const char*>(this, 0x38);
        const unsigned long long wide =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(name);
        const unsigned narrow = ::nfs::Named<Hash32Fn>(&::nfs::HashString)(name);
        const int index = ::nfs::audio::AemsManager::Global()->FindListing(static_cast<unsigned>(wide), static_cast<unsigned>(wide >> 32), narrow, reinterpret_cast<unsigned>(name));
        if (index != -1) {
            auto* records = SoundLoadListings::Records();
            __asm__("" : "+r"(records));
            At<void*>(this, 0x44) = reinterpret_cast<void*>(records[index].dataWord);
            PathfinderSoundController::InitializeVoice(
                static_cast<PathfinderSoundController*>(field_110),
                reinterpret_cast<PathfinderVoice*>(reinterpret_cast<unsigned char*>(this) + 0x28), 0, 0);
        }
    }
}

__attribute__((noipa, force_align_arg_pointer))
void SFXObj_PFEATrax::FinalizePursuitStart() {
    unsigned flags = field_114;
    if (At<int>(NFS_OBJ(bss_00911FA8, .field_00), 0x70) != 1 && (flags & 2u) == 0) {
        flags &= 0xfffffff7u;
        At<unsigned>(this, 0x148) = 0;
    } else if ((flags & 2u) != 0) {
        At<unsigned>(this, 0x148) = 0;
    }
    field_114 = flags | 4u;
}

// 4DFAA0, slot 7 of vtable899B80: ECX owner, no stack words, void/bare RET.
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL SFXObj_PFEATrax::BeginPursuit(SFXObj_PFEATrax* self) {
    self->PublishPursuitIdentifier();
    // Identifier publication/logging precede this gate, including its null path.
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0u) {
        return;
    }
    self->InitializePursuitDefinition();
    // Voice initialization may change flags; take their fresh value here.
    self->FinalizePursuitStart();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004dfaa0, nfs::audio::SFXObj_PFEATrax::BeginPursuit);
NFS_DIAGNOSTIC_CODE(0x004dfaa0, nfs::audio::SFXObj_PFEATrax::BeginPursuit);
