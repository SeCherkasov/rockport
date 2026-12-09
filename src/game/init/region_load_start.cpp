#include "game/net/sessions/online_manager_storage.h"
#include "game/world/roads/current_track.h"
#include "game/runtime/flow/launch_flags.h"
#include "game/runtime/flow/manager.h"
#include "game/race/session/session_race_settings.h"
#include "game/init/region_load_start.h"
#include "game/init/loader_storage.h"
#include "game/file/async/memory_file.h"
#include "game/runtime/flow/flow_memory_snapshot.h"

#include "core/hook.h"
#include "game/frontend/loading/events.h"
#include "game/memory/allocation/heap.h"
#include "game/world/streaming/carloader.h"
#include "platform/runtime_cleanup.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
int GetSize(const char* path);
unsigned QueueFile_660ee0(unsigned destination, const char* name,
                         unsigned offset, unsigned bytes, unsigned done,
                         unsigned context, unsigned options);
}
namespace nfs::memory {
void* BumpAllocate(unsigned bytes);
void* AccountForBlock(void* block);
}
namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* session);
}
namespace nfs::world {
void* FindByCode_722840(int code);
void InitWorld_7708f0();
void NFS_THISCALL RegionLoader_LoadHandler(void* loader);
}

namespace nfs::init {
namespace {

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

#define REGION_FRAME \
    volatile unsigned frameAnchor = 0; \
    asm volatile("" : : "m"(frameAnchor) : "memory")
#define REGION_X87 \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// The unwind funclet pushes size before reading the original allocation cell.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReleaseEventStorage(void* const volatile* block) {
    REGION_FRAME;
    asm volatile("push $12\n\tmov (%%esi), %%eax\n\tpush %%eax\n\t"
        "call %P[release]\n\tadd $8, %%esp"
        : : "S"(block), [release] "i"(&memory::AccountForBlock)
        : "eax", "ecx", "edx", "cc", "memory", REGION_X87);
}

}  // namespace

struct RegionLoadStart::EventStorage {
    void* volatile block;
    unsigned char volatile credit;
};

// The native thirteen outgoing words span seven immediate calls. Keeping
// their lifetime here preserves the original ADD52 boundary and publications.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
RegionLoadStart::QueueMemoryImage(game::FlowMemorySnapshot* snapshot) {
    REGION_FRAME;
    unsigned heldBytes;
    void* heldBlock;
    asm volatile(
        "mov %c[code], %%eax\n\tpush %%eax\n\t"
        "movl $4, %c[reason]\n\tcall %P[find]\n\t"
        "push $0\n\tmov %%eax, %c[track]\n\tcall %P[free]\n\t"
        "mov %%eax, (%%esi)\n\tcall %P[number]\n\t"
        "push $0\n\tmov %%eax, 8(%%esi)\n\tcall %P[largest]\n\t"
        "push %[path]\n\tmov %%eax, 4(%%esi)\n\tcall %P[size]\n\t"
        "mov %%eax, %%ebx\n\tpush $0x1040\n\tpush %%ebx\n\t"
        "call %P[allocate]\n\tpush $0\n\tmov %%eax, %%edi\n\t"
        "push %%edi\n\tpush %[done]\n\tpush %%ebx\n\tpush $0\n\t"
        "push %[path]\n\tpush %%edi\n\tcall %P[queue]\n\t"
        "add $52, %%esp\n\tmov %%edi, %c[pending]"
        : "=b"(heldBytes), "=D"(heldBlock)
        : "S"(snapshot), [code] "i"(::nfs::race::SessionRaceSettings::Address()),
          [reason] "i"(NFS_AT(publishedGameFlow, 0x20)),
          [track] "i"(NFS_AT(currentTrackRecord)),
          [path] "i"(NFS_AT(rdata_008A9210)),
          [pending] "i"(NFS_AT(bss_009258A0)),
          [done] "i"(&file::MemoryFile::Complete),
          [find] "i"(&world::FindByCode_722840),
          [free] "i"(&memory::HeapTotalFree),
          [number] "i"(&memory::HeapAllocationCount),
          [largest] "i"(&memory::HeapLargestFreeBlock),
          [size] "i"(&file::GetSize), [allocate] "i"(&memory::HeapAlloc),
          [queue] "i"(&file::QueueFile_660ee0)
        : "eax", "ecx", "edx", "cc", "memory", REGION_X87);
    (void)heldBytes;
    (void)heldBlock;
}

