#include "game/world/collision/collision_handle_registry.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
using RegistryWord = unsigned __attribute__((may_alias));
using IndexWord = unsigned* NFS_THISCALL(void* entries, const unsigned* key);
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(void*) == 4);

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<volatile RegistryWord*>(address);
}

// Reuse the existing 783490 binding and its accepted one-key map contract.
// The map implementation and its ownership remain outside this protocol.
__attribute__((always_inline)) inline unsigned* IndexEntry(void* entries, const unsigned& key) {
    return nfs::CodeAt<IndexWord>(0x00783490u)(entries, &key);
}
}  // namespace

void* CollisionHandleRegistry::FindMappedValue(const unsigned& originalHandle) {
    void* const map = *reinterpret_cast<void* volatile*>(&entries);
    unsigned* const slot = IndexEntry(map, originalHandle);
    return reinterpret_cast<void*>(ReadWord(reinterpret_cast<unsigned>(slot)));
}

void* CollisionHandleRegistry::ResolvePackedRecord(unsigned handle, unsigned packIndex) {
    const unsigned table = reinterpret_cast<unsigned>(::nfs::world::VolatileCollisionWorld().instancePackTable);
    const unsigned pack = ReadWord(table + packIndex * 4u);
    if (pack == 0u) return nullptr;
    const unsigned records = ReadWord(pack + 0x10u);
    const unsigned index = static_cast<unsigned short>(handle);
    return reinterpret_cast<void*>(records + index * 0x70u);
}

void* CollisionHandleRegistry::Resolve(volatile unsigned& actualHandle) {
    // The predicates use the first sampled word; map lookup receives its genuine home.
    const unsigned handle = actualHandle;
    const unsigned packIndex = handle >> 16;
    if (packIndex >= 0xa8cu) return nullptr;
    if (handle >= 0x8000u) {
        return FindMappedValue(const_cast<const unsigned&>(actualHandle));
    }
    return ResolvePackedRecord(handle, packIndex);
}

unsigned CollisionHandleRegistry::ReserveIdentifier() {
    auto* const counter = reinterpret_cast<volatile RegistryWord*>(&nextIdentifier);
    const unsigned heldIdentifier = *counter;
    *counter = heldIdentifier + 1u;
    return heldIdentifier;
}

unsigned CollisionHandleRegistry::Register(volatile unsigned& actualValue) {
    const unsigned heldIdentifier = ReserveIdentifier();
    // Counter publication precedes this fresh map read and the foreign callback.
    void* const map = *reinterpret_cast<void* volatile*>(&entries);
    unsigned key = heldIdentifier;
    unsigned* const slot = IndexEntry(map, key);
    // The original value is loaded after indexing; it may alias a callback's writes.
    const unsigned value = actualValue;
    *reinterpret_cast<volatile RegistryWord*>(slot) = value;
    return heldIdentifier;
}

void* CollisionHandleRegistry::ResolveArguments(CollisionHandleRegistry* self,
                                               volatile unsigned& handle) {
    return self->Resolve(handle);
}

unsigned CollisionHandleRegistry::RegisterArguments(CollisionHandleRegistry* self,
                                                    volatile unsigned& value) {
    return self->Register(value);
}

struct CollisionHandleRegistryEntries {
    static void* NFS_THISCALL Resolve(void* self, unsigned handle);
    static unsigned NFS_THISCALL Register(void* self, unsigned value);
};

// 783930/783980 both borrow original S+4. The private C++ stages align their own
// stacks; these fronts preserve the incoming home instead of copying its value.
__attribute__((naked, noinline)) void* NFS_THISCALL CollisionHandleRegistryEntries::Resolve(void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5, -8\n\t"
        "mov %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp), %%eax\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t"
        "leave\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        ".cfi_restore 5\n\t"
        "ret $4\n\t"
        : : "i"(&CollisionHandleRegistry::ResolveArguments) : "memory");
}

__attribute__((naked, noinline)) unsigned NFS_THISCALL CollisionHandleRegistryEntries::Register(void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5, -8\n\t"
        "mov %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp), %%eax\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t"
        "leave\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        ".cfi_restore 5\n\t"
        "ret $4\n\t"
        : : "i"(&CollisionHandleRegistry::RegisterArguments) : "memory");
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00783930, nfs::world::CollisionHandleRegistryEntries::Resolve);
NFS_DIAGNOSTIC_CODE(0x00783930, nfs::world::CollisionHandleRegistryEntries::Resolve);
NFS_BIND_CODE(0x00783980, nfs::world::CollisionHandleRegistryEntries::Register);
NFS_DIAGNOSTIC_CODE(0x00783980, nfs::world::CollisionHandleRegistryEntries::Register);
