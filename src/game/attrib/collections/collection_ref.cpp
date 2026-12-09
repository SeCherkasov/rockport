#include "game/attrib/database/current_database.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/database/database.h"
#include "core/hook.h"

namespace nfs::attrib {
static_assert(offsetof(Class, key) == 0);
static_assert(offsetof(Collection, owner_class) == 0x14);
namespace {
Class* FindReferenceClass(const CollectionRef* reference) {
    const unsigned key = static_cast<const volatile CollectionRef*>(reference)->class_key;
    return key != 0 ? Database::FindClass(CurrentDatabase(), key)
                    : nullptr;
}
Collection* CacheCollection(CollectionRef* reference, Collection* found) {
    auto* const fields = static_cast<volatile CollectionRef*>(reference);
    fields->collection = found;
    if (found != nullptr) ++static_cast<volatile Collection*>(found)->ref_count;
    // The increment can alias the cache word; the native return reads it again.
    return fields->collection;
}
}  // namespace

Class* CollectionRef::GetClass() {
    Collection* const cached = static_cast<volatile CollectionRef*>(this)->collection;
    if (cached != nullptr) {
        return static_cast<Class*>(static_cast<volatile Collection*>(cached)->owner_class);
    }
    return FindReferenceClass(this);
}
Collection* CollectionRef::Resolve() {
    auto* const fields = static_cast<volatile CollectionRef*>(this);
    const unsigned wanted = fields->collection_key;
    if (wanted == 0) return nullptr;
    if (fields->collection != nullptr) return fields->collection;
    Class* const described = FindReferenceClass(this);
    if (described == nullptr) return nullptr;
    return CacheCollection(this, Class::FindCollection(described, wanted));
}
namespace {
// A cdecl worker avoids GCC describing its stack-alignment scratch EDI as
// the caller's EDI while unwinding the epilogue of the thiscall method.
__attribute__((cdecl, noipa, force_align_arg_pointer))
Collection* ResolveDefaultReference(CollectionRef* reference) {
    auto* const fields = static_cast<volatile CollectionRef*>(reference);
    if (fields->collection != nullptr) return fields->collection;
    Class* const described = FindReferenceClass(reference);
    if (described == nullptr) return nullptr;
    // This key is fresh after the class lookup, unlike Resolve's held key.
    const unsigned wanted = fields->collection_key;
    return CacheCollection(reference, described->FindCollectionOrDefault(wanted));
}
}  // namespace

Collection* CollectionRef::ResolveOrDefault() {
    return ResolveDefaultReference(this);
}
void CollectionRef::Release() {
    auto* const fields = static_cast<volatile CollectionRef*>(this);
    Collection* const held = fields->collection;
    if (held == nullptr) return;
    held->ReleaseReference();
    // Reentrant release sees the old cache until the call has returned.
    fields->collection = nullptr;
}
CollectionRef* CollectionRef::CopyFrom(const CollectionRef* source) {
    auto* const fields = static_cast<volatile CollectionRef*>(this);
    const auto* const input = static_cast<const volatile CollectionRef*>(source);
    fields->class_key = input->class_key;
    fields->collection_key = input->collection_key;
    Collection* const held = input->collection;
    fields->collection = held;
    if (held != nullptr) ++static_cast<volatile Collection*>(held)->ref_count;
    return this;
}
CollectionRef* CollectionRef::AssignFrom(const CollectionRef* source) {
    Release();
    return CopyFrom(source);
}
void CollectionRef::AttachCollection(Collection* value) {
    auto* const fields = static_cast<volatile CollectionRef*>(this);
    if (value == nullptr) {
        fields->collection_key = 0;
        return;
    }
    auto* const input = static_cast<volatile Collection*>(value);
    auto* const described = static_cast<Class*>(input->owner_class);
    const unsigned classKey = described != nullptr
        ? static_cast<volatile Class*>(described)->key : 0u;
    fields->class_key = classKey;
    fields->collection_key = input->name_key;
    fields->collection = value;
    ++input->ref_count;
}
void CollectionRef::SetCollection(Collection* value) {
    Release();
    AttachCollection(value);
}
unsigned Collection::Key(const Collection* value) {
    return value != nullptr ? static_cast<const volatile Collection*>(value)->name_key : 0u;
}
CollectionHandle* CollectionHandle::InitializeResolvedReference(Collection* resolved, unsigned extra) {
    auto* const fields = static_cast<volatile CollectionHandle*>(this);
    fields->collection = resolved;
    fields->base = 0;
    fields->unknown_0c = extra;
    fields->flags = 0;
    fields->cursor_count = 0;
    if (resolved != nullptr) {
        auto* const source = static_cast<volatile Collection*>(resolved);
        if (source->data_owner == 0) fields->flags = kHandleFlagOwnsData;
        fields->base = source->base;
        ++source->ref_count;
    }
    return this;
}
CollectionHandle* CollectionHandle::InitializeFromRef(CollectionRef* reference,
                                                     unsigned extra, void* context) {
    static_cast<volatile CollectionHandle*>(this)->unknown_00 = context;
    Collection* const resolved = reference->Resolve();
    return InitializeResolvedReference(resolved, extra);
}

Class* NFS_THISCALL CollectionRef::GetClassStorage(CollectionRef* self) { return self->GetClass(); }
Collection* NFS_THISCALL CollectionRef::ResolveStorage(CollectionRef* self) { return self->Resolve(); }
Collection* NFS_THISCALL CollectionRef::ResolveOrDefaultStorage(CollectionRef* self) {
    return self->ResolveOrDefault();
}
void NFS_THISCALL CollectionRef::ReleaseStorage(CollectionRef* self) { self->Release(); }
CollectionRef* NFS_THISCALL CollectionRef::CopyStorage(CollectionRef* self, const CollectionRef* source) {
    return self->CopyFrom(source);
}
void NFS_THISCALL CollectionRef::ReleaseIfHeldStorage(CollectionRef* self) {
    if (static_cast<volatile CollectionRef*>(self)->collection != nullptr) self->Release();
}
unsigned Collection::KeyStorage(const Collection* value) { return Key(value); }

CollectionRef* CollectionRef::AssignArguments(CollectionRef* self,
                                              const CollectionRef* const volatile* source) {
    self->Release();
    const CollectionRef* const held = *source;
    return self->CopyFrom(held);
}
Collection* CollectionRef::SetCollectionArguments(CollectionRef* self,
                                                  Collection* const volatile* value) {
    self->Release();
    Collection* const held = *value;
    self->AttachCollection(held);
    return held;
}
CollectionHandle* CollectionHandle::InitializeReferenceArguments(
        CollectionHandle* self, const volatile ReferenceParameters* arguments) {
    // S12 and S4 are held before publishing context. S8 stays fresh after Resolve.
    void* const context = arguments->context;
    CollectionRef* const reference = arguments->reference;
    static_cast<volatile CollectionHandle*>(self)->unknown_00 = context;
    Collection* const resolved = reference->Resolve();
    const unsigned extra = arguments->extra;
    return self->InitializeResolvedReference(resolved, extra);
}
CollectionRef* NFS_THISCALL CollectionRef::AssignStorage(CollectionRef*, const CollectionRef*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        :: [body] "i"(&CollectionRef::AssignArguments) : "memory");
}
void NFS_THISCALL CollectionRef::SetCollectionStorage(CollectionRef*, Collection*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        :: [body] "i"(&CollectionRef::SetCollectionArguments) : "memory");
}
CollectionHandle* NFS_THISCALL CollectionHandle::InitializeFromRefStorage(
        CollectionHandle*, CollectionRef*, unsigned, void*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12\n\t"
        :: [body] "i"(&CollectionHandle::InitializeReferenceArguments) : "memory");
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x004560a0, nfs::attrib::CollectionRef::GetClassStorage);
NFS_DIAGNOSTIC_CODE(0x004560a0, nfs::attrib::CollectionRef::GetClassStorage);
NFS_BIND_CODE(0x004560d0, nfs::attrib::CollectionRef::ResolveStorage);
NFS_DIAGNOSTIC_CODE(0x004560d0, nfs::attrib::CollectionRef::ResolveStorage);
NFS_BIND_CODE(0x00456120, nfs::attrib::CollectionRef::ResolveOrDefaultStorage);
NFS_DIAGNOSTIC_CODE(0x00456120, nfs::attrib::CollectionRef::ResolveOrDefaultStorage);
NFS_BIND_CODE(0x0045a8a0, nfs::attrib::CollectionRef::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x0045a8a0, nfs::attrib::CollectionRef::ReleaseStorage);
NFS_BIND_CODE(0x00452950, nfs::attrib::CollectionRef::CopyStorage);
NFS_DIAGNOSTIC_CODE(0x00452950, nfs::attrib::CollectionRef::CopyStorage);
NFS_BIND_CODE(0x0045beb0, nfs::attrib::CollectionRef::AssignStorage);
NFS_DIAGNOSTIC_CODE(0x0045beb0, nfs::attrib::CollectionRef::AssignStorage);
NFS_BIND_CODE(0x004528d0, nfs::attrib::Collection::KeyStorage);
NFS_DIAGNOSTIC_CODE(0x004528d0, nfs::attrib::Collection::KeyStorage);
NFS_BIND_CODE(0x00456cb0, nfs::attrib::CollectionHandle::InitializeFromRefStorage);
NFS_DIAGNOSTIC_CODE(0x00456cb0, nfs::attrib::CollectionHandle::InitializeFromRefStorage);
NFS_BIND_CODE(0x0045bf10, nfs::attrib::CollectionRef::SetCollectionStorage);
NFS_DIAGNOSTIC_CODE(0x0045bf10, nfs::attrib::CollectionRef::SetCollectionStorage);
NFS_BIND_CODE(0x0068c270, nfs::attrib::CollectionRef::ReleaseIfHeldStorage);
NFS_DIAGNOSTIC_CODE(0x0068c270, nfs::attrib::CollectionRef::ReleaseIfHeldStorage);
// Exact original JMP alias, preserving the established shared entry identity.
NFS_BIND_CODE(0x0068c260, nfs::attrib::CollectionRef::ResolveStorage);
NFS_DIAGNOSTIC_CODE(0x0068c260, nfs::attrib::CollectionRef::ResolveStorage);
