#include "game/sim/object_index_storage.h"
#include "game/lua/bindings/registration_records.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
RegistrationRecord* RegistrationRecord::Create(const volatile unsigned* incoming) {
    auto* const record = static_cast<RegistrationRecord*>(
        memory::FastMem::Global().Allocate(sizeof(RegistrationRecord), nullptr));
    if (record == nullptr) return nullptr;
    auto& out = *static_cast<volatile RegistrationRecord*>(record);
    const unsigned first = incoming[0];
    const unsigned second = incoming[1];
    out.words[0] = first;
    const unsigned third = incoming[2];
    out.words[1] = second;
    out.words[2] = third;
    auto* const source = reinterpret_cast<const volatile unsigned*>(incoming[3]);
    out.triple[0] = source[0];
    out.triple[1] = source[1];
    out.triple[2] = source[2];
    out.flag = *reinterpret_cast<const volatile unsigned char*>(incoming + 4);
    out.unk_19 = 0;
    return record;
}

RegistrationGroup& RegistrationGroup::At(int index) {
    const unsigned address = reinterpret_cast<unsigned>(
        OpaqueAt(::nfs::sim::ObjectIndexStorage::Address())) + static_cast<unsigned>(index) * 0x60u;
    return *reinterpret_cast<RegistrationGroup*>(address);
}
RegistrationVisitor* RegistrationGroup::Visit(RegistrationVisitor* visitor) {
    auto& group = *static_cast<volatile RegistrationGroup*>(this);
    unsigned cursor = reinterpret_cast<unsigned>(group.begin);
    const unsigned end = cursor + group.count * 4u;
    // Both bounds and the callback stay held while individual elements are live.
    while (cursor != end) {
        visitor(*reinterpret_cast<void* const volatile*>(cursor));
        cursor += 4u;
    }
    return visitor;
}

void* NFS_STDCALL __attribute__((naked, noipa)) MakeRecord_60cd70(
    unsigned, unsigned, unsigned, const unsigned*, unsigned char) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $20"
                 : : "i"(&RegistrationRecord::Create) : "memory");
}
RegistrationVisitor* __attribute__((optimize("no-optimize-sibling-calls")))
ForEach_60cf00(int index, RegistrationVisitor* visit) {
    return RegistrationGroup::At(index).Visit(visit);
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0060cd70, nfs::lua::MakeRecord_60cd70);
NFS_DIAGNOSTIC_CODE(0x0060cd70, nfs::lua::MakeRecord_60cd70);
NFS_BIND_CODE(0x0060cf00, nfs::lua::ForEach_60cf00);
NFS_DIAGNOSTIC_CODE(0x0060cf00, nfs::lua::ForEach_60cf00);
