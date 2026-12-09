#include "game/ai/targets/target_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/legacy/class_00891100.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

// Borrow existing storage; neither this operation nor the raw view owns it.
struct AITarget::Initialization {
    void* self;
    void* owner;

    void InitializeFields() {
        auto* const obj = static_cast<::nfs::ai::Class_00891100*>(self);
        obj->field_c = owner;
        obj->field_0 = NFS_AT(rdata_008910FC, __builtin_offsetof(::nfs::copy::Rdata_008910FC, field_04));
        obj->field_10 = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        obj->field_14 = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        obj->field_18 = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        obj->field_1c = 0;
        obj->field_20 = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        obj->field_24 = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        obj->field_28 = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        obj->field_2c = 0;
    }

    void JoinTargetList() {
        auto* const link = reinterpret_cast<containers::RingLinks*>(
            static_cast<unsigned char*>(self) + offsetof(AITarget, next));
        auto& head = TargetRegistry().head;
        auto* const tail = static_cast<containers::RingLinks*>(head.previous);
        static_cast<volatile containers::RingLinks*>(tail)->next = link;
        static_cast<volatile containers::RingLinks&>(head).previous = link;
        auto& links = *static_cast<volatile containers::RingLinks*>(link);
        links.previous = tail;
        links.next = &head;
    }
};

// 0x00418000, AITarget::AITarget. Full self reply, native ECX + one word/RET4.
__attribute__((force_align_arg_pointer))
AITarget* NFS_THISCALL AITarget::Initialize(AITarget* self, void* seeker) {
    Initialization operation{self, seeker};
    operation.InitializeFields();
    operation.JoinTargetList();
    return self;
}

void* AITarget::Unlink() {
    table = NFS_AT(rdata_008910FC, offsetof(copy::Rdata_008910FC, field_04));
    void* const nextLink = next;
    void* const previousLink = previous;
    *static_cast<void* volatile*>(previousLink) = nextLink;
    *(static_cast<void* volatile*>(nextLink) + 1) = previousLink;
    return nextLink;
}

void* NFS_THISCALL AITarget::UnlinkEntry(AITarget* self) {
    return self->Unlink();
}

AITarget* AITarget::DeleteIncoming(AITarget* self, const volatile unsigned char* flags) {
    self->Unlink();
    if ((*flags & 1u) != 0u && Opaque(self) != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(AITarget), nullptr);
    }
    return self;
}

AITarget* NFS_THISCALL AITarget::DeleteEntry(AITarget*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteIncoming) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00418000, nfs::ai::AITarget::Initialize);
NFS_DIAGNOSTIC_CODE(0x00418000, nfs::ai::AITarget::Initialize);
NFS_BIND_CODE(0x00418070, nfs::ai::AITarget::UnlinkEntry);
NFS_DIAGNOSTIC_CODE(0x00418070, nfs::ai::AITarget::UnlinkEntry);
NFS_BIND_CODE(0x00423830, nfs::ai::AITarget::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00423830, nfs::ai::AITarget::DeleteEntry);
