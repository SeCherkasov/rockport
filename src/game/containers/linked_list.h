#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::memory { struct ObjPool; }

namespace nfs::containers {

// Erased link words also describe embedded hooks in existing game layouts.
// may_alias preserves accesses through those owners and their legacy views.
struct __attribute__((may_alias)) RingLinks {
    void* next;
    void* previous;

    using Compare = int(void*, void*);
    using Destructor = void NFS_THISCALL(void*);

    static RingLinks* NFS_THISCALL InitializeSentinel(RingLinks* sentinel);

    // Detach this hook and return it; no storage is released.
    RingLinks* Unlink();
    template <unsigned Identity>
    static RingLinks* NFS_STDCALL UnlinkStorage(void* storage)
        __attribute__((no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    void LinkAtHead(void* node);
    void LinkAtTail(void* node);
    void* InsertSorted(Compare* compare, void* node);
    void* AppendValue(unsigned value);
    RingLinks* ClearRuntimeNodes() __attribute__((force_align_arg_pointer));
    template <unsigned Identity>
    static RingLinks* NFS_THISCALL ClearRuntimeStorage(void* storage)
        __attribute__((no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    // Return the sentinel reached after unlinking and returning every node.
    RingLinks* ClearPooled();
    static void NFS_THISCALL ClearPooledStorage(void* storage);
    void ClearPooled(memory::ObjPool** pool);
    void ClearDeleting(unsigned hookOffset);
    void ClearDestroying(Destructor* destroy, unsigned nodeSize);
    void DrainPooled(Destructor* destroy, memory::ObjPool** pool);
};

struct RingValueNode {
    RingLinks links;
    unsigned value;
};

struct __attribute__((may_alias)) NodeValueArguments {
    void* next;
    void* previous;
    const void* value;
};
struct NodeListEntries;

struct __attribute__((may_alias)) NodeList {
    void* unknown_00;
    RingLinks* head;
    unsigned size;

    using SentinelFactory = void*();
    static void* CreateSentinel(unsigned nodeSize);
    static void* CreateRequiredSentinel(unsigned nodeSize);
    static void* CreateTaggedSentinel(unsigned nodeSize, const char* tag);
    static RingValueNode* CreateValueNode(void* next, void* previous, const void* value);
    // Native callers expose the actual three stack cells to allocation.
    static RingValueNode* NFS_STDCALL AllocateValueNodeFromCaller(
        RingLinks* next, RingLinks* previous, const void* value);
    // Opaque DWORD payloads: observed widths 1,2,3,4,5,7,9,11,15,16.
    static void* CreateWordNode(unsigned valueWords, void* next, void* previous,
                                const void* value);
    // Four opaque value words allocated with the native STL pool tag.
    static void* CreateTaggedValueNode(void* next, void* previous, const void* value);
    void* Initialize(unsigned nodeSize);
    void* InitializeRequired(unsigned nodeSize);
    void* InitializeTagged(unsigned nodeSize, const char* tag);
    void* InitializeFrom(SentinelFactory* create);
    void AddSize(unsigned count);
    // Checked native membership growth; returns the full new size.
    static unsigned NFS_THISCALL GrowMembershipSize(NodeList* self, unsigned count);

    template <class Provider>
    void InsertBefore(RingLinks* where, const void* value) {
        auto* const node = Provider::Buynode(
            this, where, static_cast<RingLinks*>(where->previous), value);
        Provider::Incsize(this, 1);
        where->previous = node;
        static_cast<RingLinks*>(node->previous)->next = node;
    }

    template <class Provider>
    void PushBack(const void* value) {
        RingLinks* const sentinel = head;
        auto* const node = Provider::Buynode(
            this, sentinel, static_cast<RingLinks*>(sentinel->previous), value);
        Provider::Incsize(this, 1);
        sentinel->previous = node;
        static_cast<RingLinks*>(node->previous)->next = node;
    }

    void** Erase(void** result, RingLinks* node, unsigned nodeSize, bool tagged);
    // These two reset operations deliberately differ in their sentinel reads.
    void ClearDetached(unsigned nodeSize);
    // Fixed DWORD-value nodes used by the scheduler worker ring.
    void ClearValueNodes();
    // Fixed native sixteen-byte fast-memory bucket; no allocator callbacks.
    RingLinks* ClearFast16Nodes();
    RingLinks* DestroyFast16Storage();
    void DestroyValueStorage();
    void DrainCaptured(unsigned nodeSize);
    void DestroyCapturedStorage();
    void DestroyDetachedStorage(unsigned nodeSize);

private:
    friend struct NodeListEntries;
    void ReleaseSentinelStorage(unsigned nodeSize);
    static void* CreateWordNodeArguments(
        unsigned valueWords, const volatile NodeValueArguments& arguments);
    static void* CreateTaggedValueNodeArguments(
        const volatile NodeValueArguments& arguments);
};

static_assert(sizeof(NodeValueArguments) == 12);
static_assert(offsetof(NodeValueArguments, previous) == 4);
static_assert(offsetof(NodeValueArguments, value) == 8);
static_assert(sizeof(RingLinks) == 8);
static_assert(offsetof(RingLinks, previous) == 4);
static_assert(offsetof(RingValueNode, value) == 8);
static_assert(sizeof(RingValueNode) == 12);
static_assert(offsetof(NodeList, head) == 4);
static_assert(offsetof(NodeList, size) == 8);
static_assert(sizeof(NodeList) == 12);

}  // namespace nfs::containers

namespace nfs::stl {
containers::RingLinks* NFS_THISCALL ClearPooledRingFromOwner(void* owner);
}
