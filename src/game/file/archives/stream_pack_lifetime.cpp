#include "game/file/archives/archive_resource_storage.h"
#include "game/memory/pools/slotpool.h"
#include "game/string/shared_string_pool.h"
#include "game/file/archives/resource_file.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/stream_pack_header_loading.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/bfile_system.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/pools/objpool.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"


namespace nfs::file {
struct __attribute__((may_alias)) StreamPackAcquireArguments {
    const char* name;
    StreamRequestDoneFn* done;
    void* context;
    unsigned flags;
};
static_assert(sizeof(StreamPackAcquireArguments) == 0x10);
namespace {
template<class T> volatile T& Cell(void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        Opaque(static_cast<unsigned char*>(object) + offset));
}
struct PackRing {
    void* loader;
    void* Head() const { return static_cast<unsigned char*>(loader) + 0x18; }
    StreamPackPrefix* First() const { return Cell<StreamPackPrefix*>(loader, 0x18); }
    void CountUp() const { Cell<unsigned>(loader, 0x2c) = Cell<unsigned>(loader, 0x2c) + 1u; }
    void CountDown() const { Cell<unsigned>(loader, 0x2c) = Cell<unsigned>(loader, 0x2c) - 1u; }
    void Append(StreamPackPrefix* pack) const {
        void* const tail = Cell<void*>(loader, 0x1c);
        Cell<void*>(tail, 0) = pack;
        Cell<void*>(loader, 0x1c) = pack;
        Cell<void*>(pack, 4) = tail;
        Cell<void*>(pack, 0) = Head();
        CountUp();
    }
};
void Unlink(StreamPackPrefix* pack) {
    void* const next = Cell<void*>(pack, 0);
    void* const previous = Cell<void*>(pack, 4);
    Cell<void*>(previous, 0) = next;
    Cell<void*>(next, 4) = previous;
}
memory::SlotPool* PackPool() {
    return Cell<memory::SlotPool*>(reinterpret_cast<void*>(::nfs::file::kStreamingPackPool.Address()), 0);
}
void ReleaseName(const char* name) {
    str::SharedStringPool::Current().Release(name);
}
void ReturnPack(StreamPackPrefix* pack) {
    PackPool()->ReleaseObject(pack);
}
StreamRequestPrefix* CreateRequest(StreamPackAcquireArguments& arguments) {
    auto* request = static_cast<StreamRequestPrefix*>(memory::HeapAlloc(0x10, 0x40));
    if (request == nullptr) return nullptr;
    // Native holds done before clearing storage, but reads context after it.
    auto* const done = Cell<StreamRequestDoneFn*>(&arguments, 4);
    FillWords(request, 0, 4);
    void* const context = Cell<void*>(&arguments, 8);
    Cell<StreamRequestDoneFn*>(request, 8) = done;
    Cell<void*>(request, 0xc) = context;
    return request;
}
StreamPackPrefix* CreatePack(StreamPackAcquireArguments& arguments,
        StreamRequestPrefix* request, volatile int& sizeCell, int& readSize) {
    auto* pack = static_cast<StreamPackPrefix*>(PackPool()->Allocate());
    if (pack == nullptr) return nullptr;
    const char* const name = Cell<const char*>(&arguments, 0);
    FillWords(pack, 0, 0x11);
    const char* const shared = str::SharedStringPool::Current().Allocate(name);
    readSize = sizeCell;
    Cell<const char*>(pack, 8) = shared;
    const unsigned short flags = Cell<unsigned short>(&arguments, 0xc);
    Cell<unsigned short>(pack, 0xc) = flags;
    Cell<unsigned>(pack, 0x18) = 0;
    Cell<unsigned>(pack, 0x38) = 1;
    Cell<void*>(pack, 0x10) = request;
    return pack;
}
void RollBackUnposted(PackRing ring, StreamPackPrefix* pack, StreamRequestPrefix* request) {
    Unlink(pack);
    ring.CountDown();
    ReleaseName(Cell<const char*>(pack, 8));
    ReturnPack(pack);
    memory::HeapFree(request);
}
void PostHeaderRead(void* loader, StreamPackPrefix* pack, StreamRequestPrefix* request,
                    int size, void* buffer) {
    Cell<void*>(pack, 0x1c) = buffer;
    Cell<int>(request, 0) = size;
    const char* const name = Cell<const char*>(pack, 8);
    void* const destination = Cell<void*>(pack, 0x1c);
    QueuedFileService::QueueWithExtra(destination, name, 0, static_cast<unsigned>(size),
        reinterpret_cast<unsigned>(&StreamPackHeaderLoading::HeaderRead),
        loader, reinterpret_cast<unsigned>(pack), nullptr);
}
// This chain belongs to the current deferred-retirement policy. It suppresses
// recursive destruction while still allowing callbacks to acquire references.
struct ActiveRetirement {
    void* pack;
    ActiveRetirement* previous;
};
ActiveRetirement* activeRetirement = nullptr;
bool IsRetiring(void* pack) {
    for (auto* active = activeRetirement; active != nullptr; active = active->previous)
        if (active->pack == pack) return true;
    return false;
}
bool HasPendingRead(StreamPackPrefix* pack) {
    return Cell<void*>(pack, 0x10) != nullptr || Cell<unsigned>(pack, 0x2c) != 0;
}
void ReleaseStorage(PackRing ring, StreamPackPrefix* pack) {
    // Current policy removes publication before notification. Native notifies
    // first; retain the existing reentry policy instead of changing it here.
    Unlink(pack);
    Cell<StreamPackUnloadHeaderFn*>(ring.loader,
        offsetof(StreamPackLoaderConfiguration, unloadPack))(pack);
    void* const buffer = Cell<void*>(pack, 0x1c);
    if (buffer != nullptr) memory::HeapFree(buffer);
    auto* const resource = Cell<ResourceFile*>(pack, 0x20);
    if (resource != nullptr) ResourceFile::Unload(resource);
    ReleaseName(Cell<const char*>(pack, 8));
    ReturnPack(pack);
    ring.CountDown();
}
}  // namespace

