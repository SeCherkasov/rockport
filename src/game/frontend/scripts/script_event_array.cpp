#include "game/frontend/scripts/script_events.h"
#include "game/frontend/scripts/fescript.h"
#include "game/memory/runtime_memory.h"

#include <bit>

namespace nfs::frontend {

FEEventArray& FEScript::EventStorage() {
    return *reinterpret_cast<FEEventArray*>(reinterpret_cast<unsigned>(this) + 0x24u);
}

void FEEventArray::CopyForward(void* destination, const void* source, unsigned bytes) {
    // Native REP copies forward, including overlap and unaligned storage.
    unsigned words = bytes >> 2;
    asm volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words)
                 :: "memory", "cc");
    unsigned tail = bytes & 3u;
    asm volatile("rep movsb" : "+D"(destination), "+S"(source), "+c"(tail)
                 :: "memory", "cc");
}

void FEEventArray::ClearForward(void* destination, unsigned bytes) {
    unsigned words = bytes >> 2;
    asm volatile("rep stosl" : "+D"(destination), "+c"(words)
                 : "a"(0u) : "memory", "cc");
    unsigned tail = bytes & 3u;
    asm volatile("rep stosb" : "+D"(destination), "+c"(tail)
                 : "a"(0u) : "memory", "cc");
}

void FEEventArray::ResizeBorrowed(volatile unsigned& incoming) {
    auto* const fields = static_cast<volatile FEEventArray*>(this);
    const unsigned requested = incoming;
    if (requested == fields->count) {
        return;
    }
    if (requested == 0u) {
        void* const old = fields->records;
        if (old != nullptr) {
            memory::runtime::Release(old);
        }
        fields->records = nullptr;
        fields->count = 0u;
        return;
    }

    const unsigned bytes = requested * 12u;
    void* const allocated = memory::runtime::Allocate(bytes);
    // 5B5397 reads the old count after allocation, before publishing the
    // allocation through the actual count word at 5B53A0.
    const unsigned previous = fields->count;
    incoming = reinterpret_cast<unsigned>(allocated);
    if (std::bit_cast<int>(requested) < std::bit_cast<int>(previous)) {
        CopyForward(allocated, fields->records, bytes);
    } else {
        CopyForward(allocated, fields->records, previous * 12u);
        const unsigned copied = fields->count;
        void* const block = reinterpret_cast<void*>(incoming);
        void* const tail = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(block) + copied * 12u);
        ClearForward(tail, (requested - copied) * 12u);
    }
    memory::runtime::Release(fields->records);
    // Native reloads the physical allocation word after releasing the old block.
    fields->records = reinterpret_cast<FEEventRecord*>(incoming);
    fields->count = requested;
}

void NFS_THISCALL FEEventArray::Release(FEEventArray* self) {
    auto* const fields = static_cast<volatile FEEventArray*>(self);
    memory::runtime::Release(fields->records);
    fields->records = nullptr;
}

}  // namespace nfs::frontend
