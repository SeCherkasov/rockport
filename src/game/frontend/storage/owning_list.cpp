#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/storage/owning_list.h"
#include "core/hook.h"
#include "game/runtime/exit_registry.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* list, unsigned* node);
}

namespace nfs::frontend {
namespace {


FEOwningList* PoolList(unsigned address) {
    return reinterpret_cast<FEOwningList*>(address);
}

}  // namespace

FEOwningList* NFS_THISCALL FEOwningList::Initialize(FEOwningList* self) {
    auto* const fields = static_cast<volatile FEOwningList*>(self);
    fields->table = NFS_AT(rdata_008A2C14, 0x4u);
    fields->head = nullptr;
    fields->tail = nullptr;
    fields->count = 0;
    return self;
}

void NFS_THISCALL FEOwningList::InitializeElement(void*) {
    // The array iterator ignores the reply; the published entry retains
    // the initialized list address in full EAX.
    asm volatile("jmp %P[initialize]" : : [initialize] "i"(&FEOwningList::Initialize) : "memory");
}

void NFS_THISCALL FEOwningList::DestroyElement(void*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[clear]"
        : : [table] "i"(NFS_AT(rdata_008A2C14, 4)),
            [clear] "i"(&FEOwningList::Clear) : "memory");
}

void NFS_THISCALL FEOwningList::Destroy(FEOwningList* self) {
    static_cast<volatile FEOwningList*>(self)->table = NFS_AT(rdata_008A2C14, 0x4u);
    Clear(self);
}

// Later heads are detached locally in this alias-visible order; only the
// first head goes through the established unlink provider.
void FEOwningList::DetachHead(FEOwningListNode* node) {
    auto* const fields = static_cast<volatile FEOwningList*>(this);
    auto* const selected = static_cast<volatile FEOwningListNode*>(node);
    fields->head = selected->next;
    if (node == fields->tail) {
        fields->tail = selected->previous;
    }
    FEOwningListNode* const previous = selected->previous;
    if (previous != nullptr) {
        static_cast<volatile FEOwningListNode*>(previous)->next = selected->next;
    }
    FEOwningListNode* const next = selected->next;
    if (next != nullptr) {
        static_cast<volatile FEOwningListNode*>(next)->previous = selected->previous;
    }
    selected->next = reinterpret_cast<FEOwningListNode*>(0xabadcafeu);
    selected->previous = reinterpret_cast<FEOwningListNode*>(0xabadcafeu);
    fields->count = fields->count - 1u;
}

// Native 5B3B20 holds the first node across unlink and obtains every subsequent
// node from the fresh list head after the deleting callback.
void NFS_THISCALL FEOwningList::Clear(FEOwningList* self) {
    auto* const fields = static_cast<volatile FEOwningList*>(self);
    FEOwningListNode* node = fields->head;
    if (node != nullptr) {
        stl::UnlinkAndPoison(self, reinterpret_cast<unsigned*>(node));
    }
    while (node != nullptr) {
        using DeleteNode = void NFS_THISCALL(FEOwningListNode*, unsigned);
        auto* const selected = static_cast<volatile FEOwningListNode*>(node);
        DeleteNode* const destroy =
            *reinterpret_cast<DeleteNode* volatile*>(selected->table);
        destroy(node, 1u);
        node = fields->head;
        if (node != nullptr) {
            self->DetachHead(node);
        }
    }
}

// The four packed startup slots at 0x008EA648..0x008EA654 create the
// list header of each pool before registering its corresponding teardown.
void DestroyKeyCellPoolAtExit() {
    FEOwningList::Destroy(PoolList(NFS_AT(bss_0091DD2C)));
}

int InitializeKeyCellPool() {
    FEOwningList::Initialize(PoolList(NFS_AT(bss_0091DD2C)));
    return runtime::ExitRegistry::RegisterAtExit(DestroyKeyCellPoolAtExit);
}

void DestroyObjectCellPoolAtExit() {
    FEOwningList::Destroy(PoolList(NFS_AT(bss_0091DD3C)));
}

int InitializeObjectCellPool() {
    FEOwningList::Initialize(PoolList(NFS_AT(bss_0091DD3C)));
    return runtime::ExitRegistry::RegisterAtExit(DestroyObjectCellPoolAtExit);
}

void DestroyVariableSizeCellPoolAtExit() {
    FEOwningList::Destroy(PoolList(NFS_AT(bss_0091DD1C)));
}

int InitializeVariableSizeCellPool() {
    FEOwningList::Initialize(PoolList(NFS_AT(bss_0091DD1C)));
    return runtime::ExitRegistry::RegisterAtExit(DestroyVariableSizeCellPoolAtExit);
}

void DestroyTrackCellPoolAtExit() {
    FEOwningList::Destroy(PoolList(NFS_AT(bss_0091DD0C)));
}

