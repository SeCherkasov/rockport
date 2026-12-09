#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/device/sound_settings_page.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/audio/effects/eaxsnd8wrapper.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Set_4ba6f0(void* self, int value);
int Start_81b7ae(unsigned argument);
int InstallLock_81d785();
int Register_81d73e();
int StorePair_81b94b(int reserved, unsigned first, unsigned second);
} // namespace nfs::audio
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
} // namespace nfs::memory

namespace nfs::audio {
namespace {
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// Existing cdecl speaker-layout install, with caller cleanup.
using InstallLayoutFn = int(unsigned layout);
// Existing thiscall master-state operation consumes one stack word.
using SetStateFn = int NFS_THISCALL(void* self, int value);
// 0x004662E0, cdecl: nfs::memory::OpenNamedPool_4662e0, which has no header
// of its own.
using OpenPoolFn = void*(unsigned size, unsigned count, const char* name,
                         unsigned flags);

// The mixing buffer.
constexpr unsigned kMixBufferBytes = 0x64000;
// The flags the audio pool's own wrapper carries: 64-byte alignment, off the
// top. See audiomem.cpp.
constexpr unsigned kBlockFlags = 0x1000;

constexpr auto kPoolFlags = NFS_DATA_LOCATION(data_008EE558);
constexpr auto kRate = NFS_DATA_LOCATION(data_008EE650);

bool PrepareDriver(unsigned char* active) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0u;
        return false;
    }

    // The byte is written before the call and never read afterwards; only the
    // answer decides.
    *active = 0;
    if (SoundSettingsPage::ReadLayoutActive(1, active) < 0) {
        return false;
    }
    return true;
}

void InitializeRuntime() {
    Global<void*>(NFS_AT(bss_00911F58)) = ::nfs::Named<OpenPoolFn>(&::nfs::memory::OpenNamedPool_4662e0)(
        Global<unsigned>(NFS_AT(bss_00911F5C)), 0x100u,
        reinterpret_cast<const char*>(NFS_AT(rdata_00897480)),
        Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolFlags)));

    MessageBankRuntime::PublishSecondary(reinterpret_cast<void*>(NFS_AT(data_008EEB04)));
    MessageBankRuntime::Initialize();
    InstallLock_81d785();
    Register_81d73e();
    SoundSettingsPage::UpdateWord24(0x20);
}

void AllocateMixBuffer(EAXSND8Wrapper* wrapper) {
    wrapper->field_c = kMixBufferBytes;

    // AudioAlloc(0x64000, .., 0), inlined by the original.
    void* buffer;
    if (static_cast<int>(::nfs::memory::HeapLargestFreeBlock(
            Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolFlags)))) < static_cast<int>(kMixBufferBytes)) {
        ::nfs::memory::HeapDumpPool(
            static_cast<int>(Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolFlags))), 0, 0x7fffffff);
        buffer = ::nfs::memory::HeapAlloc(kMixBufferBytes, kBlockFlags);
    } else {
        buffer = ::nfs::memory::HeapAlloc(
            kMixBufferBytes, (Global<unsigned>(NFS_LOCATION_ADDRESS(kPoolFlags)) & 0xfu) + kBlockFlags);
    }
    // The buffer goes down as a pointer and is read back as a word further
    // below (`StorePair_81b94b`), so the two accesses share a place under two
    // types; the store goes through the object's bytes.
    ::nfs::StoreWord(wrapper, 0x04, buffer);
}

void ConfigurePlayback(EAXSND8Wrapper* wrapper, int* scratch) {
    SoundSettingsPage::UpdateWord26(0, Global<int>(NFS_AT(data_008EE648)));

    wrapper->field_14 = 1;
    wrapper->field_18 = 1;
    ::nfs::Named<SetStateFn>(&::nfs::audio::Set_4ba6f0)(wrapper, 1);

    Global<unsigned>(NFS_LOCATION_ADDRESS(kRate)) = 44100u;
    const unsigned override_rate = NFS_OBJ(bss_009120B4, .field_00);
    if (override_rate != 0u) {
        Global<unsigned>(NFS_LOCATION_ADDRESS(kRate)) = override_rate;
    }

    // The one local both of these write; nothing reads it back.
    SoundSettingsPage::ReadByte2a(0, scratch);
    SoundSettingsPage::UpdateByte2a(0, 0x40);
    SoundSettingsPage::ReadByte2a(0, scratch);

    SoundSettingsPage::UpdateRate30(Global<float>(NFS_AT(data_008EE64C)));
    SoundSettingsPage::UpdateWord26(0, static_cast<int>(Global<unsigned>(NFS_LOCATION_ADDRESS(kRate))));
    StorePair_81b94b(0, wrapper->field_4, wrapper->field_c);
    SoundSettingsPage::UpdateFraction43(0, 1.0f);
    ::nfs::Named<InstallLayoutFn>(&::nfs::audio::Start_81b7ae)(0x90600u);
}
} // namespace

unsigned char NFS_THISCALL EAXSND8Wrapper::Initialize(void* self) {
    auto* const wrapper = static_cast<EAXSND8Wrapper*>(self);
    // Keep caller-visible scratch alive through the complete initialization.
    unsigned char active;
    int scratch;
    if (!PrepareDriver(&active)) {
        return 0;
    }
    InitializeRuntime();
    AllocateMixBuffer(wrapper);
    ConfigurePlayback(wrapper, &scratch);
    return 1;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004c40c0, nfs::audio::EAXSND8Wrapper::Initialize);
NFS_DIAGNOSTIC_CODE(0x004c40c0, nfs::audio::EAXSND8Wrapper::Initialize);
