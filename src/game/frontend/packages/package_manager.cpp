#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/original_data/owned_record_names.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/packages/fepackage.h"
#include "game/file/archives/block_decompression.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
unsigned Hash(const char* text);
int CompareNoCase(const char* first, const char* second);
}
namespace nfs::memory {
void* HeapAlloc(unsigned bytes, unsigned flags);
void HeapFree(void* block);
}
namespace nfs::frontend {
void* NFS_THISCALL PostZero_516a20(void* self);
void NFS_THISCALL RelayIndexedMessage_5724d0(
    void* self, unsigned first, unsigned second, unsigned third, unsigned key);

namespace {
template<class T>
volatile T& ReadGlobal(unsigned address) {
    return *OpaqueAt<volatile T>(address);
}

struct __attribute__((may_alias)) ImagePrefix {
    unsigned magic;
    unsigned unk_04;
    unsigned format;
    unsigned unk_0c;
    unsigned version;
    unsigned char unk_14[0x14];
    char name[1];
};
static_assert(offsetof(ImagePrefix, name) == 0x28);

void DeleteRecord(FEPackageData* record) {
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const table = *reinterpret_cast<Delete***>(record);
    (*table[0])(record, 1);
}

struct RecordCreation {
    void* allocation;
    FEPackageChunk* header;
    FEPackageDataLink* result = nullptr;
    volatile bool armed = true;
};

void ConstructAndAppend(void* payload) {
    auto& creation = *static_cast<RecordCreation*>(payload);
    FEPackageDataLink* link = nullptr;
    if (creation.allocation != nullptr) {
        FEPackageData* const record =
            static_cast<FEPackageData*>(creation.allocation)->Initialize(
                creation.header);
        if (record != nullptr) {
            link = &record->link;
        }
    }
    FEPackageManager* const manager = FEPackageManager::Current();
    FEPackageDataLink* const tail = manager->records.previous;
    FEPackageDataLink* const head = &manager->records;
    tail->next = link;
    head->previous = link;
    // Native still performs these stores after a null allocation.
    link = Opaque(link);
    link->next = head;
    link->previous = tail;
    creation.result = link;
    creation.armed = false;
}

void ReleaseFailedRecord(void* payload) {
    auto& creation = *static_cast<RecordCreation*>(payload);
    if (creation.armed) {
        creation.armed = false;
        using Release = void(void*, unsigned, unsigned);
        ::nfs::memory::runtime::Release(creation.allocation);
    }
}
}  // namespace

FEPackageData* FEPackageDataLink::Record(FEPackageDataLink* link) {
    return link != nullptr
        ? reinterpret_cast<FEPackageData*>(reinterpret_cast<unsigned>(link) - 4u)
        : nullptr;
}

void NFS_THISCALL FEPackageDataLink::Clear(FEPackageDataLink* head) {
    FEPackageDataLink* node = head->next;
    while (node != head) {
        FEPackageDataLink* const after = node->next;
        FEPackageDataLink* const before = node->previous;
        before->next = after;
        after->previous = before;
        // Clear subtracts four even from null; Record's null adjustment differs.
        auto* const record = reinterpret_cast<FEPackageData*>(
            reinterpret_cast<unsigned>(node) - 4u);
        if (record != nullptr) {
            DeleteRecord(record);
        }
        node = head->next;
    }
}

FEPackageManager* FEPackageManager::Current() {
    return ReadGlobal<FEPackageManager*>(NFS_AT(bss_0091D21C));
}

FEPackageManager* FEPackageManager::EnsureCurrent() {
    FEPackageManager* const current = Current();
    if (current != nullptr) {
        return current;
    }
    auto* const manager = static_cast<FEPackageManager*>(
        ::nfs::memory::runtime::Allocate(sizeof(FEPackageManager)));
    if (manager == nullptr) {
        ReadGlobal<FEPackageManager*>(NFS_AT(bss_0091D21C)) = nullptr;
        return nullptr;
    }
    manager->Initialize();
    ReadGlobal<FEPackageManager*>(NFS_AT(bss_0091D21C)) = manager;
    return manager;
}

FEPackageManager* FEPackageManager::Initialize() {
    static_cast<volatile FEPackageManager*>(this)->table =
        NFS_AT(iconPanelAndPackageTables, 8);
    records.next = &records;
    records.previous = &records;
    return this;
}

void NFS_THISCALL FEPackageManager::Destroy(FEPackageManager* self) {
    static_cast<volatile FEPackageManager*>(self)->table =
        NFS_AT(iconPanelAndPackageTables, 8);
    FEPackageDataLink::Clear(&self->records);
}

__attribute__((naked, noipa)) FEPackageManager* NFS_THISCALL
FEPackageManager::DeleteEntry(FEPackageManager*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&Destroy, &memory::runtime::ReleaseUnspecified);
}

