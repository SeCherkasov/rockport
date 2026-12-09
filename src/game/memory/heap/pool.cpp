#include "game/time/counter_calibration.h"
#include "game/runtime/integer_shifts.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/runtime_memory.h"
#include "platform/clock.h"
#include "core/fill.h"
#include "core/opaque.h"
#include <new>
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {
void LockEnter(void* lock) { thread::SystemMutex::Lock(lock); }
void LockLeave(void* lock) { thread::SystemMutex::Unlock(lock); }
void Breakpoint() { asm volatile("int3"); }
}

void HeapPool::AddFreeMemory(void* memory, unsigned taken, const void* scratch) {
    auto* const self = this;
    using ShiftFn = decltype(::nfs::runtime::ShiftRightSigned64);

    static_cast<void>(scratch);
    if (taken == 0) {
        return;
    }

    auto* const lock = &self->mutex;
    LockEnter(lock);

    HeapFreeBlock* const block = static_cast<HeapFreeBlock*>(memory);
    HeapFreeBlock* const sentinel =
        reinterpret_cast<HeapFreeBlock*>(&self->free_next);
    block->size = taken;
    block->magic = 0x44443333u;

    HeapFreeBlock* after = static_cast<HeapFreeBlock*>(self->free_next);
    while (after != sentinel &&
           reinterpret_cast<unsigned>(after) <= reinterpret_cast<unsigned>(block)) {
        after = after->next;
    }

    HeapFreeBlock* const before = after->prev;
    before->next = block;
    after->prev = block;
    block->prev = before;
    unsigned char* end = reinterpret_cast<unsigned char*>(block) + block->size;
    block->next = after;
    unsigned char* start = reinterpret_cast<unsigned char*>(block) + 0x10;

    HeapFreeBlock* merged = block;
    if (end == reinterpret_cast<unsigned char*>(after)) {
        block->size += after->size;
        HeapFreeBlock* const next = after->next;
        end = reinterpret_cast<unsigned char*>(after) + 0x10;
        HeapFreeBlock* const prev = after->prev;
        prev->next = next;
        next->prev = prev;
    }

    HeapFreeBlock* const earlier = block->prev;
    if (reinterpret_cast<unsigned char*>(earlier) + earlier->size ==
        reinterpret_cast<unsigned char*>(block)) {
        earlier->size += block->size;
        HeapFreeBlock* const next = block->next;
        start = reinterpret_cast<unsigned char*>(block);
        HeapFreeBlock* const prev = block->prev;
        prev->next = next;
        next->prev = prev;
        merged = earlier;
    }

    if (self->debug_fill != 0) {
        unsigned pattern = 0xeeeeeeeeu;
        if (*reinterpret_cast<void**>(NFS_AT_INT(bss_0090E670)) != nullptr) {
            unsigned counter[2];
            ((&::nfs::platform::QueryPerformanceCounter))(counter);
            // Read the physical QPC words; its private slots have no initial stores.
            unsigned rawLow;
            unsigned rawHigh;
            asm volatile("movl %[low], %[rawLow]\n\t"
                         "movl %[high], %[rawHigh]"
                         : [rawLow] "=&r"(rawLow), [rawHigh] "=&r"(rawHigh)
                         : [low] "m"(counter[0]), [high] "m"(counter[1])
                         : "memory");
            const unsigned byte = static_cast<unsigned>(
                static_cast<unsigned char>(::nfs::runtime::ShiftRightSigned64(
                    rawLow, __builtin_bit_cast(int, rawHigh),
                    ::nfs::time::TickerShift())));
            pattern = byte | (byte << 8) | (byte << 16) | (byte << 24);
        }
        ::nfs::FillBlock(start, pattern, static_cast<unsigned>(end - start));
    }

    // A chunk whose whole payload is now one free region goes back to the CRT,
    // and only then: the region has to start where the chunk's memory starts
    // and be exactly as long.
    if (*reinterpret_cast<const int*>(NFS_AT_INT(data_008ED3A8)) != 0) {
        unsigned char* const ring = reinterpret_cast<unsigned char*>(self) + 0x14;
        HeapChunk* chunk = *reinterpret_cast<HeapChunk**>(ring);
        while (reinterpret_cast<unsigned char*>(chunk) != ring) {
            if (chunk->data == merged && chunk->size == merged->size) {
                self->total -= chunk->size;

                HeapFreeBlock* const next = merged->next;
                HeapFreeBlock* const prev = merged->prev;
                prev->next = next;
                next->prev = prev;

                HeapChunk* const chunk_prev = static_cast<HeapChunk*>(chunk->prev);
                HeapChunk* const chunk_next = static_cast<HeapChunk*>(chunk->next);
                chunk_prev->next = chunk_next;
                chunk_next->prev = chunk_prev;

                runtime::Release(chunk->data);
                runtime::Release(chunk);
                break;
            }
            chunk = static_cast<HeapChunk*>(chunk->next);
        }
    }

    LockLeave(lock);
}

