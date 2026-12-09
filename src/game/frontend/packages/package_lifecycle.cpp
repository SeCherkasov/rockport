#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/packages/fepackage.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::stl {
void NFS_THISCALL UnlinkAndPoison(void* list, unsigned* node);
}

namespace nfs::frontend {

namespace {
using DestroyArray = void NFS_STDCALL(void*, unsigned, int, void*);

struct __attribute__((may_alias)) ListNode {
    unsigned table;
    ListNode* next;
    ListNode* previous;
    unsigned unk_0c;
    void* block;
};
static_assert(offsetof(ListNode, block) == 0x10);

void FreeBlock(void* block) {
    ::nfs::memory::runtime::Release(block);
}

void DestroyCountedArray(void* array, void* destroy) {
    void* const block = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(array) - 4u);
    const int count = *static_cast<const volatile int*>(block);
    ::nfs::array::DestroyElements(array, 0x10, count, reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(destroy));
    FreeBlock(block);
}

void ClearList(PackageList* list) {
    static_cast<volatile PackageList*>(list)->table =
        NFS_AT(rdata_008A2C14, 4);
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(list));
}

void ReleaseName(FEPackage* package) {
    auto* const fields = static_cast<volatile FEPackage*>(package);
    const char* const name = fields->name;
    fields->table = NFS_AT(rdata_008A2C14, 0x18);
    if (name != nullptr) {
        FreeBlock(const_cast<char*>(name));
    }
    fields->table = NFS_AT(rdata_008A2C14);
}

struct Destruction {
    FEPackage* package;
    volatile int stage = -1;
};

void UnwindMembers(void* payload);

void DestroyMember(void* payload) {
    auto& scope = *static_cast<Destruction*>(payload);
    FEPackage* const package = scope.package;
    const int stage = scope.stage;
    scope.stage = stage - 1;
    switch (stage) {
    case 5:
        ClearList(&package->list_9c);
        break;
    case 4:
        FreeBlock(static_cast<volatile FEPackage*>(package)->field_90);
        break;
    case 3:
        ClearList(&package->list_74);
        break;
    case 2:
        ClearList(&package->list_54);
        break;
    case 1:
        ClearList(&package->objects);
        break;
    case 0:
        ReleaseName(package);
        break;
    }
}

void UnwindMembers(void* payload) {
    auto& scope = *static_cast<Destruction*>(payload);
    if (scope.stage >= 0) {
        platform::RunWithRuntimeCleanup(DestroyMember, UnwindMembers, payload);
    }
}