const char* FEPackageManager::BaseName(const char* path) {
    const char* cursor = path + CodeAt<int(const char*)>(0x00460c50u)(path);
    while (cursor != path) {
        if (*cursor == '\\') {
            return cursor + 1;
        }
        --cursor;
    }
    return cursor;
}

unsigned FEPackageManager::RecordNameHash(FEPackageData* record) {
    auto* const fields = static_cast<volatile FEPackageData*>(record);
    FEPackageChunk* const chunk = fields->header;
    const auto kind = static_cast<ImageKind>(
        static_cast<volatile FEPackageChunk*>(chunk)->kind);
    unsigned hash = 0;
    if (kind == ImageKind::Raw) {
        auto* const image = static_cast<volatile ImagePrefix*>(fields->image);
        if (image->magic == 0xe76e4546u &&
            image->format == 0x64486b50u && image->version >= 0x20000u) {
            hash = str::HashUpperUnsigned(const_cast<const char*>(image->name));
        }
    } else if (kind == ImageKind::Compressed) {
        hash = static_cast<volatile FEPackageChunk*>(chunk)->unk_08;
    }
    return hash;
}

void FEPackageManager::PromoteRecord(FEPackageData* record) {
    FEPackageDataLink* const link = &record->link;
    FEPackageDataLink* const after = link->next;
    FEPackageDataLink* const before = link->previous;
    before->next = after;
    after->previous = before;
    FEPackageDataLink* const front = records.next;
    records.next = link;
    front->previous = link;
    link->previous = &records;
    link->next = front;
}

FEPackageData* FEPackageManager::FindData(const char* path) {
    const unsigned wanted = str::HashUpperUnsigned(BaseName(path));
    FEPackageDataLink* node = records.next;
    while (node != &records) {
        FEPackageData* const record = FEPackageDataLink::Record(node);
        auto* const fields = static_cast<volatile FEPackageData*>(record);
        if (RecordNameHash(record) == wanted) {
            PromoteRecord(record);
            return record;
        }
        node = fields->link.next;
    }
    return nullptr;
}

FEPackageData* FEPackageManager::FindByHeader(const FEPackageChunk* chunk) {
    FEPackageDataLink* link = records.next;
    while (link != &records) {
        FEPackageData* const record = FEPackageDataLink::Record(link);
        auto* const fields = static_cast<volatile FEPackageData*>(record);
        if (fields->header == chunk) {
            return record;
        }
        link = fields->link.next;
    }
    return nullptr;
}

FEPackage* FEPackageManager::FindPackage(const char* name) {
    FEPackageData* const record = FindData(name);
    return record == nullptr ? nullptr
        : static_cast<volatile FEPackageData*>(record)->package;
}

void* FEPackageManager::Image(const char* name) {
    FEPackageData* const record = FindData(name);
    if (record == nullptr) {
        return nullptr;
    }
    auto* const fields = static_cast<volatile FEPackageData*>(record);
    FEPackageChunk* const chunk = fields->header;
    const auto kind = static_cast<ImageKind>(
        static_cast<volatile FEPackageChunk*>(chunk)->kind);
    if (kind == ImageKind::Raw) {
        return fields->image;
    }
    if (kind != ImageKind::Compressed) {
        return nullptr;
    }
    void* const packed = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(chunk) + 0xcu);
    // The packed header's size word is eight bytes after packed.
    const unsigned bytes = *reinterpret_cast<volatile unsigned*>(
        reinterpret_cast<unsigned>(packed) + 8u);
    void* const image = memory::HeapAlloc(bytes, 0);
    fields->image = image;
    file::BlockDecompressor::Decode(packed, image);
    return fields->image;
}

FEPackageDataLink* FEPackageManager::AddHeaderToCurrent(FEPackageChunk* chunk) {
    void* const allocation = memory::runtime::Allocate(0x38);
    RecordCreation creation{allocation, chunk};
    platform::RunWithRuntimeCleanup(
        ConstructAndAppend, ReleaseFailedRecord, &creation);
    return creation.result;
}

