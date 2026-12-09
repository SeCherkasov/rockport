#include "game/anim/resources/animation_library_allocators.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/anim/resources/animation_scratch_buffers.h"

// FreeBuffers, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0049E2B0, 39 bytes. Free the three 12-byte entries from 0x00911800 to
// 0x00911824 whose first word is set, through the function pointer at
// 0x008EE4D4 (cdecl: block, bytes). Nothing is cleared. cdecl, bare `ret`.
using Free49e2b0Fn = void(void* block, unsigned bytes);

void FreeBuffers_49e2b0() {
    auto& buffers = anim::AnimationScratchBuffers();
    auto* entry = Opaque(&buffers[0]);
    auto* const end = Opaque(buffers + anim::kAnimationScratchBufferCount);
    do {
        void* const block = entry->memory;
        if (block != nullptr) {
            ::nfs::anim::ReadAnimationReleaser<Free49e2b0Fn>()(block, entry->bytes);
        }
        ++entry;
    } while (entry < end);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049e2b0, nfs::audio::FreeBuffers_49e2b0);
NFS_DIAGNOSTIC_CODE(0x0049e2b0, nfs::audio::FreeBuffers_49e2b0);
