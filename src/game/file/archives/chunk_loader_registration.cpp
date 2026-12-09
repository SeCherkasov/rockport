#include "game/file/archives/chunk_loader.h"
#include "core/original_data/location.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/world/roads/trackstreamer.h"
#include "game/runtime/original_data/objects.h"
#include "game/file/original_data/objects.h"

#include <type_traits>

namespace nfs::file {

constinit ChunkLoaderRegistry::BucketHeads ChunkLoaderRegistry::heads_{};

int HandleZeroIdChunk(void* chunk) {
    return static_cast<const ChunkHeader*>(chunk)->id == 0u;
}

namespace {

constinit unsigned char bucketCounts[64]{};
constinit ChunkLoaderRegistration zeroIdRegistration{
    nullptr, 0u, &HandleZeroIdChunk, &HandleZeroIdChunk};

volatile unsigned char* BucketCounts() {
    return Opaque<volatile unsigned char*>(bucketCounts);
}

ChunkLoaderRegistration* ZeroIdRegistration() {
    return Opaque(&zeroIdRegistration);
}

}  // namespace

struct __attribute__((may_alias)) ChunkLoaderRegistrationArguments {
    unsigned id;
    ChunkLoaderRegistration::Handler* load;
    ChunkLoaderRegistration::Handler* unload;
};
static_assert(offsetof(ChunkLoaderRegistrationArguments, id) == 0);
static_assert(offsetof(ChunkLoaderRegistrationArguments, load) == 4);
static_assert(offsetof(ChunkLoaderRegistrationArguments, unload) == 8);
static_assert(sizeof(ChunkLoaderRegistrationArguments) == 12);

ChunkLoaderRegistration* ChunkLoaderRegistry::RegisterBorrowed(
    ChunkLoaderRegistration* node,
    const volatile ChunkLoaderRegistrationArguments* arguments) {
    auto* const load = arguments->load;
    asm volatile("" ::: "memory");
    const unsigned id = arguments->id;
    asm volatile("" ::: "memory");
    auto* const record = static_cast<volatile ChunkLoaderRegistration*>(node);
    record->load = load;
    // The load-field store may alias the original unload argument cell.
    auto* const unload = arguments->unload;
    record->unload = unload;
    const unsigned bucket = BucketIndex(id);
    record->id = id;

    auto* const heads = Opaque<ChunkLoaderRegistration* volatile*>(&Heads()[0]);
    auto* const counts = BucketCounts();
    record->next = heads[bucket];
    const unsigned char count = counts[bucket];
    heads[bucket] = node;
    counts[bucket] = static_cast<unsigned char>(count + 1u);
    return node;
}

__attribute__((naked, noipa))
ChunkLoaderRegistration* NFS_THISCALL ChunkLoaderRegistry::Register(
    ChunkLoaderRegistration*, unsigned,
    ChunkLoaderRegistration::Handler*, ChunkLoaderRegistration::Handler*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[run]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $12"
        : : [run] "i"(&ChunkLoaderRegistry::RegisterBorrowed) : "memory");
}

unsigned ChunkLoaderRegistry::RegisterPreinitialized() {
    auto* const node = ZeroIdRegistration();
    auto* const record = static_cast<volatile ChunkLoaderRegistration*>(node);
    auto* const heads = Opaque<ChunkLoaderRegistration* volatile*>(&Heads()[0]);
    auto* const counts = BucketCounts();
    ChunkLoaderRegistration* const previous = heads[0];
    record->next = previous;
    const unsigned char count = counts[0];
    const unsigned char incremented = static_cast<unsigned char>(count + 1u);
    heads[0] = node;
    counts[0] = incremented;
    // Native retains the old head's upper EAX bytes while replacing AL.
    return (reinterpret_cast<unsigned>(previous) & 0xffffff00u) | incremented;
}

namespace {
using ChunkHandler = ChunkLoaderRegistration::Handler;

template <auto Callback>
__attribute__((always_inline)) inline ChunkHandler* ResolveChunkHandler() {
    if constexpr (std::is_same_v<decltype(Callback), unsigned>)
        return CodeAddress<ChunkHandler*>(Callback);
    else
        return Callback;
}
}  // namespace