bool FEPackageManager::SetCurrentArgument(unsigned nameWord, unsigned argumentWord) {
    FEPackageData* const record = Current()->FindData(
        reinterpret_cast<const char*>(nameWord));
    if (record == nullptr) {
        return false;
    }
    static_cast<volatile FEPackageData*>(record)->argument = argumentWord;
    return true;
}

unsigned FEPackageManager::OnPackageLoaded(FEPackage* package) {
    FEPackageData* const record = FindData(
        static_cast<volatile FEPackage*>(package)->name);
    if (record == nullptr) {
        return 0;
    }
    const unsigned argument = static_cast<volatile FEPackageData*>(record)->argument;
    return record->Activate(package, argument);
}

void FEPackageManager::UnloadByHeader(unsigned headerWord) {
    PostZero_516a20(ReadGlobal<void*>(NFS_AT(publishedFrontendController)));
    FEPackageData* const record = FindByHeader(
        reinterpret_cast<FEPackageChunk*>(headerWord));
    if (record == nullptr) {
        return;
    }
    auto* const fields = static_cast<volatile FEPackageData*>(record);
    fields->unk_10 = 0;
    record->Unload();
    FEPackageDataLink* const before = fields->link.previous;
    FEPackageDataLink* const after = fields->link.next;
    before->next = after;
    after->previous = before;
    DeleteRecord(record);
}

void FEPackageManager::CloseNamed(const FEPackage* holder) {
    FEPackageData* const record = FindData(
        static_cast<const volatile FEPackage*>(holder)->name);
    if (record == nullptr) {
        return;
    }
    auto* const fields = static_cast<volatile FEPackageData*>(record);
    void* const handler = fields->handler;
    if (handler != nullptr) {
        using Delete = void NFS_THISCALL(void*, unsigned);
        (*reinterpret_cast<Delete***>(handler))[0](handler, 1);
    }
    FEPackage* const package = fields->package;
    fields->handler = nullptr;
    if (package != nullptr) {
        static_cast<volatile FEPackage*>(package)->data = nullptr;
    }
    FEPackageChunk* const chunk = fields->header;
    fields->package = nullptr;
    if (static_cast<ImageKind>(
            static_cast<volatile FEPackageChunk*>(chunk)->kind) == ImageKind::Compressed) {
        memory::HeapFree(fields->image);
        fields->image = nullptr;
    }
}

bool FEPackageManager::IsCurrentlyHotChunking() {
    return ReadGlobal<unsigned>(NFS_AT(bss_0092587C)) != 0;
}

bool FEPackageManager::CloseScreen(FEPackageChunk* chunk) {
    const auto kind = static_cast<ImageKind>(
        static_cast<volatile FEPackageChunk*>(chunk)->kind);
    if (kind != ImageKind::Raw && kind != ImageKind::Compressed) {
        return false;
    }
    FEPackageManager* const manager = Current();
    IsCurrentlyHotChunking();
    PostZero_516a20(ReadGlobal<void*>(NFS_AT(publishedFrontendController)));
    FEPackageData* const record = manager->FindByHeader(chunk);
    if (record != nullptr) {
        auto* const fields = static_cast<volatile FEPackageData*>(record);
        fields->unk_10 = 0;
        record->Unload();
        FEPackageDataLink* const after = fields->link.next;
        FEPackageDataLink* const before = fields->link.previous;
        before->next = after;
        after->previous = before;
        DeleteRecord(record);
    }
    return true;
}

int FEPackageManager::SumPageHashes() {
    unsigned total = 0;
    FEPackageDataLink* link = records.next;
    while (link != &records) {
        auto* const record = static_cast<volatile FEPackageData*>(
            FEPackageDataLink::Record(link));
        FEPackage* const package = record->package;
        if (package != nullptr) {
            const char* const name = static_cast<volatile FEPackage*>(package)->name;
            if (str::CompareNoCase(name,
                    reinterpret_cast<const char*>(NFS_AT(rdata_0089B2D8))) != 0) {
                FEPackage* const currentPackage = record->package;
                total += str::Hash(
                    static_cast<volatile FEPackage*>(currentPackage)->name);
            }
        }
        link = record->link.next;
    }
    return std::bit_cast<int>(total);
}

