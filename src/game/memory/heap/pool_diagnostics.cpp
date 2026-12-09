#include "core/original_data/shared/text_tokens.h"
#include "game/memory/heap/general_heap.h"
#include "platform/imports.h"
#include "game/memory/formatting/release_printf.h"
#include "core/original_data/shared/objects.h"

namespace nfs::string {
int bMatchNameWithWildcard(const char*, const char*);
}
namespace nfs::stl {
void NFS_THISCALL SortPass_462830(void*, int (*)(void*, void*));
}
namespace nfs::memory {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
void Breakpoint() { asm volatile("int3"); }
// The retail allocation-number comparison (0x00460950) always accepts
// the existing order. Preserve that policy when reporting allocations.
int KeepAllocationOrder(void*, void*) { return 1; }
// 0x00460930 compares the true allocation starts, not the header addresses.
// Unsigned subtraction preserves the original 32-bit address wrap.
int InAddressOrder(void* first, void* second) {
    const unsigned firstBase = reinterpret_cast<unsigned>(first) -
        static_cast<const HeapBlock*>(first)->padding;
    const unsigned secondBase = reinterpret_cast<unsigned>(second) -
        static_cast<const HeapBlock*>(second)->padding;
    return secondBase >= firstBase ? 1 : 0;
}
using CompareNodes = int(void*, void*);
void SortList(void* sentinel, CompareNodes* order) { stl::SortPass_462830(sentinel, order); }
__attribute__((always_inline)) inline void Report(const char* format, ...) {
    ReleasePrintf(format, __builtin_va_arg_pack());
}
}

int HeapPool::GetAllocations(void** out, int capacity) {
    auto* const self = this;
    memory::HeapBlock* const sentinel =
        reinterpret_cast<memory::HeapBlock*>(&self->list_next);
    SortList(sentinel, InAddressOrder);

    memory::HeapBlock* node = self->list_next;
    int count = 0;
    if (node == sentinel) {
        return 0;
    }
    do {
        if (count < capacity) {
            out[count] = reinterpret_cast<unsigned char*>(node) + 0x14;
            ++count;
        }
        node = node->next;
    } while (node != sentinel);
    return count;
}

void HeapPool::PrintAllocations(int first, int last) {
    auto* const self = this;
    memory::HeapBlock* const sentinel =
        reinterpret_cast<memory::HeapBlock*>(&self->list_next);
    SortList(sentinel, KeepAllocationOrder);

    Report(Text(NFS_AT(rdata_008943D4)), self->name);  // "\nMemoryPool: \"%s\"\n"
    Report(Text(NFS_AT(rdata_00894398)));
    Report(Text(NFS_AT(rdata_0089435C)));

    memory::HeapBlock* node = self->list_next;
    while (node != sentinel) {
        if (first <= 0 && last > 0) {
            const unsigned address =
                reinterpret_cast<unsigned>(node) - node->padding;
            Report(Text(NFS_AT(rdata_00894308)), 0, address, node->taken,
                   "");
            Report("\n");
        }
        node = node->next;
    }
}