int InitializeTrackCellPool() {
    FEOwningList::Initialize(PoolList(NFS_AT(bss_0091DD0C)));
    return runtime::ExitRegistry::RegisterAtExit(DestroyTrackCellPoolAtExit);
}


namespace {

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyScalarOwningList(FEOwningList*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2C14, 4)),
            [base] "i"(&FEOwningList::Clear) : "memory");
}

__attribute__((naked, noipa, no_icf))
FEOwningList* NFS_THISCALL DeleteScalarOwningList(FEOwningList*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyScalarOwningList, &memory::runtime::Release);
}

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyFirstEmbeddedOwningList(FEOwningList*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2C14, 4)),
            [base] "i"(&FEOwningList::Clear) : "memory");
}

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroySecondEmbeddedOwningList(FEOwningList*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008A2C14, 4)),
            [base] "i"(&FEOwningList::Clear) : "memory");
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b3b20, nfs::frontend::FEOwningList::Clear);
NFS_DIAGNOSTIC_CODE(0x005b3b20, nfs::frontend::FEOwningList::Clear);

NFS_BIND_CODE(0x00886740, nfs::frontend::InitializeKeyCellPool);
NFS_DIAGNOSTIC_CODE(0x00886740, nfs::frontend::InitializeKeyCellPool);
NFS_BIND_CODE(0x0088e520, nfs::frontend::DestroyKeyCellPoolAtExit);
NFS_DIAGNOSTIC_CODE(0x0088e520, nfs::frontend::DestroyKeyCellPoolAtExit);
NFS_BIND_CODE(0x005ba1f0, nfs::frontend::FEOwningList::Initialize);
NFS_DIAGNOSTIC_CODE(0x005ba1f0, nfs::frontend::FEOwningList::Initialize);
NFS_BIND_CODE(0x005ba210, nfs::frontend::FEOwningList::Destroy);
NFS_DIAGNOSTIC_CODE(0x005ba210, nfs::frontend::FEOwningList::Destroy);

NFS_BIND_CODE(0x00886760, nfs::frontend::InitializeObjectCellPool);
NFS_DIAGNOSTIC_CODE(0x00886760, nfs::frontend::InitializeObjectCellPool);
NFS_BIND_CODE(0x0088e530, nfs::frontend::DestroyObjectCellPoolAtExit);
NFS_DIAGNOSTIC_CODE(0x0088e530, nfs::frontend::DestroyObjectCellPoolAtExit);
NFS_BIND_CODE(0x005bb2e0, nfs::frontend::FEOwningList::Initialize);
NFS_DIAGNOSTIC_CODE(0x005bb2e0, nfs::frontend::FEOwningList::Initialize);
NFS_BIND_CODE(0x005bb300, nfs::frontend::FEOwningList::Destroy);
NFS_DIAGNOSTIC_CODE(0x005bb300, nfs::frontend::FEOwningList::Destroy);

NFS_BIND_CODE(0x00886780, nfs::frontend::InitializeVariableSizeCellPool);
NFS_DIAGNOSTIC_CODE(0x00886780, nfs::frontend::InitializeVariableSizeCellPool);
NFS_BIND_CODE(0x0088e540, nfs::frontend::DestroyVariableSizeCellPoolAtExit);
NFS_DIAGNOSTIC_CODE(0x0088e540, nfs::frontend::DestroyVariableSizeCellPoolAtExit);
NFS_BIND_CODE(0x005bc020, nfs::frontend::FEOwningList::Initialize);
NFS_DIAGNOSTIC_CODE(0x005bc020, nfs::frontend::FEOwningList::Initialize);
NFS_BIND_CODE(0x005bc040, nfs::frontend::FEOwningList::Destroy);
NFS_DIAGNOSTIC_CODE(0x005bc040, nfs::frontend::FEOwningList::Destroy);

NFS_BIND_CODE(0x008867a0, nfs::frontend::InitializeTrackCellPool);
NFS_DIAGNOSTIC_CODE(0x008867a0, nfs::frontend::InitializeTrackCellPool);
NFS_BIND_CODE(0x0088e550, nfs::frontend::DestroyTrackCellPoolAtExit);
NFS_DIAGNOSTIC_CODE(0x0088e550, nfs::frontend::DestroyTrackCellPoolAtExit);
NFS_BIND_CODE(0x005bcb20, nfs::frontend::FEOwningList::Initialize);
NFS_DIAGNOSTIC_CODE(0x005bcb20, nfs::frontend::FEOwningList::Initialize);
NFS_BIND_CODE(0x005bcb40, nfs::frontend::FEOwningList::Destroy);
NFS_DIAGNOSTIC_CODE(0x005bcb40, nfs::frontend::FEOwningList::Destroy);