// Each packed startup slot still installs one record and returns its node.
template <auto Storage, unsigned ChunkId, auto Load, auto Unload>
ChunkLoaderRegistration* RegisterStaticChunk() {
    return ChunkLoaderRegistry::Register(
        OpaqueAt<ChunkLoaderRegistration>(Storage.Address()), ChunkId,
        ResolveChunkHandler<Load>(), ResolveChunkHandler<Unload>());
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0045d5f0, nfs::file::HandleZeroIdChunk);
NFS_DIAGNOSTIC_CODE(0x0045d5f0, nfs::file::HandleZeroIdChunk);
NFS_BIND_CODE(0x0045d600, nfs::file::ChunkLoaderRegistry::Register);
NFS_DIAGNOSTIC_CODE(0x0045d600, nfs::file::ChunkLoaderRegistry::Register);
NFS_BIND_CODE(0x00884be0, nfs::file::ChunkLoaderRegistry::RegisterPreinitialized);
NFS_DIAGNOSTIC_CODE(0x00884be0, nfs::file::ChunkLoaderRegistry::RegisterPreinitialized);

// Fixed startup registrations; the packed startup tables determine their order.
NFS_BIND_CODE(0x00886060, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0091C0DC), 0x80134000u, 0x005075a0u, 0x00507620u>);
NFS_DIAGNOSTIC_CODE(0x00886060, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0091C0DC), 0x80134000u, 0x005075a0u, 0x00507620u>);
NFS_BIND_CODE(0x00886160, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009174B0), 0x00135200u, 0x00501a10u, 0x00501bf0u>);
NFS_DIAGNOSTIC_CODE(0x00886160, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009174B0), 0x00135200u, 0x00501a10u, 0x00501bf0u>);
NFS_BIND_CODE(0x00886180, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009173D8), 0x80135100u, 0x00501a10u, 0x00501bf0u>);
NFS_DIAGNOSTIC_CODE(0x00886180, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009173D8), 0x80135100u, 0x00501a10u, 0x00501bf0u>);
NFS_BIND_CODE(0x008861a0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009175C0), 0x80135000u, 0x00501a10u, 0x00501bf0u>);
NFS_DIAGNOSTIC_CODE(0x008861a0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009175C0), 0x80135000u, 0x00501a10u, 0x00501bf0u>);
NFS_BIND_CODE(0x008862a0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009174C0), 0xb3300000u, 0x00507b50u, 0x00507d10u>);
NFS_DIAGNOSTIC_CODE(0x008862a0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009174C0), 0xb3300000u, 0x00507b50u, 0x00507d10u>);
NFS_BIND_CODE(0x008862c0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0091C180), 0xb3320000u, 0x00507b50u, 0x00507d10u>);
NFS_DIAGNOSTIC_CODE(0x008862c0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0091C180), 0xb3320000u, 0x00507b50u, 0x00507d10u>);
NFS_BIND_CODE(0x008862e0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009173E8), 0xb0300100u, 0x00507b50u, 0x00507d10u>);
NFS_DIAGNOSTIC_CODE(0x008862e0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009173E8), 0xb0300100u, 0x00507b50u, 0x00507d10u>);
NFS_BIND_CODE(0x00886340, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_00917584), 0x0003bb00u, 0x0050cc60u, 0x005099c0u>);
NFS_DIAGNOSTIC_CODE(0x00886340, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_00917584), 0x0003bb00u, 0x0050cc60u, 0x005099c0u>);
NFS_BIND_CODE(0x00886360, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009160A0), 0x0003bc00u, 0x0050cc60u, 0x005099c0u>);
NFS_DIAGNOSTIC_CODE(0x00886360, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009160A0), 0x0003bc00u, 0x0050cc60u, 0x005099c0u>);
NFS_BIND_CODE(0x00886380, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009175B0), 0x0003bd00u, 0x005042f0u, 0x00504330u>);
NFS_DIAGNOSTIC_CODE(0x00886380, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009175B0), 0x0003bd00u, 0x005042f0u, 0x00504330u>);
NFS_BIND_CODE(0x00886450, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0091D498), 0x0003a100u, &::nfs::frontend::ChoppedMinimapCache::LoadPacked, &::nfs::frontend::ChoppedMinimapCache::UnloadPacked>);
NFS_DIAGNOSTIC_CODE(0x00886450, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0091D498), 0x0003a100u, &::nfs::frontend::ChoppedMinimapCache::LoadPacked, &::nfs::frontend::ChoppedMinimapCache::UnloadPacked>);
NFS_BIND_CODE(0x00886b00, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009203D8), 0x8003b810u, 0x00648210u, 0x00647d10u>);
NFS_DIAGNOSTIC_CODE(0x00886b00, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009203D8), 0x8003b810u, 0x00648210u, 0x00647d10u>);
NFS_BIND_CODE(0x00886b20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009203E8), 0x0003b811u, 0x00648210u, 0x00647d10u>);
NFS_DIAGNOSTIC_CODE(0x00886b20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009203E8), 0x0003b811u, 0x00648210u, 0x00647d10u>);
NFS_BIND_CODE(0x00887c40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0092C5FC), 0x00034027u, 0x006829d0u, 0x0067c040u>);
NFS_DIAGNOSTIC_CODE(0x00887c40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_0092C5FC), 0x00034027u, 0x006829d0u, 0x0067c040u>);
NFS_BIND_CODE(0x00889ce0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3C8), 0x00034191u, 0x00722480u, 0x007224d0u>);
NFS_DIAGNOSTIC_CODE(0x00889ce0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3C8), 0x00034191u, 0x00722480u, 0x007224d0u>);
NFS_BIND_CODE(0x00889d20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3D8), 0x00034146u, 0x007270b0u, 0x00727110u>);
NFS_DIAGNOSTIC_CODE(0x00889d20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3D8), 0x00034146u, 0x007270b0u, 0x00727110u>);
NFS_BIND_CODE(0x00889d40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AB23C), 0x00034201u, 0x007228b0u, 0x007228e0u>);
NFS_DIAGNOSTIC_CODE(0x00889d40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AB23C), 0x00034201u, 0x007228b0u, 0x007228e0u>);
NFS_BIND_CODE(0x00889d80, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA468), 0x80034147u, &::nfs::world::TrackPathManager::LoadRegisteredChunk, &::nfs::world::TrackPathManager::UnloadRegisteredChunk>);
NFS_DIAGNOSTIC_CODE(0x00889d80, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA468), 0x80034147u, &::nfs::world::TrackPathManager::LoadRegisteredChunk, &::nfs::world::TrackPathManager::UnloadRegisteredChunk>);
NFS_BIND_CODE(0x00889da0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA408), 0x0003414du, &::nfs::world::TrackPathManager::LoadRegisteredChunk, &::nfs::world::TrackPathManager::UnloadRegisteredChunk>);
NFS_DIAGNOSTIC_CODE(0x00889da0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA408), 0x0003414du, &::nfs::world::TrackPathManager::LoadRegisteredChunk, &::nfs::world::TrackPathManager::UnloadRegisteredChunk>);
NFS_BIND_CODE(0x00889de0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA448), 0x00034110u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_DIAGNOSTIC_CODE(0x00889de0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA448), 0x00034110u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_BIND_CODE(0x00889e00, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3E8), 0x00034113u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_DIAGNOSTIC_CODE(0x00889e00, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3E8), 0x00034113u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_BIND_CODE(0x00889e20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA4B4), 0x00034111u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_DIAGNOSTIC_CODE(0x00889e20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA4B4), 0x00034111u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_BIND_CODE(0x00889e40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3F8), 0x00034112u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_DIAGNOSTIC_CODE(0x00889e40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA3F8), 0x00034112u, &::nfs::world::TrackStreamer::LoadRegisteredChunk, &::nfs::world::TrackStreamer::UnloadRegisteredChunk>);
NFS_BIND_CODE(0x00889ec0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA49C), 0x00034109u, 0x00728c00u, 0x00723d30u>);
NFS_DIAGNOSTIC_CODE(0x00889ec0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA49C), 0x00034109u, 0x00728c00u, 0x00723d30u>);
NFS_BIND_CODE(0x00889ee0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA458), 0x80034100u, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_DIAGNOSTIC_CODE(0x00889ee0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA458), 0x80034100u, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_BIND_CODE(0x00889f00, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA438), 0x00034108u, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_DIAGNOSTIC_CODE(0x00889f00, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA438), 0x00034108u, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_BIND_CODE(0x00889f20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA418), 0x8003410bu, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_DIAGNOSTIC_CODE(0x00889f20, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA418), 0x8003410bu, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_BIND_CODE(0x00889f40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA428), 0x80034115u, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_DIAGNOSTIC_CODE(0x00889f40, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009AA428), 0x80034115u, &::nfs::world::VisibleSectionManager::LoadSceneryChunk, &::nfs::world::VisibleSectionManager::UnloadSceneryChunk>);
NFS_BIND_CODE(0x0088cee0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009B2AAC), 0x00034159u, 0x0074b3a0u, 0x0074b3f0u>);
NFS_DIAGNOSTIC_CODE(0x0088cee0, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009B2AAC), 0x00034159u, 0x0074b3a0u, 0x0074b3f0u>);
NFS_BIND_CODE(0x0088d610, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009B3A44), 0x0003b800u, 0x0078a120u, 0x00767110u>);
NFS_DIAGNOSTIC_CODE(0x0088d610, nfs::file::RegisterStaticChunk<
    NFS_COPY_LOCATION(bss_009B3A44), 0x0003b800u, 0x0078a120u, 0x00767110u>);