bool RegionLoadStart::SelectSinglePlayerPool() {
    unsigned mode;
    if (Global<unsigned>(NFS_AT(bss_00926064)) != 0) {
        mode = Global<unsigned>(NFS_AT(bss_0092607C)) != 0 ? 1u : 0u;
    } else if (static_cast<unsigned char>(race::Pending_735620(
                   reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) != 0) {
        mode = 2;
    } else {
        auto* const settings = Global<unsigned char*>(NFS_AT(bss_0091CF90));
        const unsigned char flags = *reinterpret_cast<volatile unsigned char*>(settings + 0x12c);
        mode = (flags & 4u) != 0 &&
                       *reinterpret_cast<volatile unsigned char*>(settings) == 2
                   ? 1u : 0u;
    }
    return mode == 1;
}

void RegionLoadStart::ConfigureCarPool() {
    const bool singlePlayer = SelectSinglePlayerPool();
    // The default size is read even when the single-player size replaces it.
    unsigned sizeKb = Global<unsigned>(NFS_AT(data_008F7EF0));
    if (singlePlayer) {
        sizeKb = Global<unsigned>(NFS_AT(data_008F7EF4));
    }
    if (Global<unsigned>(NFS_AT(reducedStreamingBudget)) != 0) {
        sizeKb -= 0x100u;
    }
    auto& cars = world::CarLoader::Current();
    cars.SetMemoryPoolSize(__builtin_bit_cast(int, sizeKb << 10));
    cars.SetLoadingMode(2u, singlePlayer ? 1u : 0u);
}

void RegionLoadStart::ConstructLoadingEvent(void* state) {
    auto& storage = *static_cast<EventStorage*>(state);
    storage.block = memory::BumpAllocate(12);
    storage.credit = 1;
    void* const block = storage.block;
    if (block != nullptr) {
        frontend::LoadingScreenEvent::Construct(block, 1);
    }
    storage.credit = 0;
}

void RegionLoadStart::ReleaseLoadingEvent(void* state) {
    auto& storage = *static_cast<EventStorage*>(state);
    if (storage.credit != 0) {
        storage.credit = 0;
        ReleaseEventStorage(&storage.block);
    }
}

void RegionLoadStart::PublishLoadingEvent() {
    EventStorage storage{nullptr, 0};
    platform::RunWithRuntimeCleanup(&ConstructLoadingEvent, &ReleaseLoadingEvent, &storage);
}

void RegionLoadStart::StartStages(world::RegionLoader* loader) {
    QueueMemoryImage(&game::FlowMemorySnapshot::Current());
    world::InitWorld_7708f0();
    ConfigureCarPool();
    PublishLoadingEvent();
    *reinterpret_cast<volatile unsigned*>(&loader->field_4) = 0x9b35fe3a;
}

void NFS_THISCALL __attribute__((naked, noipa))
RegionLoadStart::Start(world::RegionLoader*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[stages]\n\t"
        "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tjmp %P[handler]"
        : : [stages] "i"(&StartStages), [handler] "i"(&world::RegionLoader_LoadHandler));
}

void __attribute__((naked, noipa)) RegionLoadStart::GlobalCallback() {
    asm volatile("mov %[loader], %%ecx\n\tjmp %P[start]"
        : : [loader] "i"(kRegionLoaderOperand), [start] "i"(&Start));
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00666DE0, nfs::init::RegionLoadStart::Start);
NFS_DIAGNOSTIC_CODE(0x00666DE0, nfs::init::RegionLoadStart::Start);
NFS_BIND_CODE(0x00666F90, nfs::init::RegionLoadStart::GlobalCallback);
NFS_DIAGNOSTIC_CODE(0x00666F90, nfs::init::RegionLoadStart::GlobalCallback);
