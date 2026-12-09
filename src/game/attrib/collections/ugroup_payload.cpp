#include "game/attrib/collections/ugroup.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* block);
unsigned bGetMallocSize(const void* block);
}

namespace nfs::attrib {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

volatile UGroupRecord& Fields(UGroupRecord* record) { return *record; }
const volatile UGroupRecord& Fields(const UGroupRecord* record) { return *record; }
volatile UGroup& Fields(UGroup* group) { return *group; }
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }

unsigned DescriptorHeapFlags() {
    return *::nfs::OpaqueAt<void*>(NFS_AT(bss_0091DD7C)) != nullptr ? 0x40u : 0u;
}
unsigned StorageHeapFlags() { return NFS_OBJ(bss_0091DD7C) != 0 ? 0x40u : 0u; }
void* Allocate(unsigned size, unsigned flags) {
    return ::nfs::Named<void*(unsigned, unsigned)>(&memory::HeapAlloc)(size, flags);
}
void Free(void* block) { ::nfs::Named<void(void*)>(&memory::HeapFree)(block); }
unsigned AllocationSize(const void* block) {
    return ::nfs::Named<unsigned(const void*)>(&memory::bGetMallocSize)(block);
}

// Forward byte copying is intentional, including overlapping payloads.
void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     : : "memory", "cc");
}

// Retain the four native bitfield publications, including source == target.
unsigned CopyMetadata(UGroupRecord* target, const UGroupRecord* source) {
    Fields(target).key = Fields(source).key;
    const unsigned incoming = Fields(source).flags;
    unsigned word = (Fields(target).flags & 0xfffffffcu) | (incoming & 1u);
    Fields(target).flags = word;
    word = ((incoming ^ word) & 4u) ^ word;
    Fields(target).flags = word;
    word = ((incoming ^ word) & 0xf8u) ^ word;
    Fields(target).flags = word;
    word = ((incoming ^ word) & 0xffu) ^ incoming;
    Fields(target).flags = word;
    Fields(target).unk_08 = Fields(source).unk_08;
    Fields(target).payload = 0u;
    return word;
}

void EnsurePayloadCapacity(UGroupRecord* record, unsigned size) {
    const unsigned word = Fields(record).flags;
    const unsigned capacity = word >> 8;
    if (capacity < size || capacity - size > 0x100u) {
        if ((word & 4u) != 0u && Fields(record).payload != 0u) {
            Free(Pointer(Fields(record).payload));
        }
        Fields(record).flags = Fields(record).flags | 4u;
        Fields(record).payload = Address(Allocate(size, StorageHeapFlags()));
    }
}
}  // namespace

// 5C7A70: owned payloads are cloned; borrowed offsets become absolute.
UGroupRecord* UGroupRecord::CopyPayloadFrom(const UGroupRecord* source) {
    const unsigned word = CopyMetadata(this, source);
    if ((word & 4u) != 0u) {
        void* const block = Allocate(word >> 8, DescriptorHeapFlags());
        Fields(this).payload = Address(block);
        // Allocation may mutate either descriptor. Read both fields afterwards.
        CopyForward(block, Pointer(Fields(source).payload), Fields(this).flags >> 8);
    } else {
        unsigned payload = Fields(source).payload;
        if ((Fields(source).flags & 2u) != 0u) payload += Address(source);
        Fields(this).payload = payload;
    }
    return this;
}

// 5C7B30: initialize metadata before allocation; null input still owns a block.
UGroupRecord* UGroupRecord::BuildOwnedPayload(const void* data, unsigned size,
        unsigned held, unsigned tag, unsigned suffix, unsigned kind) {
    unsigned name = tag;
    if (suffix != 0xffffffffu) name = (tag & 0xffff0000u) | suffix;
    Fields(this).key = name;
    unsigned word = ((size << 5) | (kind & 0x1fu)) << 3;
    word |= suffix != 0xffffffffu ? 1u : 0u;
    Fields(this).unk_08 = held;
    Fields(this).payload = 0u;
    const unsigned flags = DescriptorHeapFlags();
    word |= 4u;
    Fields(this).flags = word;
    void* const block = Allocate(word >> 8, flags);
    Fields(this).payload = Address(block);
    if (data != nullptr) CopyForward(block, data, Fields(this).flags >> 8);
    return this;
}

// 5C7C10: reuse the current capacity within the native 0x100-byte slack.
void UGroupRecord::StorePayload(const void* data, unsigned size, unsigned tag) {
    EnsurePayloadCapacity(this, size);
    CopyBlock(Pointer(Fields(this).payload), data, size);
    Fields(this).flags = (Fields(this).flags & 0xffu) | size << 8;
    Fields(this).unk_08 = tag;
}

