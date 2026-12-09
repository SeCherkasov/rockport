#include "platform/native_seh_unwind.h"
#include "platform/imports.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace nfs::platform {
namespace {

using Address = std::uintptr_t;

struct __attribute__((may_alias)) ScopeRegistration {
    const void* previous;
    const void* handler;
    const NativeScopeTableEntry* table;
    unsigned level;
};

struct __attribute__((may_alias)) ThreadStackBounds {
    unsigned exceptionChain;
    Address base;
    Address limit;
};

struct MemoryRegion {
    const void* base;
    const unsigned char* allocationBase;
    unsigned allocationProtection;
    unsigned bytes;
    unsigned state;
    unsigned protection;
    unsigned type;
};

static_assert(offsetof(ScopeRegistration, table) == 8);
static_assert(offsetof(ScopeRegistration, level) == 12);
static_assert(sizeof(MemoryRegion) == 0x1c);
static_assert(offsetof(MemoryRegion, allocationBase) == 4);
static_assert(offsetof(MemoryRegion, protection) == 0x14);
static_assert(offsetof(MemoryRegion, type) == 0x18);
static_assert(std::atomic<unsigned>::is_always_lock_free);
static_assert(std::atomic<Address>::is_always_lock_free);
static_assert(std::atomic<int>::is_always_lock_free);

constexpr unsigned noLevel = 0xffffffffu;
constexpr int scopeRejected = 0;
constexpr int scopeAccepted = 1;
constexpr int scopeUndetermined = -1;

class ScopePageCache {
public:
    bool Find(Address page) {
        for (int i = 0; i < Count(); ++i) {
            if (Page(i) != page) continue;
            // The original accepts a known page even if another frame is
            // updating the cache. Never wait inside exception dispatch.
            if (i == 0 || !TryLock()) return true;
            if (Page(i) != page) {
                for (i = Count() - 1; i >= 0; --i) {
                    if (Page(i) == page) break;
                }
                if (i < 0) {
                    const int count = Count();
                    if (count < capacity) count_.store(count + 1, std::memory_order_relaxed);
                    i = Count() - 1;
                } else if (i == 0) {
                    Unlock();
                    return true;
                }
            }
            Rotate(i, page);
            Unlock();
            return true;
        }
        return false;
    }

    void Remember(Address page) {
        if (!TryLock()) return;
        const int count = Count();
        int found = count;
        while (found > 0 && Page(found - 1) != page) --found;
        if (found == 0) {
            Rotate(count < capacity ? count : capacity - 1, page);
            if (count < capacity) count_.store(count + 1, std::memory_order_relaxed);
        }
        Unlock();
    }

private:
    static constexpr int capacity = 16;

    int Count() const { return count_.load(std::memory_order_relaxed); }
    Address Page(int index) const { return pages_[index].load(std::memory_order_relaxed); }
    bool TryLock() { return lock_.exchange(1) == 0; }
    void Unlock() { lock_.exchange(0); }

    void Rotate(int last, Address page) {
        for (int slot = 0; slot <= last; ++slot) {
            const Address held = Page(slot);
            pages_[slot].store(page, std::memory_order_relaxed);
            page = held;
        }
    }

