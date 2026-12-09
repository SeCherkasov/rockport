#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/save/memory_card.h"
#include "platform/imports.h"
#include "game/frontend/engine/fengine.h"
#include "game/string/string.h"
#include "platform/files.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL SetFlag_56d7c0(void*, unsigned char);
void* PostLocalisedText_598a60(void*, void*, void*, void*, void*, unsigned, ...);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}

struct LegacySaveScanWorkspace {
    char path[0x100];
    unsigned char entry[0x140];
};
static_assert(offsetof(LegacySaveScanWorkspace, entry) == 0x100);
static_assert(sizeof(LegacySaveScanWorkspace) == 0x240);

struct __attribute__((may_alias)) EngineReference {
    FEngine* engine;
};
using FolderPath = long NFS_STDCALL(void*, int, void*, unsigned long, char*);

void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}
}  // namespace

void MemoryCard::BeginLegacySaveScan() {
    static_cast<volatile MemoryCard*>(this)->legacyScanPending = 1;
    DetectLegacySaveFiles();
}

void MemoryCard::BuildLegacySavePattern(char* path) {
    // Keep the mutable import slot in the call path, as at native 518B5A.
    auto* const folderPath = *reinterpret_cast<FolderPath**>(NFS_IMPORT_AT(SHGetFolderPathA));
    folderPath(nullptr, 0x801c, nullptr, 0, path);
    str::Concat(path, path, reinterpret_cast<const char*>(NFS_AT(rdata_0089B6E0, 0x14)));
    str::Concat(path, path, reinterpret_cast<const char*>(NFS_AT(rdata_0089B6E0)));
    str::Concat(path, path, reinterpret_cast<const char*>(NFS_AT(saveDirectorySearchSuffix)));
}

void MemoryCard::ScanLegacySavePattern(char* path, void* entry) {
    void* const search = platform::files::FindFirst(path, entry);
    if (search == Word(~0u)) {
        return;
    }

    // The callback is captured once after FindFirst, not after each entry.
    auto* const next = platform::files::CaptureFindNext();
    unsigned count = 1;
    if (next(search, entry) != 0) {
        do {
            ++count;
        } while (next(search, entry) != 0);
        if (count > 2) {
            // The callback may replace the global card; this is not `this`.
            volatile MemoryCard* const card = Global<MemoryCard*>(NFS_AT(bss_0091CB20));
            card->ownsUnderground2 = 1;
        }
    }
    platform::files::CloseSearch(search);
}

void MemoryCard::DetectLegacySaveFiles() {
    LegacySaveScanWorkspace workspace;
    BuildLegacySavePattern(workspace.path);
    ScanLegacySavePattern(workspace.path, workspace.entry);
    PublishLegacySaveStatus();
}

void MemoryCard::AnnounceLegacySaveOwnership() {
    volatile EngineReference* const registry = Global<EngineReference*>(NFS_AT(publishedFrontendController));
    const unsigned chain = reinterpret_cast<unsigned>(registry->engine) +
                           offsetof(FEngine, activePackages);
    if (chain != 0) {
        auto* const packages = reinterpret_cast<volatile FEPackageList*>(chain);
        FEPackage* package = packages->head;
        while (package != nullptr) {
            registry->engine->QueueMessage(Word(0x7e998e5e), nullptr, package,
                                           Word(~0u), nullptr);
            package = static_cast<volatile FEPackage*>(package)->next;
        }
    }

    void* const empty = Word(NFS_AT(sharedZeroSentinel));
    PostLocalisedText_598a60(empty, empty, Word(2), Word(0x417b2601),
                           Word(0x34dc1bec), 0xc5e2beac);
}

void MemoryCard::PublishLegacySaveStatus() {
    volatile MemoryCard* const card = this;
    const unsigned char owned = card->ownsUnderground2;
    card->legacyScanPending = 0;
    if (owned != 0) {
        AnnounceLegacySaveOwnership();
    }

    void* const profile = Global<void*>(NFS_AT(bss_0091CF90));
    void* const detail = At<void*>(profile, 0x10);
    const unsigned char freshOwned = card->ownsUnderground2;
    SetFlag_56d7c0(static_cast<unsigned char*>(detail) + 0xa8, freshOwned);
}
}  // namespace nfs::frontend
