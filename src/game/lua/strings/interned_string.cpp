#include "game/lua/strings/interned_string.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include <bit>
#include "core/fill.h"
#include "core/opaque.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);
void Throw_606980(void*, int);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* Offset(const char* base, unsigned offset) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(base) + offset);
}
ValueStack* StateWord(volatile unsigned* packet) {
    return reinterpret_cast<ValueStack*>(packet[0]);
}
InternedStringTable* Shared(ValueStack* state) {
    return At<InternedStringTable*>(state, 0x10);
}
unsigned char Byte(const char* text, unsigned index) {
    return *reinterpret_cast<const volatile unsigned char*>(Offset(text, index));
}

// Read the allocator cell with its native five-word packet already pending.
void* __attribute__((naked, noipa)) AllocateBlock(ValueStack*, unsigned, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%edx\n\tmov 12(%%esp),%%ecx\n\t"
                 "push %%ecx\n\tpush %%edx\n\tpush $0\n\tpush $0\n\tpush %%eax\n\t"
                 "mov $" NFS_LUA_RESIZE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\tadd $20,%%esp\n\tret"
                 : :);
}
void __attribute__((naked, noipa)) ReleaseBuckets(ValueStack*, void*, unsigned, unsigned) {
    asm volatile("push 16(%%esp)\n\tpush 16(%%esp)\n\tpush 16(%%esp)\n\tpush 16(%%esp)\n\t"
                 "mov $" NFS_LUA_RELEASE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\tadd $16,%%esp\n\tret"
                 : :);
}
void AllocationFailure(ValueStack* state) {
    Throw_606980(state, 4);
    // The native path ends at its non-returning throw followed by INT3.
    __builtin_unreachable();
}
}

void InternedStringTable::Resize(ValueStack*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\tadd $4,%%esp\n\tret"
                 :: "i"(&InternedStringTable::ResizeArguments));
}
void InternedStringTable::ResizeArguments(volatile unsigned* packet) {
    ValueStack* state = StateWord(packet);
    const unsigned bytes = packet[1] << 2;
    InternedString* volatile* newBuckets = nullptr;
    if (bytes != 0) {
        bool counted = true;
        if (bytes < 0xfffffffdu) {
            newBuckets = static_cast<InternedString* volatile*>(AllocateBlock(state, bytes, 9));
            if (newBuckets == nullptr) {
                if (state != nullptr) AllocationFailure(state);
                counted = false;
            }
        } else {
            RunError_613880(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A439C)));
        }
        if (counted && state != nullptr) {
            InternedStringTable* const account = Shared(state);
            account->allocatedBytes = account->allocatedBytes + bytes;
        }
    }

    unsigned capacity = packet[1];
    InternedStringTable* const strings = Shared(state);
    if (std::bit_cast<int>(capacity) > 0) {
        FillWords(const_cast<InternedString**>(newBuckets), 0, capacity);
    }
    for (unsigned index = 0; std::bit_cast<int>(index) < strings->capacity; ++index) {
        InternedString* node = strings->buckets[index];
        if (node != nullptr) {
            const unsigned mask = capacity - 1u;
            do {
                const unsigned hash = node->hash;
                InternedString* const next = node->next;
                const unsigned bucket = hash & mask;
                node->next = newBuckets[bucket];
                newBuckets[bucket] = node;
                node = next;
            } while (node != nullptr);
            // Rehash uses EBP for a bucket head, then reloads state and size.
            state = StateWord(packet);
            capacity = packet[1];
        }
    }
    const unsigned oldBytes = std::bit_cast<unsigned>(static_cast<int>(strings->capacity)) << 2;
    void* const oldBuckets = const_cast<InternedString**>(strings->buckets);
    if (oldBuckets != nullptr) {
        ReleaseBuckets(state, oldBuckets, oldBytes, 9);
        InternedStringTable* const account = Shared(state);
        const unsigned total = account->allocatedBytes;
        capacity = packet[1];
        account->allocatedBytes = total - oldBytes;
    }
    strings->buckets = newBuckets;
    strings->capacity = std::bit_cast<int>(capacity);
}

