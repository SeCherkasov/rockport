#include "game/anim/directory/resource_directory.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/anim/resources/animation_memory.h"

#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) ResourceChunk {
    volatile unsigned kind;
    volatile unsigned size;
};

void* volatile& TableSlot(AnimationResources::Table table) {
    return table == AnimationResources::Table::Chunk37070
        ? SceneChunk37070() : SceneChunk37060();
}

template <bool Attach>
int VisitDirectory(void* image) {
    auto* const directory = static_cast<ResourceChunk*>(image);
    if (directory->kind != 0x80037050u) return 0;
    const unsigned base = reinterpret_cast<unsigned>(image);
    const unsigned size = directory->size;
    unsigned cursor = base + 8u;
    const unsigned end = base + size + 8u;
    while (cursor != end) {
        auto* const chunk = reinterpret_cast<ResourceChunk*>(cursor);
        const unsigned kind = chunk->kind;
        if (kind == 0x37060u) {
            TableSlot(AnimationResources::Table::Chunk37060) = Attach
                ? reinterpret_cast<void*>(cursor + 8u) : nullptr;
        } else if (kind == 0x37070u) {
            TableSlot(AnimationResources::Table::Chunk37070) = Attach
                ? reinterpret_cast<void*>(cursor + 8u) : nullptr;
        }
        // Read the child size after publishing: a table slot can alias the
        // image, and the retail walk uses that newly observed size.
        cursor += chunk->size + 8u;
    }
    return 1;
}
}

void* AnimationResources::PublishTable(Table table, void* chunk) {
    void* const data = reinterpret_cast<void*>(reinterpret_cast<unsigned>(chunk) + 8u);
    TableSlot(table) = data;
    return data;
}
int AnimationResources::LoadDirectory(void* chunk) { return VisitDirectory<true>(chunk); }
int AnimationResources::UnloadDirectory(void* chunk) { return VisitDirectory<false>(chunk); }
void AnimationResources::InitializeEngine() {
    AnimationMemory::InitializeEngine();
}

}  // namespace nfs::anim
