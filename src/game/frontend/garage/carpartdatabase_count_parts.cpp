#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/carpart_catalogue.h"

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) CountPartsArguments {
    volatile int model;
    volatile int slot;
    volatile unsigned key;
    volatile int variant;
};
using FindFn = void* NFS_THISCALL(void*, int, int, unsigned, void*, int);

__attribute__((noinline, noipa, force_align_arg_pointer))
int CountPartsBorrowed(void* self, CountPartsArguments* incoming) {
    unsigned count = 0;
    const unsigned key = incoming->key;
    const int variant = incoming->variant;
    void* found = ::nfs::Named<FindFn>(
        &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
        self, incoming->model, incoming->slot, key, nullptr, variant);
    while (found != nullptr) {
        ++count;
        const int slot = incoming->slot;
        const int model = incoming->model;
        found = ::nfs::Named<FindFn>(
            &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
            self, model, slot, key, found, variant);
    }
    return static_cast<int>(count);
}
}  // namespace

__attribute__((naked, noipa))
int NFS_THISCALL CarPartCatalogue::CountParts(void*, int, int, unsigned, int) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $16"
                 :
                 : "i"(&CountPartsBorrowed)
                 : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00751670, nfs::frontend::CarPartCatalogue::CountParts);
NFS_DIAGNOSTIC_CODE(0x00751670, nfs::frontend::CarPartCatalogue::CountParts);
