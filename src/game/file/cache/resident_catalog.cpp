#include "game/file/cache/resident_catalog.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace {
ListNode* ImageHead() {
    return reinterpret_cast<ListNode*>(NFS_AT_INT(bss_00925A90));
}

// Register publishes immutable names/counts; available/data remain live in the
// original records. Keep the first hash match in original registration order.
// Oversized catalogs retain the original scan and allocate no sidecar storage.
struct ResidentIndex {
    static constexpr unsigned kSlots = 8192;
    static constexpr unsigned kFiles = kSlots / 2;
    struct Slot { unsigned key; ResidentFile* file; } slots[kSlots]{};
    ListNode* first = nullptr;
    ListNode* last = nullptr;
    unsigned files = 0;
    bool ready = false;
    volatile bool publishing = false;

    void Invalidate() { ready = false; }
    void Begin() {
        for (auto& slot : slots) slot.file = nullptr;
        files = 0;
        first = last = ImageHead();
        ready = true;
    }
    static unsigned Bucket(unsigned key) {
        return (key * 0x9e3779b9u) >> 19;
    }
    void Append(ResidentImage* image) {
        if (!ready) return;
        const int count = image->count;
        if (count > static_cast<int>(kFiles - files)) {
            Invalidate();
            return;
        }
        auto* const records = reinterpret_cast<ResidentFile*>(image + 1);
        for (int index = 0; index < count; ++index) {
            const unsigned key = records[index].hash;
            unsigned bucket = Bucket(key);
            while (slots[bucket].file && slots[bucket].key != key)
                bucket = (bucket + 1) & (kSlots - 1);
            if (!slots[bucket].file) slots[bucket] = {key, &records[index]};
        }
        if (count > 0) files += static_cast<unsigned>(count);
        first = ImageHead()->next;
        last = ImageHead()->prev;
    }
    ResidentFile* Find(unsigned key) const {
        unsigned bucket = Bucket(key);
        while (slots[bucket].file) {
            if (slots[bucket].key == key) return slots[bucket].file;
            bucket = (bucket + 1) & (kSlots - 1);
        }
        return nullptr;
    }
};
constinit ResidentIndex residentIndex;

containers::RingLinks* NFS_THISCALL __attribute__((force_align_arg_pointer,
                                                no_icf, optimize("no-optimize-sibling-calls")))
ReleaseResidentImageRing(containers::RingLinks* ring) {
    residentIndex.Invalidate();
    return ring->ClearRuntimeNodes();
}

void ReleaseResidentImages() {
    ReleaseResidentImageRing(reinterpret_cast<containers::RingLinks*>(ImageHead()));
}

int InitializeResidentImages() {
    residentIndex.Invalidate();
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(ImageHead()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseResidentImages);
}

}  // namespace
unsigned ResidentFileCatalog::PathKey(const char* path) {
    unsigned hash = 0xffffffffu;
    // A null path has the same key as an empty path.
    if (path == nullptr) return hash;
    for (; *path != '\0'; ++path) {
        unsigned char c = static_cast<unsigned char>(*path);
        if (c >= 'a' && c <= 'z') c &= 0x5Fu;
        if (c == '/') c = '\\';
        hash = hash * 33u + c;
    }
    return hash;
}


void ResidentFileCatalog::Register(ResidentImage* image) {
    ListNode* const head = ImageHead();
    if (residentIndex.publishing) residentIndex.Invalidate();
    residentIndex.publishing = true;
    if (head->next == head && head->prev == head) residentIndex.Begin();
    else if (head->next != residentIndex.first || head->prev != residentIndex.last)
        residentIndex.Invalidate();
    ListNode* const tail = head->prev;
    tail->next = &image->link;
    head->prev = &image->link;
    image->link.prev = tail;
    image->link.next = head;
    auto* const files = reinterpret_cast<ResidentFile*>(image + 1);
    for (int index = 0; index < ::nfs::Opaque(image)->count; ++index) {
        files[index].data = reinterpret_cast<void*>(
            files[index].offset + reinterpret_cast<unsigned>(image));
    }
    residentIndex.Append(image);
    residentIndex.publishing = false;
}
void ResidentFileCatalog::Refresh() {
    // A native fault during preparation must not expose a partial index.
    residentIndex.publishing = true;
    residentIndex.Begin();
    ListNode* const head = ImageHead();
    unsigned images = 0;
    for (ListNode* node = head->next; node != head; node = node->next) {
        if (++images > ResidentIndex::kFiles) {
            residentIndex.Invalidate();
            break;
        }
        residentIndex.Append(reinterpret_cast<ResidentImage*>(node));
        if (!residentIndex.ready) break;
    }
    residentIndex.publishing = false;
}
ResidentFile* ResidentFileCatalog::Find(const char* path) {
    const unsigned key = PathKey(path);
    ListNode* const head = ImageHead();
    if (residentIndex.ready && !residentIndex.publishing &&
        head->next == residentIndex.first && head->prev == residentIndex.last)
        return residentIndex.Find(key);
    for (ListNode* node = head->next; node != head; node = node->next) {
        auto* const image = reinterpret_cast<ResidentImage*>(node);
        auto* const files = reinterpret_cast<ResidentFile*>(image + 1);
        for (int index = 0; index < image->count; ++index) {
            if (files[index].hash == key) return &files[index];
        }
    }
    return nullptr;
}
unsigned PathHash(const char* path) { return ResidentFileCatalog::PathKey(path); }
ResidentFile* FindResident(const char* path) { return ResidentFileCatalog::Find(path); }
void AddMemoryFile(void* image) {
    ResidentFileCatalog::Register(static_cast<ResidentImage*>(image));
}
}  // namespace nfs::file
NFS_BIND_CODE(0x0064cf20, nfs::file::PathHash);
NFS_DIAGNOSTIC_CODE(0x0064cf20, nfs::file::PathHash);
NFS_BIND_CODE(0x0065aa50, nfs::file::FindResident);
NFS_DIAGNOSTIC_CODE(0x0065aa50, nfs::file::FindResident);
NFS_BIND_CODE(0x0065aa00, nfs::file::AddMemoryFile);
NFS_DIAGNOSTIC_CODE(0x0065aa00, nfs::file::AddMemoryFile);

NFS_BIND_CODE(0x0065ed40, nfs::file::ReleaseResidentImageRing);
NFS_DIAGNOSTIC_CODE(0x0065ed40, nfs::file::ReleaseResidentImageRing);
NFS_BIND_CODE(0x00886f20, nfs::file::InitializeResidentImages);
NFS_DIAGNOSTIC_CODE(0x00886f20, nfs::file::InitializeResidentImages);
