#include "game/time/published_clock_ticks.h"
#include "game/input/replay/session.h"
#include "game/audio/state/audio_pool_storage.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/banks/sound_bank_handles.h"
#include "game/world/streaming/track_streamer_memory_queries.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/audio/banks/audio_module_registry.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/banks/sound_asset_directories.h"
#include "game/memory/legacy/memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::str {
char* Concat(char*, const char*, const char*);
}
namespace nfs::file {
int GetSize(const char*);
}
namespace nfs::audio {
int FlagClear_81d51c();
int SpeakerCount_81b190();
void ServiceQueuedFiles_661c70();

constinit const char* SoundAssetDirectories::paths_[13] = {
    copy::rdata_008967CC.field_00,
    copy::rdata_008967BC.field_00,
    copy::rdata_008967AC.field_00,
    copy::rdata_008967A0.field_00,
    copy::rdata_00896790.field_00,
    copy::rdata_0089677C.field_00,
    copy::rdata_00896770.field_00,
    copy::rdata_00896760.field_00,
    copy::rdata_00896750.field_00,
    copy::rdata_00896740.field_00,
    copy::rdata_00896730.field_00,
    copy::rdata_00896720,
    copy::rdata_00896710.field_00,
};

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
template <class T>
T& ReadGlobal(unsigned address) {
    return *OpaqueAt<T>(address);
}
void** VtableOf(void* object) {
    return *reinterpret_cast<void***>(object);
}

using LargestFn = int(int);
using PoolAllocFn = void* NFS_THISCALL(void*, unsigned, const char*, unsigned);
using PostFn = void(void*, const char*, int, int, void*, void*, void*);
using StreamFn = int(const char*, int, int, int, void*, void*, void*);
using ReleaseSlotFn = void NFS_THISCALL(void*);
using PickFn = int(int, int, int);
using ClearFn = void NFS_THISCALL(void*, void*);
constexpr auto kEmptyText = NFS_DATA_LOCATION(sharedZeroSentinel);
constexpr auto kPriority = NFS_DATA_LOCATION(defaultStreamingPriority);
constexpr auto kHeapPool = NFS_DATA_LOCATION(data_008EE558);
constexpr unsigned kDone = 0x004cfbe0u;
constexpr unsigned kStreamDone = 0x004cfb20u;
}  // namespace

