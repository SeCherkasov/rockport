#include "core/opaque.h"
#include "game/file/archives/chunk_registration.h"
#include "game/render/original_data/objects.h"
#include "game/render/resources/render_resource_lists.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "core/hook.h"
#include "game/runtime/exit_registry.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::render {
namespace {
#define RENDER_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define RENDER_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"

// Carry only the accepted release entry's physical EAX. One outgoing word;
// the inner destructor's full reply is the native release-entry EAX seed.
__attribute__((naked, noipa)) unsigned ReleaseReply(void*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16, %%esp\n\tsubl $12, %%esp\n\t"
        "movl 12(%%ebp), %%eax\n\tpushl 8(%%ebp)\n\t"
        "call %P[release]\n\tmovl %%ebp, %%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4, 4\n\t.cfi_restore 5\n\tret"
        : : [release] "i"(&memory::runtime::ReleaseUnspecified) : "memory");
}
}  // namespace


void RenderListNode::Detach() {
    RenderListNode* const following = next;
    RenderListNode* const preceding = previous;
    preceding->next = following;
    following->previous = preceding;
}

RenderEffectList* RenderEffectList::Clear() {
    RenderListNode* node = head.next;
    while (node != &head) {
        node->Detach();
        memory::PoolFree(node, 0x30u, nullptr);
        // Re-read the sentinel after freeing; the allocator may modify it.
        node = head.next;
    }
    return this;
}

RenderEffectList* RenderEffectResource::Clear() { return effects.Clear(); }

RenderListNode* RenderResource::Clear() {
    RenderListNode* node = head.next;
    while (node != &head) {
        node->Detach();
        memory::runtime::Release(node);
        node = head.next;
    }
    return &head;
}

RenderResource* RenderResource::Delete(const volatile unsigned char* flags) {
    RenderResource* volatile held = this;
    held->Clear();
    if ((*flags & 1u) != 0) memory::runtime::Release(held);
    return held;
}

template<class Resource>
unsigned RenderResourceList<Resource>::Clear(unsigned incomingEax) {
    unsigned reply = incomingEax;
    RenderListNode* node = head.next;
    while (node != &head) {
        // Owner-list entries read previous before next in the native loop.
        RenderListNode* const preceding = node->previous;
        RenderListNode* const following = node->next;
        preceding->next = following;
        following->previous = preceding;
        const unsigned seed = reinterpret_cast<unsigned>(
            reinterpret_cast<Resource*>(node)->Clear());
        reply = ReleaseReply(node, seed);
        node = head.next;
    }
    return reply;
}

namespace {

RenderEffectResource& SharedEffectResources() {
    return *OpaqueAt<RenderEffectResource>(NFS_AT(bss_0091C100));
}

RenderResourceList<RenderEffectResource>& StaticEffectResources() {
    return *OpaqueAt<RenderResourceList<RenderEffectResource>>(NFS_AT(bss_0091757C));
}

RenderResourceList<RenderResource>& StaticRenderResources() {
    return *Opaque(&file::StreamingRequestRing::Resources());
}

void ResetRenderList(RenderListNode& head) {
    head.next = &head;
    head.previous = &head;
}

RenderEffectResource* NFS_THISCALL ResetSharedEffectResource(RenderEffectResource* resource) {
    ResetRenderList(resource->effects.head);
    return resource;
}

void ReleaseSharedEffectResources() { SharedEffectResources().Clear(); }
void ReleaseStaticEffectResources() { StaticEffectResources().Clear(0); }
void ReleaseStaticRenderResources() { StaticRenderResources().Clear(0); }

int InitializeSharedEffectResources() {
    ResetSharedEffectResource(&SharedEffectResources());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSharedEffectResources);
}

int InitializeStaticEffectResources() {
    ResetRenderList(StaticEffectResources().head);
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseStaticEffectResources);
}

int InitializeStaticRenderResources() {
    ResetRenderList(StaticRenderResources().head);
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseStaticRenderResources);
}

}  // namespace

