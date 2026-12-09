#pragma once

#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::memory {

// Native scalar deletion for objects that return sized storage to FastMem.
// The concrete object owns destruction; the caller's flag byte stays live
// across that operation, which can run callbacks.
template<class Object>
struct FastMemObjectLifetime {
    __attribute__((naked, noipa))
    static Object* NFS_THISCALL DeleteEntry(Object*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                     "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                     :: [body] "i"(&DeleteBorrowed) : "memory");
        __builtin_unreachable();
    }

private:
    __attribute__((noipa, force_align_arg_pointer))
    static Object* DeleteBorrowed(Object* object, const volatile unsigned char* flags) {
        object->Destroy();
        const unsigned char release = *flags;
        if ((release & 1u) != 0u && Opaque(object) != nullptr) {
            FastMem::Global().Free(object, sizeof(Object), nullptr);
        }
        return object;
    }
};

}  // namespace nfs::memory
