#include "game/message/names/name_registry.h"
#include "core/hook.h"

namespace nfs::message {
namespace {
unsigned AnswerByte(unsigned word, unsigned byte) { return (word & 0xffffff00u) | byte; }
void*& Next(void* node) { return *reinterpret_cast<void**>(static_cast<unsigned char*>(node) + 4); }
}

// 494610 restores ECX, returns the complete value word and consumes two words.
unsigned NameRegistry::Find(NameRegistry*, const char*, volatile int*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
                 : : "i"(&NameRegistry::FindHeld) : "memory");
}
unsigned NameRegistry::FindHeld(NameRegistry* self, const char* key, volatile int* low) {
    *low = 0;
    int high = static_cast<int>(self->count) - 1;
    if (high < 0) return 0xffffffffu;
    for (;;) {
        const int middle = (*low + high) >> 1;
        const volatile unsigned char* a = reinterpret_cast<const volatile unsigned char*>(key);
        const volatile unsigned char* b = reinterpret_cast<const volatile unsigned char*>(self->mappings[middle].name);
        int order;
        for (;;) {
            const unsigned char ca = *a;
            const unsigned char cb = *b;
            if (ca != cb) { order = ca < cb ? -1 : 1; break; }
            if (ca == 0) { order = 0; break; }
            ++a; ++b;
        }
        if (order > 0) *low = middle + 1;
        else if (order == 0) return self->mappings[middle].value;
        else high = middle - 1;
        if (*low > high) return 0xffffffffu;
    }
}

// Native FindValue lends its own S4 word as the lower-bound output.
unsigned NameRegistry::FindValue(NameRegistry*, const char*) {
    asm volatile("movl 4(%%esp),%%edx\n\tleal 4(%%esp),%%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&NameRegistry::Find) : "memory");
}
// These bridges lend the real public words to the C++ operation. RegisterEvent
// also carries incoming EAX for the null-name branch, whose AL alone is cleared.
unsigned NameRegistry::RegisterEvent(NameRegistry*, const char*, int*) {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "leal 8(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 : : "i"(&NameRegistry::RegisterHeld) : "memory");
}
#define NAME_CHAIN_ENTRY(method, held, cleanup) \
unsigned NameRegistry::method { \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #cleanup \
                 : : "i"(&NameRegistry::held) : "memory"); \
}
NAME_CHAIN_ENTRY(Link(NameRegistry*, void**, unsigned, void*), LinkHeld, 12)
NAME_CHAIN_ENTRY(Unlink(NameRegistry*, void**, unsigned, void*), UnlinkHeld, 12)
NAME_CHAIN_ENTRY(Clear(NameRegistry*, void**, unsigned), ClearHeld, 8)
#undef NAME_CHAIN_ENTRY

unsigned NameRegistry::LinkHeld(NameRegistry* self, NameChainArguments& arguments) {
    const unsigned word = Find(self, reinterpret_cast<const char*>(arguments.keyOrPlace),
                              reinterpret_cast<volatile int*>(&arguments.keyOrPlace));
    if (static_cast<int>(word) < 0) return AnswerByte(word, 0);
    void** const table = arguments.table;
    void* const head = table[word];
    void* const node = arguments.node;
    if (head != nullptr) Next(node) = head;
    table[word] = node;
    return AnswerByte(word, 1);
}
unsigned NameRegistry::UnlinkHeld(NameRegistry* self, NameChainArguments& arguments) {
    unsigned word = Find(self, reinterpret_cast<const char*>(arguments.keyOrPlace),
                         reinterpret_cast<volatile int*>(&arguments.keyOrPlace));
    if (static_cast<int>(word) < 0) return AnswerByte(word, 0);
    void** const table = arguments.table;
    const unsigned index = word;
    void* const head = table[index];
    if (head == nullptr) return AnswerByte(word, 1);
    void* const node = arguments.node;
    if (head == node) { table[index] = Next(node); return AnswerByte(word, 1); }
    void* previous = head;
    word = reinterpret_cast<unsigned>(Next(previous));
    if (word != 0) {
        for (;;) {
            word = reinterpret_cast<unsigned>(Next(previous));
            if (reinterpret_cast<void*>(word) == node) break;
            previous = reinterpret_cast<void*>(word);
            word = reinterpret_cast<unsigned>(Next(previous));
            if (word == 0) break;
        }
    }
    if (Next(previous) == node) Next(previous) = Next(node);
    return AnswerByte(word, 1);
}
unsigned NameRegistry::ClearHeld(NameRegistry* self, NameChainArguments& arguments) {
    const unsigned word = Find(self, reinterpret_cast<const char*>(arguments.keyOrPlace),
                              reinterpret_cast<volatile int*>(&arguments.keyOrPlace));
    if (static_cast<int>(word) < 0) return AnswerByte(word, 0);
    void** const table = arguments.table;
    void* node = table[word];
    while (node != nullptr) {
        void* const next = Next(node);
        Next(node) = nullptr;
        node = next;
    }
    table[word] = nullptr;
    return AnswerByte(word, 1);
}
} // namespace nfs::message

NFS_BIND_CODE(0x00494610, nfs::message::NameRegistry::Find);
NFS_DIAGNOSTIC_CODE(0x00494610, nfs::message::NameRegistry::Find);
NFS_BIND_CODE(0x004a2cd0, nfs::message::NameRegistry::RegisterEvent);
NFS_DIAGNOSTIC_CODE(0x004a2cd0, nfs::message::NameRegistry::RegisterEvent);
NFS_BIND_CODE(0x004a2f30, nfs::message::NameRegistry::FindValue);
NFS_DIAGNOSTIC_CODE(0x004a2f30, nfs::message::NameRegistry::FindValue);
NFS_BIND_CODE(0x004a2f50, nfs::message::NameRegistry::Link);
NFS_DIAGNOSTIC_CODE(0x004a2f50, nfs::message::NameRegistry::Link);
NFS_BIND_CODE(0x004a2f90, nfs::message::NameRegistry::Unlink);
NFS_DIAGNOSTIC_CODE(0x004a2f90, nfs::message::NameRegistry::Unlink);
NFS_BIND_CODE(0x004a3000, nfs::message::NameRegistry::Clear);
NFS_DIAGNOSTIC_CODE(0x004a3000, nfs::message::NameRegistry::Clear);
