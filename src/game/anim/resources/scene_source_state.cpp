#include "game/memory/release_transport.h"
#include "game/anim/resources/scene_sources.h"

#include "core/original.h"
#include "game/anim/original_data/objects.h"


namespace nfs::anim {
unsigned AnimationSceneSource::GetKey() const {
    EntryRegisters result{};
    ReadKey(result);
    return result.eax;
}

void AnimationSceneSource::ReadKey(EntryRegisters& result) const {
    AnimationScenePayload* const currentPayload = payload;
    AnimationSceneKey* const key = currentPayload->keyRecord;
    const unsigned value = key->key;
    result.eax = value;
    result.ecx = reinterpret_cast<unsigned>(key);
}

void AnimationSceneSource::Destroy() {
    EntryRegisters result{0, reinterpret_cast<unsigned>(this), 0};
    DestroyEntries(result);
}

void AnimationSceneSource::DestroyEntries(EntryRegisters& result) {
    SceneSourceLink* const head = &entries;
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893AF4));
    auto* node = static_cast<SceneSourceLink*>(entries.next);
    while (node != head) {
        auto* const next = static_cast<SceneSourceLink*>(node->next);
        auto* const previous = static_cast<SceneSourceLink*>(node->previous);
        previous->next = next;
        next->previous = previous;
        // The physical destructor leaves the final free's ECX/EDX untouched.
        // The empty ring retains both incoming words instead.
        void* released = node;
        unsigned afterEcx = reinterpret_cast<unsigned>(next);
        unsigned afterEdx = reinterpret_cast<unsigned>(previous);
        asm volatile("push %%eax; call %P3; add $4,%%esp"
                     : "+a"(released), "+c"(afterEcx), "+d"(afterEdx)
                     : "i"(&::nfs::memory::runtime::ReleaseUnspecified)
                     : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                       "st(4)", "st(5)", "st(6)", "st(7)");
        result.ecx = afterEcx;
        result.edx = afterEdx;
        node = static_cast<SceneSourceLink*>(entries.next);
    }
    result.eax = reinterpret_cast<unsigned>(head);
}
}  // namespace nfs::anim