InternedString* NFS_REGPARM3 InternedString::Allocate(
    unsigned, unsigned, unsigned, ValueStack*, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%edx\n\tpush %%eax\n\tcall %P0\n\t"
                 "add $8,%%esp\n\tret" :: "i"(&InternedString::AllocateArguments));
}
InternedString* InternedString::AllocateArguments(unsigned hash, volatile unsigned* packet) {
    const unsigned length = packet[2];
    const unsigned bytes = length + 0x11u;
    InternedString* result = nullptr;
    if (bytes != 0) {
        bool counted = true;
        if (bytes < 0xfffffffdu) {
            result = static_cast<InternedString*>(AllocateBlock(StateWord(packet), bytes, 8));
            if (result == nullptr) {
                ValueStack* const state = StateWord(packet);
                if (state != nullptr) AllocationFailure(state);
                counted = false;
            }
        } else {
            RunError_613880(StateWord(packet), reinterpret_cast<const char*>(NFS_AT(rdata_008A439C)));
        }
        if (counted) {
            ValueStack* const state = StateWord(packet);
            if (state != nullptr) {
                InternedStringTable* const account = Shared(state);
                account->allocatedBytes = account->allocatedBytes + bytes;
            }
        }
    }
    result = Opaque(result);
    const char* const text = reinterpret_cast<const char*>(packet[1]);
    const unsigned terminatorIndex = packet[2];
    result->byteLength = length;
    result->hash = hash;
    result->marked = 0;
    result->kind = 4;
    result->reserved = 0;
    const unsigned wordBytes = length & ~3u;
    CopyWords(Offset(result, 0x10), text, length >> 2);
    // This load is between native REP MOVSD and its trailing REP MOVSB.
    ValueStack* const state = StateWord(packet);
    CopyBytes(Offset(result, 0x10u + wordBytes), Offset(text, wordBytes), length & 3u);
    At<unsigned char>(result, 0x10u + terminatorIndex) = 0;
    InternedStringTable* const strings = Shared(state);
    const unsigned bucket = hash & (std::bit_cast<unsigned>(static_cast<int>(strings->capacity)) - 1u);
    result->next = strings->buckets[bucket];
    // Reload the bucket array after publishing next: these cells may alias.
    strings->buckets[bucket] = result;
    const unsigned used = std::bit_cast<unsigned>(static_cast<int>(strings->count)) + 1u;
    strings->count = std::bit_cast<int>(used);
    const int capacity = strings->capacity;
    if (std::bit_cast<int>(used) > capacity && capacity <= 0x3ffffffe) {
        InternedStringTable::Resize(state, std::bit_cast<int>(static_cast<unsigned>(capacity) * 2u));
    }
    return result;
}

InternedString* InternedString::Intern(ValueStack*, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\tadd $4,%%esp\n\tret"
                 :: "i"(&InternedString::InternArguments));
}
InternedString* InternedString::InternArguments(volatile unsigned* packet) {
    const unsigned length = packet[2];
    const char* text = reinterpret_cast<const char*>(packet[1]);
    const unsigned step = (length >> 5) + 1u;
    unsigned hash = length;
    for (unsigned left = length; left >= step; left -= step) {
        hash ^= (hash << 5) + (hash >> 2) + Byte(text, left - 1u);
    }
    InternedStringTable* const strings = Shared(StateWord(packet));
    const unsigned bucket = hash & (std::bit_cast<unsigned>(static_cast<int>(strings->capacity)) - 1u);
    for (InternedString* node = strings->buckets[bucket]; node != nullptr; node = node->next) {
        if (node->byteLength == length) {
            unsigned index = 0;
            while (index < length && Byte(text, index) == At<unsigned char>(node, 0x10u + index)) ++index;
            if (index == length) return node;
            text = reinterpret_cast<const char*>(packet[1]);
        }
    }
    return Allocate(hash, 0, 0, StateWord(packet), text, length);
}

}  // namespace nfs::lua