    std::atomic<int> count_{0};
    std::atomic<Address> pages_[capacity]{};
    std::atomic<unsigned> lock_{0};
};

constinit ScopePageCache scopePages;

template<class T>
T ReadAt(const unsigned char* base, unsigned offset = 0) {
    T value;
    std::memcpy(&value, base + offset, sizeof(value));
    return value;
}

const ThreadStackBounds& ThreadStack() {
    const ThreadStackBounds* block;
    asm volatile("movl %%fs:0x18,%0" : "=r"(block));
    return *block;
}

int ValidateImage(Address table) {
    // Keep the native VirtualQuery service and its original failure behavior.
    using QueryMemory = unsigned NFS_STDCALL(const void*, MemoryRegion*, unsigned);
    auto* const query = *reinterpret_cast<QueryMemory**>(NFS_IMPORT_AT(VirtualQuery));
    MemoryRegion region;
    constexpr unsigned memImage = 0x1000000u;
    if (query(reinterpret_cast<const void*>(table), &region, sizeof(region)) == 0 ||
        region.type != memImage) {
        return scopeUndetermined;
    }

    constexpr unsigned executableProtection = 0xccu;
    if ((region.protection & executableProtection) == 0) return scopeAccepted;

    const auto* const base = region.allocationBase;
    if (ReadAt<unsigned short>(base) != 0x5a4d) return scopeUndetermined;
    const auto* const headers = base + ReadAt<unsigned>(base, 0x3c);
    if (ReadAt<unsigned>(headers) != 0x4550u ||
        ReadAt<unsigned short>(headers, 0x18) != 0x10b) {
        return scopeUndetermined;
    }

    // The original 0x007DE01B checks only the first section.
    const auto* const first = headers + 0x18 + ReadAt<unsigned short>(headers, 0x14);
    if (ReadAt<unsigned short>(headers, 0x6) == 0) return scopeUndetermined;
    const unsigned offset = table - reinterpret_cast<Address>(base);
    const unsigned start = ReadAt<unsigned>(first, 0xc);
    if (offset >= start && offset < start + ReadAt<unsigned>(first, 0x8) &&
        (ReadAt<unsigned>(first, 0x24) & 0x80000000u) != 0u) {
        return scopeRejected;
    }
    return scopeAccepted;
}

// 0x007DDD50: 0 rejects the frame; -1 still allows dispatch without caching.
__attribute__((noipa, force_align_arg_pointer))
int ValidateScopeRegistration(const ScopeRegistration* record) {
    const auto* const entries = record->table;
    const Address table = reinterpret_cast<Address>(entries);
    if ((table & 3u) != 0u) return scopeRejected;

    const auto& stack = ThreadStack();
    if (table >= stack.limit && table < stack.base) return scopeRejected;

    const unsigned level = record->level;
    if (level == noLevel) return scopeAccepted;

    unsigned filters = 0;
    for (unsigned i = 0; i <= level; ++i) {
        const unsigned enclosing = entries[i].enclosing;
        if (enclosing != noLevel && enclosing >= i) return scopeRejected;
        if (entries[i].filter != nullptr) ++filters;
    }

    if (filters != 0) {
        const auto recordAddress = reinterpret_cast<Address>(record);
        const auto* const frameCell = reinterpret_cast<const unsigned char*>(recordAddress - 8);
        const Address frame = ReadAt<Address>(frameCell);
        if (frame < stack.limit || frame >= recordAddress) return scopeRejected;
    }

    const Address page = table & 0xfffff000u;
    if (scopePages.Find(page)) return scopeAccepted;
    const int image = ValidateImage(table);
    if (image != scopeAccepted) return image;
    scopePages.Remember(page);
    return scopeAccepted;
}

}  // namespace