void* HeapPool::Allocate(unsigned size, unsigned alignment, unsigned offset, unsigned from_bottom, unsigned smallest_fit, unsigned* taken) {
    auto* const self = this;
    using ShiftFn = decltype(::nfs::runtime::ShiftRightSigned64);

    for (;;) {
        LockEnter(&self->mutex);

        size = (size + 3u) & ~3u;
        if (static_cast<int>(size) < 0x10) {
            size = 0x10;
        }

        HeapFreeBlock* chosen = nullptr;
        unsigned slack = 0;
        int best = 0x7fffffff;
        HeapFreeBlock* const sentinel =
            reinterpret_cast<HeapFreeBlock*>(&self->free_next);

        if (from_bottom != 0) {
            HeapFreeBlock* node = static_cast<HeapFreeBlock*>(self->free_next);
            while (node != sentinel) {
                const int misaligned =
                    static_cast<int>((offset + reinterpret_cast<unsigned>(node)) &
                                     (alignment - 1u));
                const int step = (static_cast<int>(alignment) - misaligned) %
                                 static_cast<int>(alignment);
                const int left =
                    static_cast<int>(node->size - static_cast<unsigned>(step) - size);
                if ((left == 0 || left >= 0x10) && left < best) {
                    best = left;
                    chosen = node;
                    slack = static_cast<unsigned>(step);
                    if (smallest_fit == 0) {
                        break;
                    }
                }
                node = node->next;
            }
        } else {
            HeapFreeBlock* node = static_cast<HeapFreeBlock*>(self->free_prev);
            while (node != sentinel) {
                const int reach = static_cast<int>(
                    (node->size - size + reinterpret_cast<unsigned>(node) +
                     offset) &
                    (alignment - 1u));
                const int step = reach % static_cast<int>(alignment);
                const int left =
                    static_cast<int>(node->size - static_cast<unsigned>(step) - size);
                if ((left == 0 || left >= 0x10) && left < best) {
                    best = left;
                    chosen = node;
                    slack = static_cast<unsigned>(step);
                    if (smallest_fit == 0) {
                        break;
                    }
                }
                node = node->prev;
            }
        }

        if (chosen != nullptr) {
            size += slack;

            void* result;
            if (from_bottom != 0) {
                const unsigned rest = chosen->size - size;
                result = chosen;
                if (rest != 0) {
                    HeapFreeBlock* const tail = reinterpret_cast<HeapFreeBlock*>(
                        reinterpret_cast<unsigned char*>(chosen) + size);
                    tail->size = rest;
                    tail->magic = 0x44443333u;
                    HeapFreeBlock* const after = chosen->next;
                    chosen->next = tail;
                    after->prev = tail;
                    tail->prev = chosen;
                    tail->next = after;
                }
                // Taken out of the list either way: with a leftover the tail
                // block stands in for it, without one there is nothing left.
                HeapFreeBlock* const after = chosen->next;
                HeapFreeBlock* const before = chosen->prev;
                before->next = after;
                after->prev = before;
            } else {
                const unsigned rest = chosen->size - size;
                result = reinterpret_cast<unsigned char*>(chosen) + rest;
                chosen->size = rest;
                if (rest == 0) {
                    HeapFreeBlock* const after = chosen->next;
                    HeapFreeBlock* const before = chosen->prev;
                    before->next = after;
                    after->prev = before;
                }
            }

            // The debug fill, and the pattern is a byte spread over the word:
            // the low byte of the scaled performance counter while the clock
            // at 0x0090E670 is up, and 0xAA before it is.
            if (self->debug_fill != 0) {
                unsigned pattern = 0xaaaaaaaau;
                if (*reinterpret_cast<void**>(NFS_AT_INT(bss_0090E670)) != nullptr) {
                    unsigned counter[2];
                    ((&::nfs::platform::QueryPerformanceCounter))(counter);
                    // Read the physical QPC words; its private slots have no initial stores.
                    unsigned rawLow;
                    unsigned rawHigh;
                    asm volatile("movl %[low], %[rawLow]\n\t"
                                 "movl %[high], %[rawHigh]"
                                 : [rawLow] "=&r"(rawLow), [rawHigh] "=&r"(rawHigh)
                                 : [low] "m"(counter[0]), [high] "m"(counter[1])
                                 : "memory");
                    const unsigned byte = static_cast<unsigned>(
                        static_cast<unsigned char>(::nfs::runtime::ShiftRightSigned64(
                            rawLow, __builtin_bit_cast(int, rawHigh),
                            ::nfs::time::TickerShift())));
                    pattern = byte | (byte << 8) | (byte << 16) | (byte << 24);
                }
                ::nfs::FillBlock(result, pattern, size);
            }

            self->alloc_count = static_cast<int>(static_cast<unsigned>(self->alloc_count) + 1u);
            self->allocations += 1;
            self->used += size;
            if (static_cast<int>(self->used) >
                static_cast<int>(self->peak_used)) {
                self->peak_used = self->used;
            }
            self->free = self->total - self->used;
            self->free_at_peak = self->total - self->peak_used;

            LockLeave(&self->mutex);
            *taken = size;
            return result;
        }

        LockLeave(&self->mutex);

        int want = static_cast<int>(alignment + size + 0x10u);
        const int floor = *reinterpret_cast<const int*>(NFS_AT_INT(data_008ED3AC));
        if (want < floor) {
            want = floor;
        }

        HeapChunk* chunk =
            static_cast<HeapChunk*>(runtime::Allocate(0x10u));
        if (chunk != nullptr) {
            ::new (chunk) HeapChunk;
            chunk->size = static_cast<unsigned>(want);
            chunk->data = runtime::Allocate(static_cast<unsigned>(want));
        } else {
            // The original reads the chunk it just proved null; the barrier
            // keeps that read where the original has it.
            chunk = ::nfs::Opaque<HeapChunk*>(nullptr);
        }

        if (chunk->data == nullptr) {
            runtime::Release(chunk->data);
            runtime::Release(chunk);
            return nullptr;
        }

        self->total += chunk->size;
        self->AddFreeMemory(chunk->data, chunk->size,
                     const_cast<char*>(self->name));

        unsigned char* const ring = reinterpret_cast<unsigned char*>(self) + 0x14;
        void* const last = *reinterpret_cast<void**>(ring + 4);
        *reinterpret_cast<void**>(last) = chunk;
        *reinterpret_cast<void**>(ring + 4) = chunk;
        chunk->prev = last;
        chunk->next = ring;
    }
}