int AemsManager::BeginCurrentLoad() {
    auto* const obj = static_cast<volatile AemsManager*>(this);
    SoundLoadRecord* record = obj->currentLoad;

    const char* name = record->description.name;
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kEmptyText));
    }
    char* const path = this->path;
    ::nfs::str::Concat(path, SoundAssetDirectories::Lookup(record->description.folder), name);

    const int length = ::nfs::file::GetSize(path);
    obj->currentLoad->fileSize = static_cast<unsigned>(length);

    record = obj->currentLoad;
    if (__builtin_bit_cast(int, record->fileSize) <= 0) {
        return -1;
    }
    if (record->description.state != 5) {
        record->description.state = 0;
    }

    record = obj->currentLoad;
    record->storageKind = 3;

    unsigned char options[0x10];
    At<int>(options, 0x00) = ReadGlobal<int>(NFS_LOCATION_ADDRESS(kPriority)) - 2;
    At<int>(options, 0x04) = 0x07ffffff;
    At<unsigned char>(options, 0x08) = 0;
    At<int>(options, 0x0c) = 0;

    switch (::nfs::Opaque(record->storageKind)) {
        case 0:

            obj->readPending = 0;
            break;

        case 1: {

            const int needed = __builtin_bit_cast(int, obj->currentLoad->fileSize);
            if (::nfs::CodeAt<LargestFn>(0x00464080u)(0) < needed) {
                return -2;
            }
            void* const block = ::nfs::memory::HeapAlloc(
                static_cast<unsigned>(needed), 0x1040u);
            obj->currentLoad->dataWord = reinterpret_cast<unsigned>(block);

            SoundLoadRecord* const holder = obj->currentLoad;
            ::nfs::CodeAt<PostFn>(0x00660ee0u)(
                reinterpret_cast<void*>(holder->dataWord), path, 0,
                __builtin_bit_cast(int, holder->fileSize),
                CodeAddress<void*>(kDone), holder, options);
            obj->readPending = 1;
            break;
        }

        case 2: {

            void* const arena = &::nfs::world::TrackStreamer::Current();
            if (::nfs::world::TrackUserMemoryAvailable(arena) == 0) {
                return -3;
            }
            SoundLoadRecord* const holder = obj->currentLoad;
            const char* label = holder->description.name;
            if (label == nullptr) {
                label = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kEmptyText));
            }
            void* const block = ::nfs::world::AllocateTrackUserMemory(
                arena, holder->fileSize, label, 0);
            obj->currentLoad->dataWord = reinterpret_cast<unsigned>(block);

            SoundLoadRecord* const answered = obj->currentLoad;
            if (reinterpret_cast<void*>(answered->dataWord) == nullptr) {
                return -3;
            }
            ::nfs::CodeAt<PostFn>(0x00660ee0u)(
                reinterpret_cast<void*>(answered->dataWord), path, 0,
                __builtin_bit_cast(int, answered->fileSize),
                CodeAddress<void*>(kDone), answered, options);
            obj->readPending = 1;
            break;
        }

        default: {

            if (record->description.state == 5 && record->asset != nullptr) {
                void* const arena = record->asset;
                const int needed = __builtin_bit_cast(int, record->fileSize);
                if (needed > At<int>(arena, 0x10)) {
                    return -4;
                }
                ::nfs::CodeAt<PostFn>(0x00660ee0u)(
                    At<void*>(arena, 0x08), path, 0, needed,
                    CodeAddress<void*>(kDone), record, options);
                obj->readPending = 1;
                break;
            }

            SoundLoadRecord* const holder = obj->currentLoad;
            const int needed = __builtin_bit_cast(int, holder->fileSize);
            if (::nfs::CodeAt<LargestFn>(0x00464080u)(ReadGlobal<int>(NFS_LOCATION_ADDRESS(kHeapPool))) <
                needed) {
                return -4;
            }

            const char* label = holder->description.name;
            if (label == nullptr) {
                label = reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kEmptyText));
            }
            void* const block = ::nfs::CodeAt<PoolAllocFn>(0x004ac040u)(
                kPool, static_cast<unsigned>(needed),
                label, holder->placement);
            obj->currentLoad->dataWord = reinterpret_cast<unsigned>(block);

            SoundLoadRecord* const answered = obj->currentLoad;
            ::nfs::CodeAt<PostFn>(0x00660ee0u)(
                reinterpret_cast<void*>(answered->dataWord), path, 0,
                __builtin_bit_cast(int, answered->fileSize),
                CodeAddress<void*>(kDone), answered, options);
            obj->readPending = 1;
            break;
        }
    }

    SoundLoadRecord* const tail = obj->currentLoad;
    if (tail->description.state == 3) {
        const int answer = ::nfs::CodeAt<StreamFn>(0x0081b065u)(
            path, 0, 0, 0, obj->transferMemory, reinterpret_cast<void*>(obj->transferLimit),
            CodeAddress<void*>(kStreamDone));
        obj->currentLoad->descriptor = answer;
    }
    return 0;
}

void AemsManager::RetireCompletedRequests() {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    for (;;) {
        PendingLoadNode* const first = fields->pending.head->next;
        PendingLoadNode* node = first;
        bool again = false;
        while (node != fields->pending.head) {

            SoundLoadRequest record;
            auto* const copy = static_cast<volatile SoundLoadRequest*>(&record);
            const unsigned kind =
                static_cast<volatile PendingLoadNode*>(node)->value.description.keyLow;
            const unsigned owner =
                static_cast<volatile PendingLoadNode*>(node)->value.description.keyHigh;
            void* const held = static_cast<volatile PendingLoadNode*>(node)->value.asset;
            copy->description.state =
                static_cast<volatile PendingLoadNode*>(node)->value.description.state;
            copy->description.keyLow = kind;
            copy->description.keyHigh = owner;
            copy->description.keyHash =
                static_cast<volatile PendingLoadNode*>(node)->value.description.keyHash;
            copy->description.name =
                static_cast<volatile PendingLoadNode*>(node)->value.description.name;
            copy->description.folder =
                static_cast<volatile PendingLoadNode*>(node)->value.description.folder;
            copy->placement =
                static_cast<volatile PendingLoadNode*>(node)->value.placement;
            copy->asset = held;
            copy->assetTag =
                static_cast<volatile PendingLoadNode*>(node)->value.assetTag;

            int step = 0;
            bool listed = false;

            if (fields->listingCount > 48) {
                __builtin_trap();
            }
            if (fields->listingCount > 0) {
                const SoundLoadRecord* row =
                    ::nfs::Opaque(static_cast<const SoundLoadRecord*>(SoundLoadListings::Records()));
                for (;;) {

                    if (step >= 48) {
                        __builtin_trap();
                    }
                    if (row->description.keyLow == kind &&
                        row->description.keyHigh == owner) {
                        listed = true;
                        break;
                    }
                    ++step;
                    row = reinterpret_cast<const SoundLoadRecord*>(
                        reinterpret_cast<unsigned>(row) + sizeof(SoundLoadRecord));
                    if (step >= fields->listingCount) {
                        break;
                    }
                }
            }

            if (!listed || step == -1 ||
                ::nfs::OpaqueAt<const SoundLoadRecord>(
                    SoundLoadListings::Address() + static_cast<unsigned>(step) *
                        sizeof(SoundLoadRecord))->readComplete == 0) {
                node = static_cast<volatile PendingLoadNode*>(node)->next;
                continue;
            }

            bool alone = true;
            if (first != fields->pending.head) {
                PendingLoadNode* other = first;
                do {
                    auto* const candidate = static_cast<PendingLoadNode*>(other);
                    if (candidate->value.asset == held &&
                        !(candidate->value.description.keyLow == kind &&
                          candidate->value.description.keyHigh == owner)) {
                        alone = false;
                    }
                    other = candidate->next;
                } while (other != fields->pending.head);
            }
            if (alone && held != nullptr) {
                reinterpret_cast<ReleaseSlotFn*>(VtableOf(held)[7])(held);
            }
            pending.RemoveMatching(&record);
            again = true;
            break;
        }
        if (!again) {
            break;
        }
    }
}