void* NFS_THISCALL RenderEffectList::ClearEntry(void* self) {
    return static_cast<RenderEffectList*>(self)->Clear();
}
void* NFS_THISCALL RenderResource::ClearEntry(void* self) {
    return static_cast<RenderResource*>(self)->Clear();
}
namespace {
__attribute__((force_align_arg_pointer, noipa)) unsigned ClearEffectArguments(
        void* self, unsigned incomingEax) {
    return static_cast<RenderResourceList<RenderEffectResource>*>(self)->Clear(incomingEax);
}
__attribute__((force_align_arg_pointer, noipa)) unsigned ClearResourceArguments(
        void* self, unsigned incomingEax) {
    return static_cast<RenderResourceList<RenderResource>*>(self)->Clear(incomingEax);
}
__attribute__((force_align_arg_pointer, noipa)) RenderResource* DeleteArguments(
        RenderResource* self, const volatile unsigned char* flags) {
    return self->Delete(flags);
}
}  // namespace

// Native 509280/5096A0 retain incoming EAX on the empty path. Capture it
// before entering C++ and preserve the thiscall zero-word caller packet.
__attribute__((naked, noipa)) unsigned NFS_THISCALL ClearEffectResources(void*) {
    asm volatile(RENDER_PUSH("%%eax") RENDER_PUSH("%%ecx")
        "call %P[entry]\n\t" RENDER_ADD("8") "ret"
        : : [entry] "i"(&ClearEffectArguments) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL ClearRenderResources(void*) {
    asm volatile(RENDER_PUSH("%%eax") RENDER_PUSH("%%ecx")
        "call %P[entry]\n\t" RENDER_ADD("8") "ret"
        : : [entry] "i"(&ClearResourceArguments) : "memory");
}

// Borrow the original S+4 cell, so Clear may change the flag before its
// low byte is tested. The physical boundary still removes exactly one word.
void* NFS_THISCALL RenderResource::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" RENDER_PUSH("%%eax") RENDER_PUSH("%%ecx")
        "call %P[entry]\n\t" RENDER_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}

#undef RENDER_PUSH
#undef RENDER_ADD

}  // namespace nfs::render

NFS_BIND_CODE(0x00506300, nfs::render::RenderEffectList::ClearEntry);
NFS_DIAGNOSTIC_CODE(0x00506300, nfs::render::RenderEffectList::ClearEntry);
NFS_BIND_CODE(0x005083c0, nfs::render::RenderResource::ClearEntry);
NFS_DIAGNOSTIC_CODE(0x005083c0, nfs::render::RenderResource::ClearEntry);
NFS_BIND_CODE(0x005093a0, nfs::render::RenderResource::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005093a0, nfs::render::RenderResource::DeleteEntry);
NFS_BIND_CODE(0x00509280, nfs::render::ClearEffectResources);
NFS_DIAGNOSTIC_CODE(0x00509280, nfs::render::ClearEffectResources);
NFS_BIND_CODE(0x005096a0, nfs::render::ClearRenderResources);
NFS_DIAGNOSTIC_CODE(0x005096a0, nfs::render::ClearRenderResources);

namespace nfs::render {

RenderEffectList* NFS_THISCALL ClearEffectResourceStorage(RenderEffectResource* resource) {
    return resource->Clear();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00507760, nfs::render::ClearEffectResourceStorage);
NFS_DIAGNOSTIC_CODE(0x00507760, nfs::render::ClearEffectResourceStorage);

NFS_BIND_CODE(0x00507750, nfs::render::ResetSharedEffectResource);
NFS_DIAGNOSTIC_CODE(0x00507750, nfs::render::ResetSharedEffectResource);
NFS_BIND_CODE(0x008860d0, nfs::render::InitializeSharedEffectResources);
NFS_DIAGNOSTIC_CODE(0x008860d0, nfs::render::InitializeSharedEffectResources);
NFS_BIND_CODE(0x008860f0, nfs::render::InitializeStaticEffectResources);
NFS_DIAGNOSTIC_CODE(0x008860f0, nfs::render::InitializeStaticEffectResources);
NFS_BIND_CODE(0x008861c0, nfs::render::InitializeStaticRenderResources);
NFS_DIAGNOSTIC_CODE(0x008861c0, nfs::render::InitializeStaticRenderResources);