StreamPackPrefix* StreamPackLifetime::Acquire(void*, const char*, StreamRequestDoneFn*,
                                             void*, unsigned) {
    // Native scratch S-4 is live across Close/SharedName callbacks. Borrow
    // both that cell and the original argument cells rather than snapshots.
    asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tpop %%ecx\n\tret $16"
                 :: "i"(&StreamPackLifetime::AcquireEntry) : "memory");
}
StreamPackPrefix* StreamPackLifetime::AcquireEntry(void* loader,
        StreamPackAcquireArguments* arguments, volatile int* sizeCell) {
    const char* const name = Cell<const char*>(arguments, 0);
    auto* found = static_cast<StreamPackPrefix*>(StreamPackRegistry::FindByNameThenPromote(loader, name));
    if (found != nullptr) {
        Cell<unsigned>(found, 0x38) = Cell<unsigned>(found, 0x38) + 1u;
        return found;
    }
    BFile* const file = BFileSystem::Open(name, 1, 1);
    if (file == nullptr) return nullptr;
    const int measuredSize = BFile::Size(file);
    *sizeCell = measuredSize;
    BFileSystem::Close(file);
    if (measuredSize <= 0x40) return nullptr;
    StreamRequestPrefix* const request = CreateRequest(*arguments);
    if (request == nullptr) return nullptr;
    int readSize;
    StreamPackPrefix* const pack = CreatePack(*arguments, request, *sizeCell, readSize);
    if (pack == nullptr) { memory::HeapFree(request); return nullptr; }
    PackRing ring{loader};
    ring.Append(pack);
    if (readSize >= 0x8000) readSize = 0x8000;
    void* const buffer = memory::HeapAlloc(static_cast<unsigned>(readSize), 0x2040);
    if (buffer == nullptr) { RollBackUnposted(ring, pack, request); return nullptr; }
    PostHeaderRead(loader, pack, request, readSize, buffer);
    return pack;
}
int StreamPackLifetime::Release(void* loader, const char* name) {
    // Native holds the incoming name across the lookup's ring writes.
    const char* const heldName = Opaque(name);
    auto* const pack = static_cast<StreamPackPrefix*>(StreamPackRegistry::FindByNameThenPromote(loader, heldName));
    if (pack == nullptr || Cell<unsigned>(pack, 0x38) == 0) return 0;
    Cell<unsigned>(pack, 0x38) = Cell<unsigned>(pack, 0x38) - 1u;
    if (Cell<unsigned>(pack, 0x38) != 0) return 1;
    if (IsRetiring(pack) || HasPendingRead(pack)) return 1;
    ActiveRetirement active{pack, activeRetirement};
    activeRetirement = &active;
    Cell<unsigned char>(pack, 0xe) = 0;
    StreamPackEntryResidency::ReleasePackEntries(loader, heldName);
    if (Cell<unsigned>(pack, 0x38) == 0 && !HasPendingRead(pack))
        ReleaseStorage({loader}, pack);
    activeRetirement = active.previous;
    return 1;
}
void StreamPackLifetime::RetireIfUnreferenced(void* borrowedPack) {
    if (borrowedPack == nullptr || IsRetiring(borrowedPack)) return;
    void* const owners[2] = {StreamPackLoaderState::Solid(), StreamPackLoaderState::Texture()};
    for (void* loader : owners) {
        const PackRing ring{loader};
        for (auto* pack = ring.First(); pack != ring.Head();
             pack = Cell<StreamPackPrefix*>(pack, 0)) {
            if (pack != borrowedPack) continue;
            if (Cell<unsigned>(pack, 0x38) == 0 && !HasPendingRead(pack)) {
                Cell<unsigned>(pack, 0x38) = 1;
                Release(loader, Cell<const char*>(pack, 8));
            }
            return;
        }
    }
}
int StreamPackLifetime::AcquireSolid(const char* name, StreamRequestDoneFn* done, void* context, unsigned flags) {
    return Acquire(StreamPackLoaderState::Solid(), name, done, context, flags) != nullptr;
}
int StreamPackLifetime::AcquireTexture(const char* name, StreamRequestDoneFn* done, void* context, unsigned flags) {
    return Acquire(StreamPackLoaderState::Texture(), name, done, context, flags) != nullptr;
}
int StreamPackLifetime::ReleaseSolid(const char* name) { return Release(StreamPackLoaderState::Solid(), name); }
int StreamPackLifetime::ReleaseTexture(const char* name) { return Release(StreamPackLoaderState::Texture(), name); }
}  // namespace nfs::file

NFS_BIND_CODE(0x00506a60, nfs::file::StreamPackLifetime::Release);
NFS_DIAGNOSTIC_CODE(0x00506a60, nfs::file::StreamPackLifetime::Release);
