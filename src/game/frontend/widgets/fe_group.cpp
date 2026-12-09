#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/widgets/fe_group.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

namespace {
using Free = void(void*);
using CloneChild = void* NFS_THISCALL(void*, int);

FEObject* Next(FEObject* object) {
    return reinterpret_cast<FEObject*>(
        static_cast<volatile FEObject*>(object)->field_4);
}

void AppendChild(volatile FEGroup::ChildList* children, FEObject* child,
                 FEObject* tail) {
    auto* const links = static_cast<volatile FEObject*>(child);
    if (tail != nullptr) {
        FEObject* const next = Next(tail);
        links->field_4 = reinterpret_cast<unsigned>(next);
        if (next != nullptr) {
            static_cast<volatile FEObject*>(next)->field_8 =
                reinterpret_cast<unsigned>(child);
        }
        links->field_8 = reinterpret_cast<unsigned>(tail);
        static_cast<volatile FEObject*>(tail)->field_4 =
            reinterpret_cast<unsigned>(child);
    } else {
        FEObject* const head = children->head;
        links->field_4 = reinterpret_cast<unsigned>(head);
        if (head != nullptr) {
            static_cast<volatile FEObject*>(head)->field_8 =
                reinterpret_cast<unsigned>(child);
        }
        links->field_8 = 0;
        children->head = child;
    }
    if (children->tail == tail) {
        children->tail = child;
    }
    children->count = children->count + 1u;
}

struct GroupLifetime {
    FEGroup* group;
    const FEGroup* source = nullptr;
    const volatile unsigned char* copyChildren = nullptr;
    unsigned fieldwise = 0;
    volatile int stage = -1;
};

void UnwindMembers(void* payload);

void ReleaseMember(void* payload) {
    auto& lifetime = *static_cast<GroupLifetime*>(payload);
    if (lifetime.stage == 1) {
        lifetime.stage = 0;
        FEOwningList::DestroyElement(&lifetime.group->children);
    } else if (lifetime.stage == 0) {
        lifetime.stage = -1;
        lifetime.group->object.Destroy();
    }
}

void UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<GroupLifetime*>(payload);
    if (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindMembers, payload);
    }
}

void CopyGroup(void* payload) {
    auto& lifetime = *static_cast<GroupLifetime*>(payload);
    auto* const fields = static_cast<volatile FEGroup*>(lifetime.group);
    lifetime.group->object.CopyInitialize(lifetime.source, lifetime.fieldwise);
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x38);
    lifetime.stage = 0;
    fields->children.table = NFS_AT(rdata_008A2C14, 0x4);
    fields->children.head = nullptr;
    fields->children.tail = nullptr;
    fields->children.count = 0;
    const unsigned char copyChildren = *lifetime.copyChildren;
    lifetime.stage = 1;
    if (copyChildren != 0) {
        FEObject* child =
            static_cast<const volatile FEGroup*>(lifetime.source)->children.head;
        while (child != nullptr) {
            const unsigned table =
                static_cast<volatile FEObject*>(child)->table;
            auto* const cloneChild =
                *reinterpret_cast<CloneChild* const volatile*>(table + 4u);
            auto* const clone = static_cast<FEObject*>(
                cloneChild(child, static_cast<int>(lifetime.fieldwise)));
            FEObject* const tail = fields->children.tail;
            if (clone != nullptr) {
                AppendChild(&fields->children, clone, tail);
            }
            child = Next(child);
        }
    }
    lifetime.stage = -1;
}

void DestroyGroup(void* payload) {
    auto& lifetime = *static_cast<GroupLifetime*>(payload);
    auto* const fields = static_cast<volatile FEGroup*>(lifetime.group);
    lifetime.stage = 0;
    fields->children.table = NFS_AT(rdata_008A2C14, 0x4);
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&lifetime.group->children));
    lifetime.stage = -1;
    lifetime.group->object.Destroy();
}

struct CloneAllocation {
    FEGroup* source;
    const volatile unsigned* fieldwise;
    FEGroup* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedClone(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        CodeAt<Free>(0x00652b00u)(allocation.block);
    }
}