// 5C8010: grow shared storage, then publish one second-range slot.
UGroupRecord* UGroup::AppendSecondSlot() {
    if (Fields(this).recordBase == 0u) {
        Fields(this).recordBase = Address(Allocate(0x40u, StorageHeapFlags()));
    }
    const unsigned size = AllocationSize(Pointer(Fields(this).recordBase));
    const unsigned used = ((Fields(this).packed >> 5) + Fields(this).secondCount) << 4;
    if (size - used < 0x10u) {
        void* const grown = Allocate(size + 0x40u, StorageHeapFlags());
        CopyBlock(grown, Pointer(Fields(this).recordBase), used);
        Free(Pointer(Fields(this).recordBase));
        Fields(this).recordBase = Address(grown);
    }
    Fields(this).packed = Fields(this).packed & ~8u;
    Fields(this).secondCount = Fields(this).secondCount + 1u;
    return reinterpret_cast<UGroupRecord*>(Fields(this).recordBase + used);
}

UGroupRecord* UGroup::AppendOwnedPayload(const void* data, unsigned size,
        unsigned held, unsigned tag, unsigned suffix, unsigned kind) {
    UGroupRecord* const slot = AppendSecondSlot();
    return slot != nullptr ? slot->BuildOwnedPayload(data, size, held, tag, suffix, kind) : nullptr;
}

UGroupRecord* UGroup::AppendCopiedPayload(const UGroupRecord* source) {
    UGroupRecord* const slot = AppendSecondSlot();
    return slot != nullptr ? slot->CopyPayloadFrom(source) : nullptr;
}

// 5CF2E0 captures the source before growth can move the shared record buffer.
UGroupRecord* UGroup::AppendOwnedPayloadCopy(const UGroupRecord* source) {
    const unsigned flags = Fields(source).flags;
    unsigned payload = Fields(source).payload;
    if ((flags & 2u) != 0u) payload = Address(source) + payload;
    const unsigned held = Fields(source).unk_08;
    const unsigned name = Fields(source).key;
    unsigned tag = name;
    unsigned suffix = 0xffffffffu;
    if ((flags & 1u) != 0u) {
        tag = (name & 0xffff2020u) | 0x2020u;
        suffix = name & 0xffffu;
    }
    const unsigned kind = (flags >> 3) & 0x1fu;
    UGroupRecord* const slot = AppendSecondSlot();
    return slot != nullptr ? slot->BuildOwnedPayload(Pointer(payload), flags >> 8,
        held, tag, suffix, kind) : nullptr;
}

UGroupRecord* NFS_THISCALL UGroupRecordCopyPayload(UGroupRecord* self, const UGroupRecord* source) {
    return self->CopyPayloadFrom(source);
}
UGroupRecord* NFS_THISCALL UGroupRecordBuildOwnedPayload(UGroupRecord* self, const void* data,
        unsigned size, unsigned held, unsigned tag, unsigned suffix, unsigned kind) {
    return self->BuildOwnedPayload(data, size, held, tag, suffix, kind);
}
void NFS_THISCALL UGroupRecordStorePayload(UGroupRecord* self, const void* data, unsigned size, unsigned tag) {
    self->StorePayload(data, size, tag);
}
UGroupRecord* NFS_THISCALL UGroupAppendSecondSlot(UGroup* self) { return self->AppendSecondSlot(); }
UGroupRecord* NFS_THISCALL UGroupAppendOwnedPayload(UGroup* self, const void* data,
        unsigned size, unsigned held, unsigned tag, unsigned suffix, unsigned kind) {
    return self->AppendOwnedPayload(data, size, held, tag, suffix, kind);
}
UGroupRecord* NFS_THISCALL UGroupAppendCopiedPayload(UGroup* self, const UGroupRecord* source) {
    return self->AppendCopiedPayload(source);
}
UGroupRecord* NFS_THISCALL UGroupAppendOwnedPayloadCopy(UGroup* self, const UGroupRecord* source) {
    return self->AppendOwnedPayloadCopy(source);
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c7a70, nfs::attrib::UGroupRecordCopyPayload);
NFS_DIAGNOSTIC_CODE(0x005c7a70, nfs::attrib::UGroupRecordCopyPayload);
NFS_BIND_CODE(0x005c7b30, nfs::attrib::UGroupRecordBuildOwnedPayload);
NFS_DIAGNOSTIC_CODE(0x005c7b30, nfs::attrib::UGroupRecordBuildOwnedPayload);
NFS_BIND_CODE(0x005c7c10, nfs::attrib::UGroupRecordStorePayload);
NFS_DIAGNOSTIC_CODE(0x005c7c10, nfs::attrib::UGroupRecordStorePayload);
NFS_BIND_CODE(0x005c8010, nfs::attrib::UGroupAppendSecondSlot);
NFS_DIAGNOSTIC_CODE(0x005c8010, nfs::attrib::UGroupAppendSecondSlot);
NFS_BIND_CODE(0x005cf200, nfs::attrib::UGroupAppendOwnedPayload);
NFS_DIAGNOSTIC_CODE(0x005cf200, nfs::attrib::UGroupAppendOwnedPayload);
NFS_BIND_CODE(0x005cf280, nfs::attrib::UGroupAppendCopiedPayload);
NFS_DIAGNOSTIC_CODE(0x005cf280, nfs::attrib::UGroupAppendCopiedPayload);
NFS_BIND_CODE(0x005cf2e0, nfs::attrib::UGroupAppendOwnedPayloadCopy);
NFS_DIAGNOSTIC_CODE(0x005cf2e0, nfs::attrib::UGroupAppendOwnedPayloadCopy);