void AemsManager::CompleteLoadBatch() {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    void* const block = fields->transferMemory;
    if (block != nullptr) {
        const unsigned whence = fields->transferKind;
        if (whence == 3 || whence == 1) {
            ::nfs::memory::HeapFree(block);
        } else if (whence == 2) {
            ::nfs::world::ReleaseTrackUserMemory(
                ::nfs::Opaque(reinterpret_cast<unsigned char*>(&::nfs::world::TrackStreamer::Current())), block);
        }
        fields->transferMemory = nullptr;
    }
    if (fields->completion == nullptr) {
        return;
    }
    SoundBankHandles::CacheMain();
    SoundBankHandles::CacheEngines();
    SoundBankHandles::CacheEnvironment();
    ::nfs::CodeAt<ClearFn>(0x0083198bu)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_00914804)),
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F0358)));
    SoundBankHandles::CacheFrontend();
    ::nfs::CodeAt<ClearFn>(0x0083198bu)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_00914934)),
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F0230)));
    ::nfs::CodeAt<ClearFn>(0x0083198bu)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_0091491C)),
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F0238)));
    ::nfs::CodeAt<ClearFn>(0x0083198bu)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_00914854)),
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F0340)));
    ::nfs::CodeAt<ClearFn>(0x0083198bu)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009148AC)),
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F0348)));
    ::nfs::CodeAt<ClearFn>(0x0083198bu)(
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009148B4)),
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(data_008F0350)));
    fields->completion(fields->completionContext);
    fields->completion = nullptr;
    fields->completionContext = nullptr;
    fields->restart = 0;
    return;
}

void AemsManager::ObserveLoadCompletion(SoundLoadRecord* state, bool afterDispatch) {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    // The caller supplies its held row. Only post-dispatch stream completion
    // selects the global alternate/current row before publishing loaded/time.
    if (state->loaded == 0) {
        const int stage = state->description.state;
        if (stage == 3) {
            if (::nfs::audio::SpeakerCount_81b190() > 0) {
                if (afterDispatch) {
                    SoundLoadRecord* held =
                        static_cast<volatile AemsManager*>(
                            AemsManager::Global())->alternateLoad;
                    if (held == nullptr) {
                        held = static_cast<volatile AemsManager*>(
                            AemsManager::Global())->currentLoad;
                    }
                    held->loaded = 1;
                    held->lastTouched = ReadGlobal<unsigned>(NFS_AT(publishedWorldClockTicks));
                } else {
                    MarkCurrentLoaded();
                }
            }
        } else if (stage == 4) {
            if (::nfs::audio::FlagClear_81d51c() > 0 &&
                fields->readPending == 0) {
                MarkCurrentLoaded();
            }
        }
    }
}