void CloneGroup(void* payload) {
    auto& allocation = *static_cast<CloneAllocation*>(payload);
    auto* const group = static_cast<FEGroup*>(
        ::nfs::memory::runtime::Allocate(sizeof(FEGroup)));
    allocation.block = group;
    allocation.armed = true;
    if (group != nullptr) {
        group->CopyInitialize(allocation.source, 1, *allocation.fieldwise);
    }
    allocation.armed = false;
}
}  // namespace

void FEGroup::Initialize() {
    object.Initialize();
    auto* const fields = static_cast<volatile FEGroup*>(this);
    fields->object.table = NFS_AT(rdata_008A2DEC, 0x38);
    fields->children.head = nullptr;
    fields->children.tail = nullptr;
    fields->children.count = 0;
    fields->children.table = NFS_AT(rdata_008A2C14, 0x4);
    fields->object.kind = 5;
}

void FEGroup::CopyInitialize(const FEGroup* source, unsigned char copyChildren,
                             unsigned fieldwise) {
    CopyInitializeBorrowed(source, &copyChildren, fieldwise);
}

void FEGroup::CopyInitializeBorrowed(const FEGroup* source,
    const volatile unsigned char* copyChildren, unsigned fieldwise) {
    GroupLifetime lifetime{this, source, copyChildren, fieldwise};
    platform::RunWithRuntimeCleanup(CopyGroup, UnwindMembers, &lifetime);
}

FEGroup* FEGroup::Clone(unsigned fieldwise) {
    return CloneBorrowed(&fieldwise);
}

FEGroup* FEGroup::CloneBorrowed(const volatile unsigned* fieldwise) {
    CloneAllocation allocation{this, fieldwise};
    platform::RunWithRuntimeCleanup(CloneGroup, ReleaseFailedClone, &allocation);
    return allocation.block;
}

void FEGroup::Destroy() {
    GroupLifetime lifetime{this};
    platform::RunWithRuntimeCleanup(DestroyGroup, UnwindMembers, &lifetime);
}

FEGroup* FEGroup::Delete(unsigned flags) {
    return DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEGroup* FEGroup::DeleteBorrowed(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        CodeAt<Free>(0x00652b00u)(this);
    }
    return this;
}

FEGroup* NFS_THISCALL FEGroup::InitializeStorage(FEGroup* object) {
    object->Initialize();
    return object;
}

void NFS_THISCALL FEGroup::DestroyStorage(FEGroup* object) {
    object->Destroy();
}

FEGroup* NFS_THISCALL FEGroup::DeleteStorage(FEGroup* object, unsigned flags) {
    return object->DeleteBorrowed(reinterpret_cast<const volatile unsigned char*>(&flags));
}

FEGroup* NFS_THISCALL FEGroup::CloneStorage(FEGroup* object, unsigned fieldwise) {
    return object->CloneBorrowed(&fieldwise);
}

FEGroup* NFS_THISCALL FEGroup::CopyInitializeStorage(FEGroup* object,
    const FEGroup* source, unsigned char copyChildren, unsigned fieldwise) {
    const unsigned volatile heldFieldwise =
        *static_cast<const volatile unsigned*>(&fieldwise);
    const FEGroup* const volatile heldSource =
        *static_cast<const FEGroup* const volatile*>(&source);
    object->CopyInitializeBorrowed(heldSource,
        reinterpret_cast<const volatile unsigned char*>(&copyChildren), heldFieldwise);
    return object;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bdd70, nfs::frontend::FEGroup::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005bdd70, nfs::frontend::FEGroup::InitializeStorage);
NFS_BIND_CODE(0x005c4120, nfs::frontend::FEGroup::CopyInitializeStorage);
NFS_DIAGNOSTIC_CODE(0x005c4120, nfs::frontend::FEGroup::CopyInitializeStorage);
NFS_BIND_CODE(0x005c49c0, nfs::frontend::FEGroup::CloneStorage);
NFS_DIAGNOSTIC_CODE(0x005c49c0, nfs::frontend::FEGroup::CloneStorage);
NFS_BIND_CODE(0x005c0750, nfs::frontend::FEGroup::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x005c0750, nfs::frontend::FEGroup::DestroyStorage);
NFS_BIND_CODE(0x005c0730, nfs::frontend::FEGroup::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x005c0730, nfs::frontend::FEGroup::DeleteStorage);
