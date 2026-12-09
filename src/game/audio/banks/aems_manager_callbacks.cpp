#include "game/time/published_clock_ticks.h"
#include "game/audio/banks/message_bank_record_binding.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/audio/banks/audio_module_installer.h"
#include "game/audio/banks/audio_module_registry.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/banks/sound_asset_directories.h"
#include "game/memory/legacy/memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}
namespace nfs::file {
int GetSize(const char*);
}
namespace nfs::str {
char* Concat(char*, const char*, const char*);
}
namespace nfs::audio {
namespace {
volatile AemsManager* GlobalFields() {
    return AemsManager::Global();
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& ReadGlobal(unsigned address) {
    return *OpaqueAt<T>(address);
}

using LargestBlockFn = int(int);
}  // namespace

void* AemsManager::AllocateResident(int size) {
    SoundLoadRecord* owner = GlobalFields()->alternateLoad;
    if (owner == nullptr) {
        owner = GlobalFields()->currentLoad;
    }
    void* const arena = owner->asset;
    if (arena != nullptr) {
        const int old = At<int>(arena, 0xc);
        At<int>(arena, 0xc) = __builtin_bit_cast(
            int, static_cast<unsigned>(size) + static_cast<unsigned>(old));
        return reinterpret_cast<void*>(old);
    }
    const char* name = owner->description.name;
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    char text[0x40];
    ::nfs::str::Concat(
        text, name, reinterpret_cast<const char*>(NFS_AT(rdata_0089794C)));
    void* block;
    if (size > ::nfs::CodeAt<LargestBlockFn>(0x00464080u)(
                   ReadGlobal<int>(NFS_AT(data_008EE558)))) {
        ::nfs::memory::HeapDumpPool(
            ReadGlobal<int>(NFS_AT(data_008EE558)), 0, 0x7fffffff);
        block = memory::HeapAlloc(static_cast<unsigned>(size), 0x1040u);
    } else {
        block = memory::HeapAlloc(
            static_cast<unsigned>(size),
            (ReadGlobal<unsigned>(NFS_AT(data_008EE558)) & 0xfu) + 0x1040u);
    }
    const unsigned value = reinterpret_cast<unsigned>(block);
    owner->residentBlocks.Append(&value);
    return block;
}

unsigned AemsManager::AdvanceResident(unsigned ignored, unsigned amount) {
    static_cast<void>(ignored);
    SoundLoadRecord* const owner = GlobalFields()->currentLoad;
    void* const record = owner->asset;
    if (record == nullptr) {
        return owner->dataWord;
    }

    At<unsigned>(record, 0xc) = At<unsigned>(record, 0xc) + amount;
    return At<unsigned>(
        GlobalFields()->currentLoad->asset, 0x8);
}

void AemsManager::MarkCurrentLoaded() {
    SoundLoadRecord* record = GlobalFields()->alternateLoad;
    if (record == nullptr) {
        record = GlobalFields()->currentLoad;
    }
    record->loaded = 1;
    record->lastTouched = ReadGlobal<unsigned>(NFS_AT(publishedWorldClockTicks));
}

void AemsManager::ReleaseCurrentData() {
    SoundLoadRecord* const owner = GlobalFields()->currentLoad;
    const auto* const params = static_cast<const SoundLoadRecord*>(owner);
    const unsigned mode = params->storageKind;

    if (mode == 1) {
        memory::HeapFree(reinterpret_cast<void*>(params->dataWord));
        static_cast<volatile SoundLoadRecord*>(
            GlobalFields()->currentLoad)->dataWord = 0;
        return;
    }

    if (mode == 2) {
        world::ReleaseTrackUserMemory(
            &::nfs::world::TrackStreamer::Current(),
            reinterpret_cast<void*>(params->dataWord));
        static_cast<volatile SoundLoadRecord*>(GlobalFields()->currentLoad)->dataWord = 0;
        return;
    }

    if (mode != 3) {
        return;
    }
    if (params->ownedDataWord == 0 && params->asset == nullptr) {
        return;
    }

    void* const block = reinterpret_cast<void*>(params->dataWord);
    if (block == nullptr) {

        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(
            &static_cast<SoundLoadRecord*>(owner)->dataWord, 0, 0u);
        return;
    }
    memory::HeapFree(block);
    static_cast<volatile SoundLoadRecord*>(GlobalFields()->currentLoad)->dataWord = 0;
}

void AemsManager::CloseReleasedDescriptor() const {
    auto* const manager = static_cast<const volatile AemsManager*>(this);
    const int handle = manager->releasingLoad->descriptor;
    if (handle == -1) {
        return;
    }
    AudioModuleRegistry::Release(static_cast<unsigned>(handle));
}

void AemsManager::BindCurrentEventSystem() {
    if (ReadGlobal<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 1) {
        return;
    }
    unsigned char* const buffers =
        GlobalFields()->eventBuffers.begin;
    const int selected =
        GlobalFields()->selectedEvent;
    void* const entry = reinterpret_cast<void**>(buffers)[selected];
    if (entry != nullptr) {
        MessageBankRecordBinding::Attach(entry);
    }
}

void AemsManager::EventSystemLoadCallback(unsigned index) {
    GlobalFields()->selectedEvent =
        __builtin_bit_cast(int, index);
    BindCurrentEventSystem();
}

void AemsManager::LoadCallback(void* task) {
    using TimerFn = unsigned();

    const unsigned now = ::nfs::CodeAt<TimerFn>(0x0045ce40u)();
    void* const clock = ReadGlobal<void*>(NFS_AT(publishedWorldClockTicks));
    ReadGlobal<__typeof__(::nfs::copy::bss_0091207C.field_00)>(
        NFS_AT(bss_0091207C, __builtin_offsetof(
            ::nfs::CopyBox<__typeof__(::nfs::copy::bss_0091207C)>, v.field_00))) = now;
    GlobalFields()->currentLoad = static_cast<SoundLoadRecord*>(task);
    static_cast<SoundLoadRecord*>(task)->lastTouched = reinterpret_cast<unsigned>(clock);

    SoundLoadRecord* current = GlobalFields()->currentLoad;
    const unsigned state = __builtin_bit_cast(unsigned, current->description.state);
    if (state <= 2u) {
        const int handle = AudioModuleInstaller::Prepare(
            reinterpret_cast<void*>(current->dataWord), nullptr, 0,
            CodeAddress<AudioModuleInstaller::Relocate*>(0x004af3b0u));
        GlobalFields()->currentLoad->descriptor = handle;
        ReleaseCurrentData();
        static_cast<volatile SoundLoadRecord*>(
            GlobalFields()->currentLoad)->loaded = 1;
        static_cast<volatile SoundLoadRecord*>(
            GlobalFields()->currentLoad)->readComplete = 1;
        GlobalFields()->readPending = 0;
        return;
    }
    if (state == 4u) {
        const unsigned char restart = GlobalFields()->restart;
        GlobalFields()->readPending = 0;
        if (restart != 0) {
            GlobalFields()->currentLoad = nullptr;
            GlobalFields()->outstanding += 1;
            GlobalFields()->readPending = 0;
            return;
        }
        const int handle = AudioModuleInstaller::Begin(
            reinterpret_cast<void*>(static_cast<SoundLoadRecord*>(current)->dataWord), nullptr, 0,
            CodeAddress<AudioModuleInstaller::Allocate*>(0x004cfb20u));
        GlobalFields()->currentLoad->descriptor = handle;
        GlobalFields()->readPending = 0;
        return;
    }
    if (state == 5u) {
        current->loaded = 1;
        static_cast<volatile SoundLoadRecord*>(GlobalFields()->currentLoad)->readComplete = 1;
    }
    GlobalFields()->readPending = 0;
}

namespace {
using AudioValueFn = const void* NFS_THISCALL(void*, unsigned, unsigned);
const void* EventSystemName(void* settings, unsigned index) {
    const void* found = CodeAt<AudioValueFn>(0x00454810u)(settings, 0x4166fa80u, index);
    if (found == nullptr) {
        found = attrib::DefaultValuePtr(0x10u);
    }
    return found;
}
}  // namespace
void AemsManager::LoadEventSystem(unsigned index, unsigned folder) {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    void* const settings = At<void*>(ReadGlobal<__typeof__(::nfs::copy::bss_00911FA8.field_00)>(
        NFS_AT(bss_00911FA8, __builtin_offsetof(
            ::nfs::CopyBox<__typeof__(::nfs::copy::bss_00911FA8)>, v.field_00))), 0x94u);
    const char* name = At<const char*>(
        const_cast<void*>(EventSystemName(settings, index)), 0xcu);
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    char* const path = this->path;
    ::nfs::str::Concat(path, SoundAssetDirectories::Lookup(folder), name);
    const int size = file::GetSize(path);
    EventSystemName(settings, index);

    const int largest = static_cast<int>(
        ::nfs::memory::HeapLargestFreeBlock(
            ReadGlobal<unsigned>(NFS_AT(data_008EE558))));
    const unsigned flags = ReadGlobal<unsigned>(NFS_AT(data_008EE558));
    void* block = nullptr;
    if (size > largest) {
        ::nfs::memory::HeapDumpPool(static_cast<int>(flags), 0, 0x7fffffff);
        block = ::nfs::memory::HeapAlloc(
            static_cast<unsigned>(size), 0x1000u);
    } else {
        block = ::nfs::memory::HeapAlloc(
            static_cast<unsigned>(size), (flags & 0xfu) + 0x1000u);
    }
    reinterpret_cast<void**>(fields->eventBuffers.begin)[index] = block;

    const unsigned count = fields->eventBufferCount;
    void* const destination = reinterpret_cast<void**>(fields->eventBuffers.begin)[count];
    using PostReadFn = void(void*, const char*, int, int, void*, void*, void*);
    CodeAt<PostReadFn>(0x00660ee0u)(
        destination, path, 0, size, CodeAddress<void*>(0x004af320u),
        reinterpret_cast<void*>(count), nullptr);
    // 4ca756 reloads the count after the read callback can change it.
    fields->eventBufferCount = fields->eventBufferCount + 1u;
}

}  // namespace nfs::audio