NFS_BIND_CODE(0x005b9570, nfs::frontend::DestroyScalarOwningList);
NFS_DIAGNOSTIC_CODE(0x005b9570, nfs::frontend::DestroyScalarOwningList);
NFS_BIND_CODE(0x005b9580, nfs::frontend::DeleteScalarOwningList);
NFS_DIAGNOSTIC_CODE(0x005b9580, nfs::frontend::DeleteScalarOwningList);
NFS_BIND_CODE(0x005bb600, nfs::frontend::DestroyFirstEmbeddedOwningList);
NFS_DIAGNOSTIC_CODE(0x005bb600, nfs::frontend::DestroyFirstEmbeddedOwningList);
NFS_BIND_CODE(0x005bb610, nfs::frontend::DestroySecondEmbeddedOwningList);
NFS_DIAGNOSTIC_CODE(0x005bb610, nfs::frontend::DestroySecondEmbeddedOwningList);
NFS_BIND_CODE(0x005b9540, nfs::frontend::FEOwningList::DestroyElement);
NFS_DIAGNOSTIC_CODE(0x005b9540, nfs::frontend::FEOwningList::DestroyElement);


namespace nfs::frontend {
namespace {

// These native dispatch stores leave the incoming machine reply intact.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreOwningNodeDispatch(FEOwningListNode*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_008A2C14)),
                   [dispatch] "i"(offsetof(FEOwningListNode, table))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend

namespace nfs::frontend {
__attribute__((naked, noipa))
void NFS_THISCALL FEOwningListNode::RestoreBaseDispatchStorage(void*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_008A2C14)),
                   [dispatch] "i"(offsetof(FEOwningListNode, table))
                 : "memory");
}
}  // namespace nfs::frontend


namespace nfs::frontend {
__attribute__((naked, noipa))
void NFS_THISCALL FEOwningListNode::RestoreFixedCellDispatchStorage(void*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_008A2C14)),
                   [dispatch] "i"(offsetof(FEOwningListNode, table))
                 : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ad350, nfs::frontend::FEOwningListNode::RestoreBaseDispatchStorage);
NFS_DIAGNOSTIC_CODE(0x005ad350, nfs::frontend::FEOwningListNode::RestoreBaseDispatchStorage);
NFS_BIND_CODE(0x005ad560, nfs::frontend::FEOwningListNode::RestoreFixedCellDispatchStorage);
NFS_DIAGNOSTIC_CODE(0x005ad560, nfs::frontend::FEOwningListNode::RestoreFixedCellDispatchStorage);
NFS_BIND_CODE(0x005b3c20, nfs::memory::DeleteOwnedStorage<0x005b3c20, &nfs::frontend::RestoreOwningNodeDispatch<0x005b3c40>>);
NFS_DIAGNOSTIC_CODE(0x005b3c20, nfs::memory::DeleteOwnedStorage<0x005b3c20, &nfs::frontend::RestoreOwningNodeDispatch<0x005b3c40>>);
NFS_BIND_CODE(0x005b3c40, nfs::frontend::RestoreOwningNodeDispatch<0x005b3c40>);
NFS_DIAGNOSTIC_CODE(0x005b3c40, nfs::frontend::RestoreOwningNodeDispatch<0x005b3c40>);
NFS_BIND_CODE(0x005b7850, nfs::memory::DeleteOwnedStorage<0x005b7850, &nfs::frontend::RestoreOwningNodeDispatch<0x005b7870>>);
NFS_DIAGNOSTIC_CODE(0x005b7850, nfs::memory::DeleteOwnedStorage<0x005b7850, &nfs::frontend::RestoreOwningNodeDispatch<0x005b7870>>);
NFS_BIND_CODE(0x005b7870, nfs::frontend::RestoreOwningNodeDispatch<0x005b7870>);
NFS_DIAGNOSTIC_CODE(0x005b7870, nfs::frontend::RestoreOwningNodeDispatch<0x005b7870>);
NFS_BIND_CODE(0x005b8b40, nfs::memory::DeleteOwnedStorage<0x005b8b40, &nfs::frontend::RestoreOwningNodeDispatch<0x005b8b60>>);
NFS_DIAGNOSTIC_CODE(0x005b8b40, nfs::memory::DeleteOwnedStorage<0x005b8b40, &nfs::frontend::RestoreOwningNodeDispatch<0x005b8b60>>);
NFS_BIND_CODE(0x005b8b60, nfs::frontend::RestoreOwningNodeDispatch<0x005b8b60>);
NFS_DIAGNOSTIC_CODE(0x005b8b60, nfs::frontend::RestoreOwningNodeDispatch<0x005b8b60>);

NFS_BIND_CODE(0x005ad390, nfs::frontend::FEOwningList::InitializeElement);
NFS_DIAGNOSTIC_CODE(0x005ad390, nfs::frontend::FEOwningList::InitializeElement);
