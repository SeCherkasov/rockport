#include "game/memory/pools/slotpool.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/world/streaming/carloader.h"
#include "game/world/streaming/car_loader_pools.h"
#include "game/world/legacy/skinlayer.h"
#include "game/world/vehicles/car_texture_usage.h"
#include "game/file/archives/stream_pack_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
}

namespace nfs::world {
struct __attribute__((may_alias)) SkinLayerAcquisitionArguments {
    const unsigned* volatile keys;
    volatile int count;
    void** volatile output;
    volatile int capacity;
    const char* volatile packName;
};
static_assert(sizeof(SkinLayerAcquisitionArguments) == 20);
static_assert(offsetof(SkinLayerAcquisitionArguments, output) == 8);
static_assert(offsetof(SkinLayerAcquisitionArguments, packName) == 16);

namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
volatile Word& WordAt(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(base) + offset);
}
volatile Half& References(SkinLayerPrefix* record) {
    return *reinterpret_cast<volatile Half*>(reinterpret_cast<unsigned char*>(record) + 12);
}
SkinLayerPrefix* Next(SkinLayerPrefix* record) {
    return reinterpret_cast<SkinLayerPrefix*>(WordAt(record, 0));
}
SkinLayerPrefix* LayerHead(CarLoader* loader) {
    static_assert(offsetof(CarLoader, unk_38) == 0x38);
    return reinterpret_cast<SkinLayerPrefix*>(&loader->unk_38);
}

SkinLayerPrefix* FindOrAppendLayer(SkinLayerPrefix* head, unsigned key) {
    SkinLayerPrefix* record = Next(head);
    while (record != head) {
        if (WordAt(record, offsetof(SkinLayerPrefix, texture_key)) == key) return record;
        record = Next(record);
    }
    memory::SlotPool* const pool =
        static_cast<memory::SlotPool* volatile&>(CarLoaderPools::Shared().skinLayers);
    record = static_cast<SkinLayerPrefix*>(pool->Allocate());
    if (record != nullptr) {
        WordAt(record, 8) = key;
        References(record) = 0;
        *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned char*>(record) + 14) = 0;
        *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned char*>(record) + 15) = 0;
    }
    // The tail is sampled after allocation. Native also links a null result;
    // this operation introduces no allocation-failure recovery policy.
    const unsigned tail = WordAt(head, 4);
    WordAt(reinterpret_cast<void*>(tail), 0) = reinterpret_cast<unsigned>(record);
    WordAt(head, 4) = reinterpret_cast<unsigned>(record);
    WordAt(record, 4) = tail;
    WordAt(record, 0) = reinterpret_cast<unsigned>(head);
    return record;
}

unsigned AcquireRequestedLayers(CarLoader* loader,
    const volatile SkinLayerAcquisitionArguments& args, void* pack) {
    unsigned taken = 0;
    unsigned index = 0;
    int count = args.count;
    if (count <= 0) return taken;
    do {
        // Pointer and loop bound are incoming homes, not entry-time copies.
        const unsigned* const keys = args.keys;
        unsigned key = *reinterpret_cast<const volatile Word*>(
            reinterpret_cast<unsigned>(keys) + index * 4u);
        __asm__ __volatile__("" : "+r"(key) : : "memory");
        if (key != 0 && (pack == nullptr ||
            ::nfs::file::StreamPackRegistry::FindByKeyThenPromote(
                ::nfs::file::StreamPackLoaderState::Texture(), key) == pack)) {
            SkinLayerPrefix* const record = FindOrAppendLayer(LayerHead(loader), key);
            References(record) = static_cast<unsigned short>(References(record) + 1u);
            void** const output = args.output;
            WordAt(reinterpret_cast<void*>(reinterpret_cast<unsigned>(output) + taken * 4u), 0) =
                reinterpret_cast<unsigned>(record);
            ++taken;
        }
        count = args.count;
        ++index;
    } while (static_cast<int>(index) < count);
    return taken;
}

void ClearUnusedOutput(const volatile SkinLayerAcquisitionArguments& args, unsigned taken) {
    const int capacity = args.capacity;
    if (static_cast<int>(taken) < capacity) {
        void** const output = args.output;
        ::nfs::FillWords(reinterpret_cast<void*>(reinterpret_cast<unsigned>(output) + taken * 4u),
                         0, static_cast<unsigned>(capacity) - taken);
    }
}
}  // namespace

int CarLoader::AcquireSkinLayersIncoming(CarLoader* loader,
    const volatile SkinLayerAcquisitionArguments* args) {
    const char* const name = args->packName;
    __asm__ __volatile__("" : "+r"(loader), "+r"(args) : : "memory");
    void* pack = nullptr;
    if (name != nullptr) {
        pack = ::nfs::file::StreamPackRegistry::FindByNameThenPromote(
            ::nfs::file::StreamPackLoaderState::Texture(), name);
        if (pack == nullptr) return 0;  // Native leaves the output untouched here.
        __asm__ __volatile__("" : "+r"(pack) : : "memory");
    }
    const unsigned taken = AcquireRequestedLayers(loader, *args, pack);
    ClearUnusedOutput(*args, taken);
    return static_cast<int>(taken);
}

__attribute__((naked, noinline)) int NFS_THISCALL
CarLoader::AcquireSkinLayers(CarLoader*, const unsigned*, int, void**, int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
                 :: "i"(&CarLoader::AcquireSkinLayersIncoming) : "memory");
}
}  // namespace nfs::world
NFS_BIND_CODE(0x00753060, nfs::world::CarLoader::AcquireSkinLayers);
NFS_DIAGNOSTIC_CODE(0x00753060, nfs::world::CarLoader::AcquireSkinLayers);
// Retire the jump-only legacy TU while retaining the accepted descriptor entry.
NFS_BIND_CODE(0x00751860, nfs::world::CarTextureUsage::BuildForRide);
NFS_DIAGNOSTIC_CODE(0x00751860, nfs::world::CarTextureUsage::BuildForRide);
