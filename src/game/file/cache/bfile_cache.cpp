#include "game/file/cache/bfile_cache.h"
#include "game/file/bfile_system.h"
#include "game/file/bfile_backend.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/file/filesystem/disculatordriver.h"
#include "game/string/string.h"
#include "game/string/shared_string_pool.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include <new>


namespace nfs::file {
namespace {
ListNode* CacheHead() {
    return reinterpret_cast<ListNode*>(NFS_AT_INT(bss_00925B28));
}
void NFS_THISCALL DestroyCachedBackend(void* node) {
    BFileCache::DestroyEntry(static_cast<CacheEntry*>(node));
}

void NFS_THISCALL ReleaseBackendCache(containers::RingLinks* ring) {
    ring->DrainPooled(&DestroyCachedBackend, reinterpret_cast<memory::ObjPool**>(kPool));
}

void ReleaseCachedBackends() {
    ReleaseBackendCache(reinterpret_cast<containers::RingLinks*>(CacheHead()));
}

int InitializeBackendCache() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(CacheHead()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseCachedBackends);
}

unsigned& EntryCount() {
    return *reinterpret_cast<unsigned*>(NFS_AT_INT(bss_00925918));
}
CacheEntry* FirstUnused() {
    ListNode* const head = CacheHead();
    for (ListNode* node = head->next; node != head; node = node->next) {
        auto* const entry = reinterpret_cast<CacheEntry*>(node);
        if (entry->refs == 0) return entry;
    }
    return nullptr;
}
void Unlink(CacheEntry* entry) {
    ListNode* const next = entry->link.next;
    ListNode* const previous = entry->link.prev;
    previous->next = next;
    next->prev = previous;
}
void ReleaseUnlinked(CacheEntry* entry) {
    BFileCache::DestroyEntry(entry);
    (*kPool)->ReleaseObject(entry);
}
struct Creation {
    void* storage;
    const char* name;
    void* backend;
    unsigned lengthBits;
    volatile bool complete = false;
};
void ConstructAndLink(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    CacheEntry* entry = static_cast<CacheEntry*>(creation.storage);
    if (entry != nullptr) {
        entry = BFileCache::ConstructEntry(entry, creation.name,
                                          creation.backend, creation.lengthBits);
    }
    // The original publishes NULL to the tail before its failing NULL store.
    entry = ::nfs::Opaque(entry);
    ListNode* const head = CacheHead();
    ListNode* const tail = head->prev;
    tail->next = reinterpret_cast<ListNode*>(entry);
    head->prev = reinterpret_cast<ListNode*>(entry);
    entry->link.prev = tail;
    entry->link.next = head;
    __asm__ volatile("" : : : "memory");
    creation.complete = true;
}
void ReleaseFailedCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (!creation.complete) (*kPool)->ReleaseObject(creation.storage);
}
}  // namespace

CacheEntry* BFileCache::Touch(const char* name) {
    ListNode* const head = CacheHead();
    for (ListNode* node = head->next; node != head; node = node->next) {
        auto* const entry = reinterpret_cast<CacheEntry*>(node);
        if (str::Compare(entry->name, name) == 0) {
            entry->link.next->prev = entry->link.prev;
            entry->link.prev->next = entry->link.next;
            ListNode* const tail = head->prev;
            tail->next = &entry->link;
            head->prev = &entry->link;
            entry->link.prev = tail;
            entry->link.next = head;
            return entry;
        }
    }
    return nullptr;
}

CacheEntry* BFileCache::ConstructEntry(void* storage, const char* name,
                                      void* backend, unsigned lengthBits) {
    auto* const entry = ::new (storage) CacheEntry;
    EntryCount() += 1u;
    entry->refs = 0;
    entry->backend = backend;
    entry->length = static_cast<int>(lengthBits);
    entry->name = str::SharedStringPool::Current().Allocate(name);
    return entry;
}

CacheEntry* BFileCache::Create(const char* name, void* backend, unsigned lengthBits) {
    while (static_cast<int>(EntryCount()) >= 4) {
        CacheEntry* const victim = FirstUnused();
        if (victim == nullptr) break;
        Unlink(victim);
        ReleaseUnlinked(victim);
    }
    Creation creation{(*kPool)->Allocate(), name, backend, lengthBits};
    // 65e668 arms state0 after allocation; funclet87a110 -> 64d0a0 frees
    // only the raw block, through the current pool, even after linking starts.
    platform::RunWithRuntimeCleanup(ConstructAndLink, ReleaseFailedCreation, &creation);
    return static_cast<CacheEntry*>(creation.storage);
}