void HeapPool::Verify(unsigned char deep) {
    auto* const self = this;
    using IsBadReadFn = int NFS_STDCALL(const void* at, unsigned bytes);

    ::nfs::thread::SystemMutex::Lock(&self->mutex);
    IsBadReadFn* const bad = Global<IsBadReadFn*>(NFS_IMPORT_AT(IsBadReadPtr));

    memory::HeapFreeBlock* const free_end =
        reinterpret_cast<memory::HeapFreeBlock*>(&self->free_next);
    for (memory::HeapFreeBlock* node =
             static_cast<memory::HeapFreeBlock*>(self->free_next);
         node != free_end; node = node->next) {
        bool broken = bad(node, 1u) != 0 || bad(node->next, 1u) != 0 ||
                      bad(node->prev, 1u) != 0 || node->magic != 0x44443333u;
        if (!broken) {
            if (Global<unsigned char>(NFS_AT(bss_00911008)) != 0u) {
                break;
            }
            if (deep == 0u || self->debug_fill == 0u ||
                NFS_OBJ(bss_0090E670) != 0u) {
                continue;
            }
            const unsigned* word =
                reinterpret_cast<const unsigned*>(node + 1);
            const unsigned* const end = reinterpret_cast<const unsigned*>(
                reinterpret_cast<const unsigned char*>(node) + node->size);
            for (; word != end; ++word) {
                if (*word != 0xeeeeeeeeu) {
                    Global<unsigned char>(NFS_AT(bss_00911008)) = 1u;
                    broken = true;
                    break;
                }
            }
            if (!broken) {
                continue;
            }
        }
        // 0x00465208.
        Breakpoint();
        self->PrintAllocationsByAddress(0, 0x7fffffff);
        ::nfs::thread::SystemMutex::Unlock(&self->mutex);
        return;
    }

    // 0x004651B9.
    memory::HeapBlock* const live_end =
        reinterpret_cast<memory::HeapBlock*>(&self->list_next);
    for (memory::HeapBlock* node = self->list_next; node != live_end;
         node = node->next) {
        if (bad(node, 1u) != 0 || bad(node->next, 1u) != 0 ||
            bad(node->prev, 1u) != 0 || node->tag != memory::kBlockAllocated) {
            Breakpoint();
            break;
        }
    }
    ::nfs::thread::SystemMutex::Unlock(&self->mutex);
}

void HeapPool::PrintAllocationsByAddress(int hold, int allow) {
    HeapBlock* const ring = reinterpret_cast<HeapBlock*>(&list_next);
    SortList(ring, InAddressOrder);
    Report(Text(NFS_AT(rdata_008943D4)), name);
    Report(Text(NFS_AT(rdata_00894398)));
    Report(Text(NFS_AT(rdata_0089435C)));
    HeapBlock* at = list_next;
    HeapBlock* written = nullptr;
    while (at != ring) {
        if (hold > 0 || allow <= 0) {
            written = nullptr;
        } else {
            if (written != nullptr) {
                const unsigned room = static_cast<unsigned>(written->padding) -
                    static_cast<unsigned>(at->padding) - written->taken +
                    (reinterpret_cast<unsigned>(at) - reinterpret_cast<unsigned>(written));
                if (room != 0) {
                    Report(Text(NFS_AT(rdata_00894328)), static_cast<int>(room));
                }
            }
            Report(Text(NFS_AT(rdata_00894308)), 0,
                   reinterpret_cast<unsigned char*>(at) - at->padding,
                   static_cast<int>(at->taken), Text(NFS_AT(sharedZeroSentinel)));
            Report(Text(NFS_AT(lineFeedToken)));
            written = at;
        }
        at = at->next;
    }
}

// Retail annotations are folded to the fixed empty text, not the block's name.
int HeapPool::SumMatching(const char* pattern) {
    thread::SystemMutex::Lock(&mutex);
    HeapBlock* const ring = reinterpret_cast<HeapBlock*>(&list_next);
    unsigned sum = 0;
    for (HeapBlock* node = list_next; node != ring; node = node->next) {
        if (string::bMatchNameWithWildcard(pattern, Text(NFS_AT(sharedZeroSentinel))) != 0) {
            sum += node->taken;
        }
    }
    thread::SystemMutex::Unlock(&mutex);
    return static_cast<int>(sum);
}

HeapBlock* HeapPool::Find(const void* key) {
    HeapBlock* const ring = reinterpret_cast<HeapBlock*>(&list_next);
    HeapBlock* node = list_next;
    if (node == ring) return nullptr;
    for (;;) {
        if (key == nullptr) return node;
        node = node->next;
        if (node == ring) return nullptr;
    }
}

}  // namespace nfs::memory