void AemsManager::UpdateReadinessAndWait() {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    const int picked = ::nfs::CodeAt<PickFn>(0x00660270u)(
        fields->currentLoad->loaded, 8, 0xc);
    fields->currentLoad->readComplete =
        static_cast<unsigned char>(picked != 0);
    if (::nfs::replay::PlaybackStateWord() != 0 &&
        fields->currentLoad->readComplete != 0 &&
        fields->currentLoad->loaded == 0) {
        do {
            ::nfs::audio::SoundCallbackRegistry::Dispatch();
            SoundLoadRecord* const waiting = fields->currentLoad;
            ObserveLoadCompletion(waiting, true);
        } while (fields->currentLoad->loaded == 0);
    }
}

void AemsManager::Update() {
    RetireCompletedRequests();
    auto* const fields = static_cast<volatile AemsManager*>(this);
    SoundLoadRecord* const state = fields->currentLoad;
    if (state == nullptr) {
        SetupNextLoad();
        if (fields->currentLoad != nullptr || fields->outstanding != 0) {
            return;
        }
        CompleteLoadBatch();
        return;
    }

    ObserveLoadCompletion(state, false);
    UpdateReadinessAndWait();
    SoundLoadRecord* const settled = fields->currentLoad;
    if (settled->readComplete == 0) {
        return;
    }
    if (settled->description.state < 5) {
        ReleaseCurrentData();
    }
    SetupNextLoad();
}

void AemsManager::UnloadListing(int index) {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    using SleepFn = void NFS_THISCALL(void*, unsigned);

    if (index < 0 || index >= 0x30) {
        return;
    }

    for (;;) {

        if (static_cast<unsigned>(fields->listingCount) > 48u) {
            return;
        }
        if (fields->currentLoad == nullptr && fields->outstanding == 0 &&
            fields->readPending == 0 &&
            fields->listingCursor >= static_cast<int>(
                static_cast<unsigned>(fields->listingCount) - 1u)) {
            break;
        }
        ::nfs::audio::ServiceQueuedFiles_661c70();
        if (static_cast<unsigned>(fields->listingCount) > 48u) {
            return;
        }
        ::nfs::CodeAt<SleepFn>(0x004d0610u)(
            *reinterpret_cast<void**>(NFS_AT(bss_00911FA8)), 0x3dcccccdu);
    }

    unsigned char* table = reinterpret_cast<unsigned char*>(SoundLoadListings::Address());
    asm("" : "+r"(table));

    unsigned char* const entry = table + index * 0x68;
    auto* params = reinterpret_cast<SoundLoadRecord*>(entry);
    fields->releasingLoad = reinterpret_cast<SoundLoadRecord*>(entry);
    if (params->readComplete == 0) {
        return;
    }

    params->loaded = 0;
    params->readComplete = 0;

    if (params->description.state < 5) {
        const int handle = params->descriptor;
        if (handle != -1) {
            AudioModuleRegistry::Release(static_cast<unsigned>(handle));
        }
    }

    const auto current = [&]() {
        asm volatile("" ::: "memory");
        return reinterpret_cast<SoundLoadRecord*>(fields->releasingLoad);
    };
    params = current();
    if (params->ownedDataWord != 0u) {
        ::nfs::memory::HeapFree(
            reinterpret_cast<void*>(params->ownedDataWord));
        current()->ownedDataWord = 0u;
    }

    params = current();
    if (params->dataWord != 0u) {
        ::nfs::memory::HeapFree(
            reinterpret_cast<void*>(params->dataWord));
        current()->dataWord = 0u;
    }

    void* record = current()->asset;
    if (record != nullptr) {
        At<int>(record, 0x20) = 0;
        record = current()->asset;
        At<void*>(record, 0x0c) = At<void*>(record, 8);

        record = current()->asset;
        unsigned length = At<unsigned>(record, 0x10);
        void* cursor = At<void*>(record, 0x0c);
        unsigned words = length >> 2;
        unsigned bytes = length & 3u;
        asm volatile("rep stosl"
                     : "+D"(cursor), "+c"(words)
                     : "a"(0u)
                     : "memory");
        asm volatile("rep stosb"
                     : "+D"(cursor), "+c"(bytes)
                     : "a"(0u)
                     : "memory");

        current()->asset = nullptr;
    }

    for (;;) {
        params = current();
        void* const begin = params->residentBlocks.begin;
        if (begin == nullptr) {
            break;
        }
        unsigned char* const end = params->residentBlocks.end;

        const unsigned firstAddress = reinterpret_cast<unsigned>(begin);
        const unsigned lastAddress = reinterpret_cast<unsigned>(end);
        const unsigned capacityAddress =
            reinterpret_cast<unsigned>(params->residentBlocks.capacity);
        if (lastAddress < firstAddress || capacityAddress < lastAddress ||
            ((lastAddress - firstAddress) & 3u) != 0u ||
            ((capacityAddress - firstAddress) & 3u) != 0u) {
            __builtin_trap();
        }
        if (lastAddress == firstAddress) {
            break;
        }

        void* const block = *reinterpret_cast<void**>(end - 4);
        params->residentBlocks.end = end - 4;
        if (block != nullptr) {
            ::nfs::memory::HeapFree(block);
        }
    }

    RemoveListing(index);
    fields->releasingLoad = nullptr;
}

