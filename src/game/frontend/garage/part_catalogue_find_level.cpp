#include "game/car/original_data/car_resource_slots.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/parts/carpart.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "core/original_data/shared/objects.h"



// FindPartWithLevel, zWorld.obj.

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) FindLevelArguments {
    volatile int model;
    volatile int slot;
    volatile int level;
};
using FindFn = void* NFS_THISCALL(void*, int, int, unsigned, void*, int);

__attribute__((noinline, noipa, force_align_arg_pointer))
void* FindWithLevelBorrowed(FindLevelArguments* incoming) {
    const int model = incoming->model;
    const int slot = incoming->slot;
    void* const database = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));
    void* found = ::nfs::Named<FindFn>(
        &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
        database, model, slot, 0u, nullptr, -1);
    if (found == nullptr) {
        return nullptr;
    }
    const int level = incoming->level;
    for (;;) {
        const int depth = static_cast<unsigned char>(
            static_cast<::nfs::car::CarPart*>(found)->field_5 >> 5);
        if (depth == level) {
            return found;
        }
        found = ::nfs::Named<FindFn>(
            &::nfs::frontend::CarPartDatabase_NewGetCarPart)(
            database, model, slot, 0u, found, -1);
        if (found == nullptr) {
            return nullptr;
        }
    }
}

}  // namespace

// 0x00747EC0. Runs the 0x00747C40 search over the registry at 0x009B26A8 and
// answers the first hit whose top three bits of the byte at +0x05 read as
// `level`. The cursor argument carries the previous hit, which is what makes
// this a walk rather than a repeat of one answer.
__attribute__((naked, noipa))
void* CarPartCatalogue::FindWithLevel(int, int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 :
                 : "i"(&FindWithLevelBorrowed)
                 : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00747ec0, nfs::frontend::CarPartCatalogue::FindWithLevel);
NFS_DIAGNOSTIC_CODE(0x00747ec0, nfs::frontend::CarPartCatalogue::FindWithLevel);
