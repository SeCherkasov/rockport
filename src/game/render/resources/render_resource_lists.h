#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::render {

struct __attribute__((may_alias)) RenderListNode {
    RenderListNode* volatile next;
    RenderListNode* volatile previous;
    void Detach();
};
static_assert(sizeof(RenderListNode) == 8);

// Circular nodes allocated in 0x30-byte blocks from the fixed small-block pool.
struct __attribute__((may_alias)) RenderEffectList {
    RenderListNode head;
    RenderEffectList* Clear();
    static void* __attribute__((force_align_arg_pointer, noipa)) NFS_THISCALL ClearEntry(void* self);
};
static_assert(sizeof(RenderEffectList) == 8);

// The resource layout used by the effect-owner registry and its delete entry.
struct __attribute__((may_alias)) RenderEffectResource {
    unsigned char unk_00[0x58];
    RenderEffectList effects;
    RenderEffectList* Clear();
};
static_assert(offsetof(RenderEffectResource, effects) == 0x58);

// The ordinary allocator owns this resource's circular list at +0x2c.
struct __attribute__((may_alias)) RenderResource {
    unsigned char unk_00[0x2c];
    RenderListNode head;
    RenderListNode* Clear();
    RenderResource* Delete(const volatile unsigned char* flags);
    static void* __attribute__((force_align_arg_pointer, noipa)) NFS_THISCALL ClearEntry(void* self);
    static void* __attribute__((naked, noipa)) NFS_THISCALL DeleteEntry(void* self, unsigned flags);
};
static_assert(offsetof(RenderResource, head) == 0x2c);

template<class Resource>
struct __attribute__((may_alias)) RenderResourceList {
    RenderListNode head;
    unsigned Clear(unsigned incomingEax);
};

}  // namespace nfs::render