void DestroyPackage(void* payload) {
    auto& scope = *static_cast<Destruction*>(payload);
    FEPackage* const package = scope.package;
    auto* const fields = static_cast<volatile FEPackage*>(package);
    fields->table = NFS_AT(rdata_008A2DEC, 0x14);
    void* const nameStorage = fields->field_38;
    scope.stage = 5;
    FreeBlock(nameStorage);
    void* const resources = reinterpret_cast<void*>(fields->field_68);
    if (resources != nullptr) {
        FreeBlock(resources);
    }
    void* const array = fields->field_70;
    if (array != nullptr) {
        DestroyCountedArray(array, CodeAddress<void*>(0x005ad810u));
    }
    void* const names = fields->field_98;
    if (names != nullptr) {
        FreeBlock(names);
    }
    PackageMouseState* const states = fields->mouseStates;
    if (states != nullptr) {
        DestroyCountedArray(states, CodeAddress<void*>(0x005b1ab0u));
    }

    auto* const list = static_cast<volatile PackageList*>(&package->list_9c);
    auto* node = static_cast<ListNode*>(list->head);
    if (node != nullptr) {
        stl::UnlinkAndPoison(
            &package->list_9c, reinterpret_cast<unsigned*>(node));
        do {
            auto* const links = static_cast<volatile ListNode*>(node);
            FreeBlock(links->block);
            using DeleteNode = void NFS_THISCALL(void*, int);
            const unsigned table = links->table;
            (*reinterpret_cast<DeleteNode**>(table))(node, 1);
            node = static_cast<ListNode*>(list->head);
            if (node != nullptr) {
                auto* const head = static_cast<volatile ListNode*>(node);
                list->head = head->next;
                if (node == list->tail) {
                    list->tail = head->previous;
                }
                ListNode* const previous = head->previous;
                if (previous != nullptr) {
                    static_cast<volatile ListNode*>(previous)->next = head->next;
                }
                ListNode* const next = head->next;
                if (next != nullptr) {
                    static_cast<volatile ListNode*>(next)->previous =
                        head->previous;
                }
                head->next = reinterpret_cast<ListNode*>(0xabadcafeu);
                head->previous = reinterpret_cast<ListNode*>(0xabadcafeu);
                list->count = list->count - 1u;
            }
        } while (node != nullptr);
    }
    void* const extra = fields->field_88;
    if (extra != nullptr) {
        FreeBlock(extra);
    }
    scope.stage = 4;
    ClearList(&package->list_9c);
    FreeBlock(fields->field_90);
    scope.stage = 2;
    ClearList(&package->list_74);
    scope.stage = 1;
    ClearList(&package->list_54);
    scope.stage = 0;
    ClearList(&package->objects);
    // The native base credit remains armed through the name release.
    ReleaseName(package);
    scope.stage = -1;
}
}  // namespace

void FEPackage::Initialize() {
    auto* const fields = static_cast<volatile FEPackage*>(this);
    fields->table = NFS_AT(rdata_008A2DEC, 0x14);
    fields->next = reinterpret_cast<FEPackage*>(0xabadcafeu);
    fields->previous = reinterpret_cast<FEPackage*>(0xabadcafeu);
    fields->name = nullptr;
    fields->nameHash = 0;
    fields->field_4c = nullptr;
    fields->field_50 = nullptr;
    fields->field_48 = 0;
    fields->field_44 = NFS_AT(rdata_008A2C14, 4);
    fields->field_54 = NFS_AT(rdata_008A2C14, 4);
    fields->field_5c = nullptr;
    fields->field_60 = nullptr;
    fields->field_58 = 0;
    fields->field_7c = nullptr;
    fields->field_80 = nullptr;
    fields->field_78 = 0;
    fields->field_74 = NFS_AT(rdata_008A2D18, 0x30);
    fields->field_90 = nullptr;
    fields->field_94 = 0;
    fields->field_9c = NFS_AT(rdata_008A2C14, 4);
    fields->field_a4 = nullptr;
    fields->field_a8 = nullptr;
    fields->field_a0 = 0;
    fields->messageMask = 0xff;
    fields->savedMessageMask = 0xff;
    fields->unk_28 = 0;
    fields->field_14 = 0;
    fields->flag_15 = 0;
    fields->field_16 = 0;
    fields->field_17 = 0;
    fields->sortKey = 0;
    fields->field_18 = 0;
    fields->field_38 = nullptr;
    fields->parent = nullptr;
    fields->data = nullptr;
    fields->field_64 = 0;
    fields->field_68 = 0;
    fields->field_6c = 0;
    fields->field_70 = nullptr;
    fields->field_8c = nullptr;
    fields->field_98 = nullptr;
    fields->mouseStates = nullptr;
    fields->field_b0 = 0;
    fields->field_84 = 0;
    fields->field_88 = nullptr;
}

void NFS_THISCALL FEPackage::Destroy(FEPackage* self) {
    Destruction scope{self};
    platform::RunWithRuntimeCleanup(DestroyPackage, UnwindMembers, &scope);
}

__attribute__((naked, noipa)) FEPackage* NFS_THISCALL
FEPackage::DeleteEntry(FEPackage*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&Destroy, &memory::runtime::ReleaseUnspecified);
}

}  // namespace nfs::frontend
