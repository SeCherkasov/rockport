#include "game/anim/directory/world_animation_chunks.h"

#include "core/original.h"
#include "game/anim/directory/directory.h"
#include "game/containers/linked_list.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {

struct __attribute__((may_alias)) ChunkHeader {
    volatile unsigned kind;
    volatile unsigned size;
};

struct RecordRange {
    unsigned start;
    int count;
};

RecordRange Records(const ChunkHeader* chunk, unsigned stride) {
    const unsigned size = chunk->size;
    const unsigned base = reinterpret_cast<unsigned>(chunk);
    const unsigned start = (base + 0x17u) & 0xfffffff0u;
    const unsigned span = size - start + base + 8u;
    return {start, static_cast<int>(span / stride)};
}

bool ResourceUpdatesSuspended() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009260D8)) != 0;
}

bool AnimationUpdatesSuspended() {
    return *reinterpret_cast<const volatile unsigned char*>(NFS_AT(data_0090D9EC)) != 0;
}

// Instance records test the resource gate first. Entity and directory chunks
// test the animation gate first, including on every iteration after callbacks.
template <unsigned Kind, unsigned Stride, bool ResourceGateFirst, class Visit>
int Scan(void* image, Visit visit) {
    auto* const chunk = static_cast<ChunkHeader*>(image);
    if (chunk->kind != Kind) return 0;
    const RecordRange range = Records(chunk, Stride);
    unsigned offset = 0;
    for (int index = 0; index < range.count; ++index) {
        if constexpr (ResourceGateFirst) {
            if (ResourceUpdatesSuspended() || AnimationUpdatesSuspended()) break;
        } else {
            if (AnimationUpdatesSuspended() || ResourceUpdatesSuspended()) break;
        }
        visit(reinterpret_cast<void*>(range.start + offset));
        offset += Stride;
    }
    return 1;
}

}  // namespace

int WorldAnimationChunks::LoadInstances(void* chunk) {
    return Scan<0x37150, 0x10, true>(chunk, [](void* record) {
        WorldAnimInstanceDirectory::Shared().AddInstance(record);
    });
}

int WorldAnimationChunks::UnloadInstances(void* chunk) {
    return Scan<0x37150, 0x10, true>(chunk, [](void* record) {
        WorldAnimInstanceDirectory::Shared().RemoveInstance(record);
    });
}

int WorldAnimationChunks::UnloadEntities(void* chunk) {
    return Scan<0x37080, 0x70, false>(chunk, [](void* record) {
        WorldAnimInstanceDirectory::Shared().RemoveLoadedPayload(record);
    });
}

int WorldAnimationChunks::UnloadDirectory(void* chunk) {
    return Scan<0x37090, 0xa0, false>(chunk, [](void* record) {
        WorldAnimInstanceDirectory::Shared().RemoveInstanceValue(record);
    });
}

int WorldAnimationChunks::LoadDirectory(void* chunk) {
    volatile unsigned argument = reinterpret_cast<unsigned>(chunk);
    return LoadDirectoryArgument(argument);
}

int WorldAnimationChunks::LoadDirectoryArgument(volatile unsigned& argument) {
    auto* const chunk = reinterpret_cast<ChunkHeader*>(argument);
    if (chunk->kind != 0x37090) return 0;
    const RecordRange range = Records(chunk, 0xa0);
    // 0x0044FA04 reuses the incoming argument word for the loop index, even
    // for an empty accepted chunk. Callbacks may observe or change that word.
    argument = 0;
    if (range.count <= 0) return 1;
    unsigned offset = 0;
    for (;;) {
        if (AnimationUpdatesSuspended() || ResourceUpdatesSuspended()) break;
        const bool skipAppend = ResourceUpdatesSuspended();
        const unsigned record = range.start + offset;
        if (!skipAppend) {
            auto& directory = WorldAnimInstanceDirectory::Shared();
            if (directory.poolsReady == 0) directory.InitializePools();
            reinterpret_cast<containers::RingLinks*>(&directory.instances)->AppendValue(record);
        }
        const unsigned next = argument + 1u;
        offset += 0xa0;
        const bool more = static_cast<int>(next) < range.count;
        argument = next;
        if (!more) break;
    }
    return 1;
}

}  // namespace nfs::anim
