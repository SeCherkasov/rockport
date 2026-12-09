#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/original_data/owned_record_names.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/attrib/vaults/gameplay_vault.h"

#include "core/original.h"
#include "game/attrib/database/attribute_class.h"
#include "game/file/archives/block_decompression.h"
#include "game/file/bfile_system.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/string/search_operations.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// These established providers remain outside the manager-loading operation.
namespace nfs::attrib {
}
namespace nfs::race {
}
namespace nfs::sweep27 {
}

namespace nfs::attrib {
namespace {
const char* const kPackedSuffix = reinterpret_cast<const char*>(NFS_AT(rdata_008A3AF0));
const char* const kPlainSuffix = reinterpret_cast<const char*>(NFS_AT(uppercaseBinExtension));
const char* const kCoreTable = reinterpret_cast<const char*>(NFS_AT(gameplayCoreVaultName));
const char* const kIconMarker = ::nfs::attrib::pursuit_stat_names::IconMarker();
const char* const kTransientPoolName = reinterpret_cast<const char*>(NFS_AT(gameplayManagerTransientPoolName));
}

void GameplayManager::LoadCoreChunk() {
    char path[0x80];
    str::Copy(path, dataPath);
    char* const extension = str::FindSubstringIgnoringCase(path, kPlainSuffix);
    str::Copy(extension, kPackedSuffix);

    void* const raw = file::ReadWhole(path, nullptr, 0);
    unsigned decodedBytes;
    __builtin_memcpy(&decodedBytes, static_cast<unsigned char*>(raw) + 8, sizeof(decodedBytes));
    void* const decoded = memory::GeneralHeap::Allocate(decodedBytes, 0x1040u);
    file::BlockDecompressor::Decode(raw, decoded);
    memory::GeneralHeap::Free(raw);
    coreData = decoded;

    constexpr unsigned bytes = sizeof(IndexEntry) << 14;
    void* const table = memory::GeneralHeap::Allocate(bytes, 0x40u);
    classTableStorage = table;
    VaultClass()->self->collections.Adopt(static_cast<IndexEntry*>(table), bytes);

    BuildVaultTable(static_cast<const VaultStreamHeader*>(coreData));
    void* const residentSource = coreData;
    GameplayVault* const core = FindVault(kCoreTable);
    core->LoadResident(residentSource);
    PreloadTransientVaults(coreData);
    MeasureKeyWidth();

    field_2bc = 0;
    field_2c0 = 0;
    field_2c4 = static_cast<void**>(memory::runtime::Allocate(0x320u));
    AllocateMilestones();
    AllocateSpeedTraps();
    FindBountySpawnPoints();
    RefreshZoneIcons();
    RemoveMatchingIcons(0xcu);

    const unsigned marker = str::Hash(kIconMarker);
    // Callback/listener signatures beyond this two-word transport stay opaque.
    using Broadcast = void(void* listener, unsigned hash);
    CodeAt<Broadcast>(0x00727240u)(reinterpret_cast<void*>(&GameplayManager::CreateMatchingEventIcon), marker);
    if (field_118 != 0) {
        SpawnLoadedSectionIcons();
    }
}

void GameplayManager::PreloadTransientVaults(void* source) {
    field_50 = memory::GeneralHeap::Allocate(0x164000u, 0x47u);
    const int pool = memory::GeneralHeap::FindFreePool();
    void* const base = TransientPoolData();
    field_4c = pool;
    memory::GeneralHeap::CreatePool(pool, reinterpret_cast<unsigned>(base), 0x164000u,
                                    kTransientPoolName);
    memory::GeneralHeap::SetDebugFill(TransientPool(), 0);
    unsigned offset = 0;
    for (unsigned index = 0; index < VaultCount(); ++index) {
        GameplayVault* const vault = VaultAtOffset(offset);
        if (vault->image == nullptr) {
            vault->PreloadTransient(source, static_cast<unsigned>(TransientPool()));
        }
        offset += 0x40u;
    }
}

void GameplayManager::LoadVault(GameplayVault* request) {
    GameplayVault* const outgoing = secondaryVault;
    void* destination;
    if ((request->flags & 2u) != 0) {
        if (outgoing != nullptr) {
            outgoing->Unload();
            secondaryVault = nullptr;
        }
        GameplayVault* const second = primaryVault;
        if (second != nullptr) {
            second->Unload();
            primaryVault = nullptr;
        }
        destination = primaryData;
        primaryVault = request;
    } else {
        if (outgoing != nullptr) {
            outgoing->Unload();
            secondaryVault = nullptr;
        }
        destination = secondaryData;
        secondaryVault = request;
    }

    file::BFile* const opened = file::BFileSystem::Open(dataPath, 1, 1);
    inputFile = opened;
    // MoveMark64d950 accepts null. The BFile member itself requires a receiver.
    const int dataOffset = static_cast<int>(request->dataOffset);
    if (opened != nullptr) {
        opened->Seek(dataOffset, 0);
    }
    file::Read(inputFile, destination, static_cast<int>(request->dataSize));
    const int imageOffset = static_cast<int>(request->imageOffset);
    file::BFile* const again = inputFile;
    if (again != nullptr) {
        again->Seek(imageOffset, 0);
    }
    file::Read(inputFile, sharedImageData, static_cast<int>(request->imageSize));
    file::Close(inputFile);

    void* const imageData = sharedImageData;
    inputFile = nullptr;
    request->LoadSpans(destination, imageData);
    if (field_118 != 0) {
        RefreshEntryRefs();
    }
}

}  // namespace nfs::attrib