void BFileCache::DestroyEntry(CacheEntry* entry) {
    EntryCount() -= 1u;
    FileOperations::OnDone(
        FileRequests::Close(static_cast<FileHandleRecord*>(entry->backend), 100, 0),
        &DisculatorDriver::CompleteClose);
    str::SharedStringPool::Current().Release(entry->name);
}

bool BFileCache::EvictOne() {
    CacheEntry* const entry = FirstUnused();
    if (entry == nullptr) return false;
    Unlink(entry);
    ReleaseUnlinked(entry);
    return true;
}
void BFileCache::EvictUnused() {
    for (;;) {
        CacheEntry* const entry = FirstUnused();
        if (entry == nullptr) return;
        Unlink(entry);
        ReleaseUnlinked(entry);
    }
}
void BFileCache::Drop(const char* name) {
    CacheEntry* const entry = Touch(name);
    if (entry == nullptr) return;
    Unlink(entry);
    ReleaseUnlinked(entry);
}
}  // namespace nfs::file

namespace nfs::file {
CacheEntry* TouchCached(const char* name) { return BFileCache::Touch(name); }
void NFS_THISCALL CacheEntryDestroy(CacheEntry* entry) { BFileCache::DestroyEntry(entry); }
bool EvictOneCached() { return BFileCache::EvictOne(); }
void EvictAllCached_65d860(unsigned) { BFileCache::EvictUnused(); }
void* Add_65e610(const char* name, void* backend, unsigned lengthBits) {
    return BFileCache::Create(name, backend, lengthBits);
}
void* NFS_THISCALL Construct_65aae0(void* storage, const char* name,
                                    void* backend, unsigned lengthBits) {
    return BFileCache::ConstructEntry(storage, name, backend, lengthBits);
}
}
namespace nfs::sweep23 {
void DropCached_65abf0(const char* name) { file::BFileCache::Drop(name); }
}
NFS_BIND_CODE(0x0065ab60, nfs::file::TouchCached);
NFS_DIAGNOSTIC_CODE(0x0065ab60, nfs::file::TouchCached);
NFS_BIND_CODE(0x0065ab20, nfs::file::CacheEntryDestroy);
NFS_DIAGNOSTIC_CODE(0x0065ab20, nfs::file::CacheEntryDestroy);
NFS_BIND_CODE(0x0065d810, nfs::file::EvictOneCached);
NFS_DIAGNOSTIC_CODE(0x0065d810, nfs::file::EvictOneCached);
NFS_BIND_CODE(0x0065d860, nfs::file::EvictAllCached_65d860);
NFS_DIAGNOSTIC_CODE(0x0065d860, nfs::file::EvictAllCached_65d860);
NFS_BIND_CODE(0x0065e610, nfs::file::Add_65e610);
NFS_DIAGNOSTIC_CODE(0x0065e610, nfs::file::Add_65e610);
NFS_BIND_CODE(0x0065aae0, nfs::file::Construct_65aae0);
NFS_DIAGNOSTIC_CODE(0x0065aae0, nfs::file::Construct_65aae0);
NFS_BIND_CODE(0x0065abf0, nfs::sweep23::DropCached_65abf0);
NFS_DIAGNOSTIC_CODE(0x0065abf0, nfs::sweep23::DropCached_65abf0);
NFS_BIND_CODE(0x0065ac30, nfs::sweep23::DropCached_65abf0);
NFS_DIAGNOSTIC_CODE(0x0065ac30, nfs::sweep23::DropCached_65abf0);

NFS_BIND_CODE(0x0065c960, nfs::file::ReleaseBackendCache);
NFS_DIAGNOSTIC_CODE(0x0065c960, nfs::file::ReleaseBackendCache);
NFS_BIND_CODE(0x00886f40, nfs::file::InitializeBackendCache);
NFS_DIAGNOSTIC_CODE(0x00886f40, nfs::file::InitializeBackendCache);
