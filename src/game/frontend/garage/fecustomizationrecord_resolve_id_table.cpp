#include "game/car/original_data/car_resource_slots.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "game/frontend/garage/fecustomizationrecord.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::str {
unsigned Hash(const char* text);
unsigned HashUpper(const char* text);
}

namespace nfs::frontend {
int NFS_THISCALL CarPartDatabase_GetPartIndex(void* self, const void* entry);
namespace {

using Word __attribute__((may_alias)) = unsigned;

struct __attribute__((may_alias)) ResolveIdTableArguments {
    volatile unsigned record;
};
static_assert(sizeof(ResolveIdTableArguments) == sizeof(unsigned));

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned char*>(base) + offset);
}

// The native entry reads its record argument after clearing the record prefix,
// keeps that pointer for the slot callbacks, then reloads the actual stack word
// before the final HashUpper call. Borrow the incoming cell to preserve both.
unsigned ResolveIdTableBorrowed(FECustomizationRecord* self,
                               ResolveIdTableArguments* incoming)
    __attribute__((noinline, noipa, force_align_arg_pointer));

unsigned ResolveIdTableBorrowed(FECustomizationRecord* self,
                               ResolveIdTableArguments* incoming) {
    auto* const fields = static_cast<volatile FECustomizationRecord*>(self);
    ::nfs::FillWords(self, 0xffffffffu, 0x45u);
    *reinterpret_cast<volatile unsigned short*>(
        reinterpret_cast<unsigned char*>(self) + 0x114u) = 0xffffu;

    unsigned recordBits = incoming->record;
    asm volatile("" : "+r"(recordBits) : : "memory");
    void* const record = reinterpret_cast<void*>(recordBits);

    auto* const words = reinterpret_cast<volatile Word*>(self);
    ::nfs::FillWords(reinterpret_cast<unsigned char*>(self) + 0x118u, 0u, 8u);
    // Native writes +0x134 once in the eight-word clear and again explicitly.
    words[0x134u / sizeof(Word)] = 0u;
    ::nfs::FillWords(reinterpret_cast<unsigned char*>(self) + 0x138u, 0u, 0x15u);
    words[0x18cu / sizeof(Word)] = 0u;
    words[0x190u / sizeof(Word)] = 0u;

    const unsigned nameHash = ::nfs::str::Hash(
        reinterpret_cast<const char*>(recordBits + 8u));
    const unsigned modelIndex = ::nfs::car::CarRenderRecordCatalog::FindIndex(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), nameHash);
    unsigned heldModelIndex = modelIndex;
    asm volatile("" : "+r"(heldModelIndex) : : "memory");

    void* const owner = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));
    for (int index = 0; index < 0x8b; ++index) {
        const int key = At<int>(record, 0x60u + static_cast<unsigned>(index) * 4u);
        if (key == 0 || key == 1) continue;
        void* const resolved = CarPartDatabase_NewGetCarPart(
            owner, std::bit_cast<int>(heldModelIndex), index,
            std::bit_cast<unsigned>(key), nullptr, -1);
        const int shortened = CarPartDatabase_GetPartIndex(owner, resolved);
        fields->field_0[index] = std::bit_cast<std::int16_t>(
            static_cast<unsigned short>(shortened));
    }

    unsigned finalRecordBits = incoming->record;
    asm volatile("" : "+r"(finalRecordBits) : : "memory");
    const unsigned finalHash = ::nfs::str::HashUpper(
        reinterpret_cast<const char*>(finalRecordBits + 0x28u));
    words[0x190u / sizeof(Word)] = finalHash;
    return finalHash;
}

}  // namespace

__attribute__((naked, noipa)) unsigned NFS_THISCALL
FECustomizationRecord::ResolveIdTable(FECustomizationRecord*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 : : "i"(&ResolveIdTableBorrowed) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056f340, nfs::frontend::FECustomizationRecord::ResolveIdTable);
NFS_DIAGNOSTIC_CODE(0x0056f340, nfs::frontend::FECustomizationRecord::ResolveIdTable);
