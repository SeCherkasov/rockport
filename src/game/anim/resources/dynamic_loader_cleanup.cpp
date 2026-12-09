#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/dynamic_loader.h"
#include "game/anim/resources/loaded_image.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
void Release(void* block, unsigned size) {
    using Free = void(void*, unsigned);
    (::nfs::anim::ReadAnimationReleaser<Free, true>())(block, size);
}
}  // namespace

void DynamicAnimationLoader::ReleaseImage() {
    auto* const held = static_cast<LoadedAnimationImage*>(image);
    if (held != nullptr) {
        LoadedAnimationImage* const previous = held->previous;
        if (previous != nullptr) previous->next = held->next;
        else *reinterpret_cast<LoadedAnimationImage* volatile*>(NFS_AT(bss_009117E4)) = held->next;
        LoadedAnimationImage* const following = held->next;
        if (following != nullptr) following->previous = held->previous;
        auto* const words = held->chains;
        if (words != nullptr) Release(const_cast<unsigned*>(words), static_cast<unsigned>(held->symbolCount) << 2);
        auto* const bytes = held->defined;
        if (bytes != nullptr) Release(const_cast<unsigned char*>(bytes), static_cast<unsigned>(held->symbolCount));
        Release(held, 0x430);
        image = nullptr;
    }
    unknown2c = 0;
}
void DynamicAnimationLoader::RunDestructors() {
    if (destructors != nullptr) {
        unsigned index = destructorCount - 1u;
        while (static_cast<int>(index) >= 0) {
            auto* const entry = reinterpret_cast<DynamicDestructor*>(
                reinterpret_cast<unsigned>(destructors) + index * 8u);
            const unsigned argument = entry->argument;
            entry->destroy(argument);
            --index;
        }
        const unsigned bytes = destructorCount << 3;
        DynamicDestructor* const held = destructors;
        Release(held, bytes);
        destructors = nullptr;
    }
    DynamicRuntimeObject* node = runtimeObjects;
    while (node != nullptr) {
        const unsigned second = node->second;
        const unsigned first = node->first;
        DynamicRuntimeObject* const next = node->next;
        node->destroy(first, second);
        Release(node, 0x10);
        node = next;
    }
    runtimeObjects = nullptr;
}
}  // namespace nfs::anim