void FEPackageManager::ReleaseAll(int keep) {
    FEPackageDataLink* link = records.next;
    while (link != &records) {
        FEPackageData* const record = FEPackageDataLink::Record(link);
        auto* const fields = static_cast<volatile FEPackageData*>(record);
        if (fields->permanent != 0 && keep == 0) {
            FEPackage* const package = fields->package;
            if (package != nullptr) {
                package->VisitRenderBindings();
            }
        } else {
            record->Unload();
        }
        link = fields->link.next;
    }
}

FEPackageData* FEPackageManager::SetPermanent(const char* name, unsigned short value) {
    FEPackageData* const record = FindData(name);
    if (record != nullptr) {
        static_cast<volatile FEPackageData*>(record)->permanent = value;
    }
    return record;
}

bool FEPackageManager::UsesIdleList(const char* name) {
    FEPackageData* const record = FindData(name);
    return record != nullptr &&
        static_cast<volatile FEPackageData*>(record)->useIdleList != 0;
}

FEPackageData* FEPackageManager::SetUseIdleList(const char* name, unsigned char value) {
    FEPackageData* const record = FindData(name);
    if (record != nullptr) {
        static_cast<volatile FEPackageData*>(record)->useIdleList = value;
    }
    return record;
}

unsigned FEPackageManager::HandlerWord(const char* name) {
    FEPackageData* const record = FindData(name);
    return record != nullptr ? reinterpret_cast<unsigned>(
        static_cast<volatile FEPackageData*>(record)->handler) : 0u;
}

void* FEPackageManager::CurrentHandler(const char* name) {
    FEPackageData* const record = Current()->FindData(name);
    return record != nullptr
        ? static_cast<volatile FEPackageData*>(record)->handler : nullptr;
}

unsigned char FEPackageManager::SetPackageFlag(
    const char* name, unsigned char value) {
    FEPackageData* const record = FindData(name);
    if (record == nullptr) {
        return 0;
    }
    FEPackage* const package = static_cast<volatile FEPackageData*>(record)->package;
    if (package == nullptr) {
        return 0;
    }
    static_cast<volatile FEPackage*>(package)->flag_15 = value;
    return 1;
}

void FEPackageManager::Relay(
    unsigned first, unsigned second, unsigned third, unsigned key) {
    FEPackageDataLink* link = records.next;
    while (link != &records) {
        auto* const record = static_cast<volatile FEPackageData*>(
            FEPackageDataLink::Record(link));
        const unsigned own = reinterpret_cast<unsigned>(record->package);
        if (own != 0 && key == own) {
            void* const handler = record->handler;
            if (handler != nullptr) {
                RelayIndexedMessage_5724d0(handler, first, second, third, key);
            }
        }
        link = record->link.next;
    }
}

void FEPackageManager::NotifyListeners(unsigned key) {
    FEPackageData* gathered[32];
    int count = 0;
    FEPackageDataLink* link = records.next;
    while (link != &records) {
        FEPackageData* const record = FEPackageDataLink::Record(link);
        auto* const fields = static_cast<volatile FEPackageData*>(record);
        FEPackage* const package = fields->package;
        if (package != nullptr && count < 32) {
            if (!(key == 0x9803f6e2u &&
                    static_cast<volatile FEPackage*>(package)->unk_28 == 0)) {
                gathered[count] = record;
                ++count;
            }
        }
        link = fields->link.next;
    }
    for (int i = 0; i < count; ++i) {
        auto* const record = static_cast<volatile FEPackageData*>(gathered[i]);
        FEPackage* const package = record->package;
        if (package == nullptr) {
            continue;
        }
        void* const listener = record->handler;
        if (listener == nullptr) {
            continue;
        }
        using Notify = void NFS_THISCALL(void*, unsigned, int, int, void*);
        CodeAt<Notify>(0x005a4820u)(listener, key, 0, 0, package);
    }
}

void FEPackageManager::Tick() {
    if (input::CursorState::Global().HasChanges()) {
        NotifyListeners(0x9803f6e2u);
    }
    NotifyListeners(0xc98356bau);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00591d50, nfs::frontend::FEPackageManager::EnsureCurrent);
NFS_DIAGNOSTIC_CODE(0x00591d50, nfs::frontend::FEPackageManager::EnsureCurrent);

NFS_BIND_CODE(0x00572070, nfs::frontend::FEPackageManager::Current);
NFS_DIAGNOSTIC_CODE(0x00572070, nfs::frontend::FEPackageManager::Current);
