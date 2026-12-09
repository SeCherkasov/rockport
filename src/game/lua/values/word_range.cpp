#include "game/lua/values/word_range.h"
#include "core/hook.h"
#include <cstddef>
namespace nfs::lua {
struct __attribute__((may_alias)) WordRange::CopyArguments {
    unsigned** volatile result;
    const unsigned* volatile first;
    const unsigned* volatile last;
    unsigned* volatile output;
    const unsigned* volatile excluded;
};

unsigned** WordRange::Remove(unsigned** result, unsigned* first, unsigned* last,
                              const unsigned* value) {
    if (first != last) {
        const unsigned wanted = *value;
        while (*first != wanted) {
            ++first;
            if (first == last) {
                *result = first;
                return result;
            }
        }
        // CopyExcluding deliberately rereads value as it copies. Its value
        // pointer can alias the output; the held search word must not replace it.
        CopyExcluding(result, first + 1, last, first, value);
        return result;
    }
    *result = first;
    return result;
}
unsigned** WordRange::CopyIncoming(CopyArguments* incoming) {
    static_assert(sizeof(CopyArguments) == 20);
    static_assert(offsetof(CopyArguments, result) == 0);
    static_assert(offsetof(CopyArguments, first) == 4);
    static_assert(offsetof(CopyArguments, last) == 8);
    static_assert(offsetof(CopyArguments, output) == 12);
    static_assert(offsetof(CopyArguments, excluded) == 16);
    const unsigned* source = incoming->first;
    const unsigned* const last = incoming->last;
    if (source == last) {
        unsigned** const result = incoming->result;
        unsigned* const output = incoming->output;
        *static_cast<unsigned* volatile*>(result) = output;
        return result;
    }
    const unsigned* const excluded = incoming->excluded;
    unsigned* output = incoming->output;
    do {
        const unsigned value = *static_cast<const volatile unsigned*>(source);
        if (value != *static_cast<const volatile unsigned*>(excluded)) {
            *static_cast<volatile unsigned*>(output) = value;
            output = reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(output) + 4u);
        }
        source = reinterpret_cast<const unsigned*>(reinterpret_cast<unsigned>(source) + 4u);
    } while (source != last);
    // The result pointer is read after the copies: output can alias its original cell.
    unsigned** const result = incoming->result;
    *static_cast<unsigned* volatile*>(result) = output;
    return result;
}

unsigned** __attribute__((naked, noipa)) WordRange::CopyExcluding(
    unsigned**, const unsigned*, const unsigned*, unsigned*, const unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&WordRange::CopyIncoming) : "memory");
}

unsigned** __attribute__((optimize("no-optimize-sibling-calls")))
Remove_6101e0(unsigned** result, unsigned* first, unsigned* last,
                         const unsigned* value) {
    return WordRange::Remove(result, first, last, value);
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x006101e0, nfs::lua::Remove_6101e0);
NFS_DIAGNOSTIC_CODE(0x006101e0, nfs::lua::Remove_6101e0);

NFS_BIND_CODE(0x0060d3c0, nfs::lua::WordRange::CopyExcluding);
NFS_DIAGNOSTIC_CODE(0x0060d3c0, nfs::lua::WordRange::CopyExcluding);
