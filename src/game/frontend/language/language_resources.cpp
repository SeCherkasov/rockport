#include "game/frontend/language/language_services.h"
#include "game/frontend/language/language_catalog.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/init/build_identity.h"
#include "game/memory/heap/general_heap.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend::language {
namespace {

template <class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

}  // namespace

unsigned LanguageResources::ComputePoolSize() {
    const unsigned wanted = init::BuildIdentity::ReadRegion() == 2u ? 8u : 0u;
    auto* const record = LanguageCatalog::Find(wanted);
    // The original deliberately reads [0+C] if no matching kind exists.
    const unsigned* cursor = Field<const unsigned*>(Opaque(record), 0xc);
    unsigned key = *static_cast<const volatile unsigned*>(cursor);
    unsigned total = 0;
    while (key != 0) {
        for (const volatile auto& chunk : detail::CatalogStorage().chunkSizes) {
            if (chunk.key == key) {
                const int size = chunk.bytes;
                if (size >= 0) {
                    total += static_cast<unsigned>(size);
                }
                break;
            }
        }
        ++cursor;
        key = *static_cast<const volatile unsigned*>(cursor);
    }
    return (total + 0x37fc8u) & 0xffffffc0u;
}

void LanguageResources::PublishPool(unsigned size) {
    // Sample the old pool gate before publishing size, then reload state after
    // each allocator callback rather than carrying its previous value forward.
    const int oldIndex = Global<int>(NFS_AT(data_008F4004));
    Global<unsigned>(NFS_AT(bss_0091CF70)) = size;
    if (oldIndex != 0) {
        Global<int>(NFS_AT(data_008F4004)) = memory::GeneralHeap::FindFreePool();
        void* const block = memory::GeneralHeap::Allocate(
            Global<unsigned>(NFS_AT(bss_0091CF70)), 0u);
        const unsigned poolSize = Global<unsigned>(NFS_AT(bss_0091CF70));
        const int poolIndex = Global<int>(NFS_AT(data_008F4004));
        Global<void*>(NFS_AT(bss_0091CF6C)) = block;
        memory::GeneralHeap::CreatePool(poolIndex,
            reinterpret_cast<unsigned>(block), poolSize,
            reinterpret_cast<const char*>(NFS_AT(rdata_00899D40)));
    }
}

void LanguageResources::LoadTextures() {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_008A06DC));
    file::StreamPackLifetime::AcquireTexture(name, nullptr, nullptr, 0u);
    file::StreamedTextureBindings::WaitForPack(name);
}

void LanguageResources::Initialize() {
    PublishPool(ComputePoolSize());
    LoadTextures();
}

}  // namespace nfs::frontend::language

NFS_BIND_CODE(0x0056b820, nfs::frontend::language::LanguageResources::Initialize);
NFS_DIAGNOSTIC_CODE(0x0056b820, nfs::frontend::language::LanguageResources::Initialize);