void AemsManager::UnloadByKey(unsigned first, unsigned second,
                              unsigned third, unsigned fourth) {
    const int entry = FindListing(first, second, third, fourth);
    if (entry != -1) {
        UnloadListing(entry);
    }
}

int AemsManager::AddListing(const AemsLoadRequest* request) {
    auto* const obj = static_cast<volatile AemsManager*>(this);
    if (static_cast<unsigned>(obj->listingCount) >= 48u) {
        return -1;
    }
    reinterpret_cast<SoundLoadRecord*>(
        SoundLoadListings::Address() + static_cast<unsigned>(obj->listingCount) * 0x68u)->Clear();

    if (static_cast<unsigned>(obj->listingCount) >= 48u) {
        return -1;
    }
    void* const record =
        ::nfs::OpaqueAt(SoundLoadListings::Address()) +
        static_cast<unsigned>(obj->listingCount) * 0x68u;
    auto* const destination = static_cast<volatile SoundLoadRecord*>(record);
    auto* const incoming = static_cast<const volatile AemsLoadRequest*>(request);
    destination->description.state = incoming->description.state;
    destination->description.name = incoming->description.name;
    destination->description.keyLow = incoming->description.keyLow;
    destination->description.keyHigh = incoming->description.keyHigh;
    destination->description.keyHash = incoming->description.keyHash;
    destination->description.folder = incoming->description.folder;
    destination->placement = incoming->placement;
    const int count = static_cast<int>(
        static_cast<unsigned>(obj->listingCount) + 1u);
    obj->listingCount = count;
    return static_cast<int>(static_cast<unsigned>(count) - 1u);
}

void AemsManager::RemoveListing(int index) {
    constexpr unsigned kListingCapacity = SoundLoadListings::kCapacity;
    constexpr unsigned kRecordSize = sizeof(SoundLoadRecord);
    auto* const fields = static_cast<volatile AemsManager*>(this);
    const int count = fields->listingCount;
    const unsigned slot = static_cast<unsigned>(index);
    if (count <= 0 || static_cast<unsigned>(count) > kListingCapacity ||
        slot >= static_cast<unsigned>(count)) {
        return;
    }
    const unsigned base = SoundLoadListings::Address();
    OpaqueAt<SoundLoadRecord>(base + slot * kRecordSize)->Clear();
    // Stock 0x004CFAC0 compacts all remaining physical slots, even the unused tail.
    for (unsigned next = slot + 1u; next < kListingCapacity; ++next) {
        auto* const source = OpaqueAt<SoundLoadRecord>(base + next * kRecordSize);
        OpaqueAt<SoundLoadRecord>(base + (next - 1u) * kRecordSize)->TakeFrom(source);
        source->Clear();
    }
    fields->listingCursor = __builtin_bit_cast(int,
        static_cast<unsigned>(fields->listingCursor) - 1u);
    fields->listingCount = __builtin_bit_cast(int,
        static_cast<unsigned>(fields->listingCount) - 1u);
}

int AemsManager::FindListing(
    unsigned first, unsigned second, unsigned third, unsigned fourth) const {
    auto* const obj = static_cast<const volatile AemsManager*>(this);
    (void)third;
    (void)fourth;

    const int count = obj->listingCount;
    if (count <= 0 || count > 48) {
        return -1;
    }

    const SoundLoadRecord* record =
        Opaque(static_cast<const SoundLoadRecord*>(SoundLoadListings::Records()));
    for (int index = 0; index < count; ++index,
         record = reinterpret_cast<const SoundLoadRecord*>(
             reinterpret_cast<unsigned>(record) + sizeof(SoundLoadRecord))) {
        if (record->description.keyLow == first &&
            record->description.keyHigh == second) {
            return index;
        }
    }
    return -1;
}

