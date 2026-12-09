#pragma once

#include "game/frontend/widgets/feobject.h"
#include "core/original.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FEGroup {
    struct ChildList {
        unsigned table;
        unsigned count;
        FEObject* head;
        FEObject* tail;
    };

    FEObject object;
    ChildList children;

    // Intrusive append returns the supplied child, including null.
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEObject* AppendChild(FEObject* child);
    // Depth-first search compares each child before descending into groups.
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEObject* FindDescendant(unsigned key);
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    FEObject* FindDescendantNamed(const char* name);

    // Native ingress keeps the original homes and physical register replies.
    static FEObject* NFS_THISCALL __attribute__((naked, noipa))
        AppendChildStorage(FEGroup* self, FEObject* child);
    static FEObject* NFS_THISCALL __attribute__((naked, noipa))
        FindDescendantStorage(FEGroup* self, unsigned key);
    static FEObject* NFS_THISCALL __attribute__((naked, noipa))
        FindDescendantNamedStorage(FEGroup* self, const char* name);

    void Initialize();
    void CopyInitialize(const FEGroup* source, unsigned char copyChildren,
                        unsigned fieldwise);
    FEGroup* Clone(unsigned fieldwise);
    __attribute__((noipa)) void Destroy();
    FEGroup* Delete(unsigned flags);
    static FEGroup* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEGroup* object);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEGroup* object);
    static FEGroup* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(FEGroup* object, unsigned flags);
    static FEGroup* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CloneStorage(FEGroup* object, unsigned fieldwise);
    static FEGroup* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CopyInitializeStorage(FEGroup* object, const FEGroup* source,
                              unsigned char copyChildren, unsigned fieldwise);

private:
    unsigned long long AppendChildWithReplies(FEObject* child, unsigned incomingNext);
    unsigned long long FindDescendantWithReplies(FEObject* first,
        const volatile unsigned* key, volatile unsigned* outgoingKey);
    static unsigned long long __attribute__((noipa, force_align_arg_pointer))
        AppendChildBody(FEGroup* self, FEObject* child, unsigned incomingNext);
    static unsigned long long __attribute__((noipa, force_align_arg_pointer))
        FindDescendantBody(FEGroup* self, FEObject* first,
            const volatile unsigned* key, volatile unsigned* outgoingKey);
    static unsigned long long __attribute__((naked, noipa))
        FindDescendantReply(FEGroup* self, unsigned key);
    __attribute__((noipa)) void CopyInitializeBorrowed(const FEGroup* source,
        const volatile unsigned char* copyChildren, unsigned fieldwise);
    __attribute__((noipa)) FEGroup* CloneBorrowed(const volatile unsigned* fieldwise);
    __attribute__((noipa)) FEGroup* DeleteBorrowed(const volatile unsigned char* flags);
};
static_assert(sizeof(FEGroup::ChildList) == 0x10);
static_assert(sizeof(FEGroup) == 0x6c);
static_assert(offsetof(FEGroup, object) == 0);
static_assert(offsetof(FEGroup, children) == 0x5c);
static_assert(offsetof(FEGroup::ChildList, count) == 0x4);
static_assert(offsetof(FEGroup::ChildList, head) == 0x8);
static_assert(offsetof(FEGroup::ChildList, tail) == 0xc);

}  // namespace nfs::frontend