// 0x007CD5E4: the operating system enters this four-word cdecl handler.
// A filter receives the parent's EBP and the preserved exception-pointer
// pair at registration - 4. A selected handler also needs that EBP and
// cleared scratch registers, so this part is a physical frame adapter.
__attribute__((naked, noipa)) int HandleNativeScopeFrame(void*, void*, void*, void*) {
    __asm__ volatile(
        "pushl %%ebp\n\t"
        "movl %%esp,%%ebp\n\t"
        "subl $0x8,%%esp\n\t"
        "pushl %%ebx\n\t"
        "pushl %%esi\n\t"
        "pushl %%edi\n\t"
        "pushl %%ebp\n\t"
        "cld\n\t"
        "movl 0xc(%%ebp),%%ebx\n\t"
        "movl 0x8(%%ebp),%%eax\n\t"
        "testl $0x6,0x4(%%eax)\n\t"
        "jne 8f\n\t"
        "movl %%eax,-0x8(%%ebp)\n\t"
        "movl 0x10(%%ebp),%%eax\n\t"
        "movl %%eax,-0x4(%%ebp)\n\t"
        "leal -0x8(%%ebp),%%eax\n\t"
        "movl %%eax,-0x4(%%ebx)\n\t"
        "movl 0xc(%%ebx),%%esi\n\t"
        "movl 0x8(%%ebx),%%edi\n\t"
        "pushl %%ebx\n\t"
        "call %P0\n\t"
        "addl $0x4,%%esp\n\t"
        "orl %%eax,%%eax\n\t"
        "je 6f\n"
        "1:\n\t"
        "cmpl $0xffffffff,%%esi\n\t"
        "je 7f\n\t"
        "leal (%%esi,%%esi,2),%%ecx\n\t"
        "movl 0x4(%%edi,%%ecx,4),%%eax\n\t"
        "orl %%eax,%%eax\n\t"
        "je 2f\n\t"
        "pushl %%esi\n\t"
        "pushl %%ebp\n\t"
        "leal 0x10(%%ebx),%%ebp\n\t"
        "xorl %%ebx,%%ebx\n\t"
        "xorl %%ecx,%%ecx\n\t"
        "xorl %%edx,%%edx\n\t"
        "xorl %%esi,%%esi\n\t"
        "xorl %%edi,%%edi\n\t"
        "call *%%eax\n\t"
        "popl %%ebp\n\t"
        "popl %%esi\n\t"
        "movl 0xc(%%ebp),%%ebx\n\t"
        "orl %%eax,%%eax\n\t"
        "je 2f\n\t"
        "js 5f\n\t"
        "movl 0x8(%%ebx),%%edi\n\t"
        "pushl %%ebx\n\t"
        "call %P1\n\t"
        "addl $0x4,%%esp\n\t"
        "leal 0x10(%%ebx),%%ebp\n\t"
        "pushl %%esi\n\t"
        "pushl %%ebx\n\t"
        "call %P2\n\t"
        "addl $0x8,%%esp\n\t"
        "leal (%%esi,%%esi,2),%%ecx\n\t"
        "pushl $0x1\n\t"
        "movl 0x8(%%edi,%%ecx,4),%%eax\n\t"
        "call %P3\n\t"
        "movl (%%edi,%%ecx,4),%%eax\n\t"
        "movl %%eax,0xc(%%ebx)\n\t"
        "movl 0x8(%%edi,%%ecx,4),%%eax\n\t"
        "xorl %%ebx,%%ebx\n\t"
        "xorl %%ecx,%%ecx\n\t"
        "xorl %%edx,%%edx\n\t"
        "xorl %%esi,%%esi\n\t"
        "xorl %%edi,%%edi\n\t"
        "call *%%eax\n"
        "2:\n\t"
        "movl 0x8(%%ebx),%%edi\n\t"
        "leal (%%esi,%%esi,2),%%ecx\n\t"
        "movl (%%edi,%%ecx,4),%%esi\n\t"
        "jmp 1b\n"
        "5:\n\t"
        "movl $0x0,%%eax\n\t"
        "jmp 9f\n"
        "6:\n\t"
        "movl 0x8(%%ebp),%%eax\n\t"
        "orl $0x8,0x4(%%eax)\n"
        "7:\n\t"
        "movl $0x1,%%eax\n\t"
        "jmp 9f\n"
        "8:\n\t"
        "pushl %%ebp\n\t"
        "leal 0x10(%%ebx),%%ebp\n\t"
        "pushl $0xffffffff\n\t"
        "pushl %%ebx\n\t"
        "call %P2\n\t"
        "addl $0x8,%%esp\n\t"
        "popl %%ebp\n\t"
        "movl $0x1,%%eax\n"
        "9:\n\t"
        "popl %%ebp\n\t"
        "popl %%edi\n\t"
        "popl %%esi\n\t"
        "popl %%ebx\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        "ret"
        :: "i"(&ValidateScopeRegistration), "i"(&UnwindNativeRegistrationChain),
           "i"(&UnwindNativeScopes), "i"(&NotifyNativeFrameTransfer)
        : "eax", "ecx", "edx", "cc", "memory");
}

}  // namespace nfs::platform