bool AemsManager::HasPendingLoads() const {
    auto* const manager = static_cast<const volatile AemsManager*>(this);
    if (manager->currentLoad != nullptr) {
        return true;
    }
    if (manager->outstanding != 0) {
        return true;
    }
    if (manager->readPending != 0) {
        return true;
    }
    return manager->listingCursor < static_cast<int>(static_cast<unsigned>(manager->listingCount) - 1u);
}

int AemsManager::FindLoadedListing(unsigned first, unsigned second,
                                   unsigned third, unsigned fourth) const {
    const int index = FindListing(first, second, third, fourth);
    if (index == -1) {
        return -1;
    }

    const SoundLoadRecord* const record = OpaqueAt<const SoundLoadRecord>(
        SoundLoadListings::Address() + static_cast<unsigned>(index) * sizeof(SoundLoadRecord));
    if (record->readComplete == 0) {
        return -1;
    }
    return index;
}

void AemsManager::QueueFileLoad(const AemsLoadRequest* request, int wanted) {
    auto* const manager = static_cast<volatile AemsManager*>(this);
    auto* const incoming = static_cast<const volatile AemsLoadRequest*>(request);
    auto reject = [&]() {
        void* const asset = incoming->asset;
        if (asset != nullptr) {
            pending.RemoveAssetReferences(asset);
        }
    };
    if (static_cast<unsigned>(manager->listingCount) > 48u) {
        reject();
        return;
    }
    const unsigned low = incoming->description.keyLow;
    const unsigned high = incoming->description.keyHigh;
    const unsigned hash = incoming->description.keyHash;
    const unsigned name = reinterpret_cast<unsigned>(incoming->description.name);
    const int entry = FindListing(low, high, hash, name);
    if (entry == -1) {
        if (static_cast<unsigned>(manager->listingCount) >= 48u) {
            reject();
            return;
        }
        const int asked = ReadGlobal<unsigned>(NFS_AT(bss_00912078)) != 0u ? -1 : wanted;
        void* slot = nullptr;
        if (asked != -1) {
            slot = bankSlots.FindFree(static_cast<unsigned>(asked));
            if (slot == nullptr) {
                reject();
                return;
            }
        }
        const int listed = AddListing(request);
        if (listed < 0) {
            reject();
            return;
        }
        if (slot != nullptr) {
            void* const row = OpaqueAt(SoundLoadListings::Address()) + listed * 0x68u;
            At<void*>(slot, 0x20) = row;
            static_cast<SoundLoadRecord*>(row)->asset = slot;
        }
    }
    pending.Append(request);
}

void AemsManager::QueueLoad(unsigned first, unsigned second, unsigned third,
                            unsigned fourth, unsigned folder, unsigned state) {
    AemsLoadRequest request;
    request.description.Initialize();
    auto* const fields = static_cast<volatile AemsLoadRequest*>(&request);
    fields->asset = nullptr;
    fields->assetTag = 0;
    fields->description.name = reinterpret_cast<const char*>(fourth);
    fields->description.keyHash = third;
    fields->description.keyLow = first;
    fields->description.keyHigh = second;
    fields->description.folder = folder;
    fields->description.state = __builtin_bit_cast(int, state);
    AemsManager::Global()->QueueFileLoad(&request, -1);
}

void AemsManager::SetupNextLoad() {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    fields->currentLoad = nullptr;
    if (fields->listingCursor >= __builtin_bit_cast(int,
            static_cast<unsigned>(fields->listingCount) - 1u)) {
        return;
    }
    unsigned char* records = OpaqueAt(SoundLoadListings::Address());
    __asm__("" : "+r"(records));
    for (;;) {
        const int index = __builtin_bit_cast(int,
            static_cast<unsigned>(fields->listingCursor) + 1u);
        fields->listingCursor = index;
        fields->currentLoad = reinterpret_cast<SoundLoadRecord*>(
            records + static_cast<unsigned>(index) * 0x68u);
        if (BeginCurrentLoad() >= 0) {
            return;
        }
        const auto* const payload = static_cast<const volatile SoundLoadRecord*>(
            fields->currentLoad);
        const unsigned first = payload->description.keyLow;
        const unsigned second = payload->description.keyHigh;
        const unsigned third = payload->description.keyHash;
        const unsigned fourth = reinterpret_cast<unsigned>(payload->description.name);
        pending.RemoveRelated(first, second, third, fourth);
        RemoveListing(fields->listingCursor);
        fields->currentLoad = nullptr;
        if (fields->listingCursor >= __builtin_bit_cast(int,
                static_cast<unsigned>(fields->listingCount) - 1u)) {
            return;
        }
    }
}

}  // namespace nfs::audio