unsigned HeapPool::TotalFree() {
    auto* const self = this;
    LockEnter(&self->mutex);
    unsigned total = 0;
    const auto* const sentinel = static_cast<const void*>(&self->free_next);
    for (const auto* node = static_cast<const HeapFreeBlock*>(self->free_next);
         node != sentinel; node = node->next) {
        total += node->size;
    }
    LockLeave(&self->mutex);
    return total;
}

unsigned HeapPool::LargestFree() {
    auto* const self = this;
    LockEnter(&self->mutex);
    int largest = 0;
    const auto* const sentinel = static_cast<const void*>(&self->free_next);
    for (const auto* node = static_cast<const HeapFreeBlock*>(self->free_next);
         node != sentinel; node = node->next) {
        // Signed, and the comparison is the wrong way round to be a max of
        // unsigned sizes — but a free run is never anywhere near 2GB.
        if (static_cast<int>(node->size) > largest) {
            largest = static_cast<int>(node->size);
        }
    }
    LockLeave(&self->mutex);
    return static_cast<unsigned>(largest);
}

void HeapPool::TakeFreeBlock(HeapFreeBlock* block, unsigned size) {
    auto* const self = this;
    ::nfs::thread::SystemMutex::Lock(&self->mutex);

    memory::HeapFreeBlock* const sentinel =
        reinterpret_cast<memory::HeapFreeBlock*>(&self->free_next);
    memory::HeapFreeBlock* node =
        static_cast<memory::HeapFreeBlock*>(self->free_next);

    while (node != sentinel) {
        if (node == block) {
            if (node != nullptr && node->size == size) {
                node->prev->next = node->next;
                node->next->prev = node->prev;

                self->total -= size;
                self->free = self->total - self->used;

                ::nfs::thread::SystemMutex::Unlock(&self->mutex);
                return;
            }
            break;
        }
        node = node->next;
    }

    Breakpoint();
    ::nfs::thread::SystemMutex::Unlock(&self->mutex);
}

void HeapPool::AddMemory(void* block, unsigned size) {
    auto* const self = this;
    self->total += size;
    self->AddFreeMemory(block, size, self->name);
}

}  // namespace nfs::memory
