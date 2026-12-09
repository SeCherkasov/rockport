#include "game/world/legacy/visiblesectionmanager.h"
#include "core/original_data/shared/scene_visibility_override.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str { int CompareNoCase(const char*, const char*); }
namespace nfs::memory::runtime { unsigned ReleaseUnspecified(void*); }
namespace nfs::world {
void* NFS_THISCALL InitNamed_726700(void*, const char*);
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Allocator = void*(unsigned);
struct __attribute__((may_alias)) OverlayNode {
    OverlayNode* volatile next;
    OverlayNode* volatile previous;
    char name[1]; // String start only, not a declared scan bound.
};
static_assert(offsetof(OverlayNode, name) == 8);
unsigned Read(const void* base) { return *static_cast<const volatile Word*>(base); }
void Store(void* cell, unsigned value) { *static_cast<volatile Word*>(cell) = value; }
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
struct Selection {
    VisibleSectionManager* manager;
    volatile unsigned* arguments;
    volatile int credit;
};

// The allocation-size word is pending before selected-overlay publication.
__attribute__((naked, noipa)) void* AllocateSelection(VisibleSectionManager*, OverlayNode*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "movl 8(%%ebp),%%edx\n\tmovl 12(%%ebp),%%eax\n\tpushl $0x6034\n\tmovl %%eax,0x58(%%edx)\n\t"
        "call %P[allocate]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [allocate] "i"(static_cast<Allocator*>(&memory::runtime::Allocate)));
}

// Native action8806F0 reads actual originalS4 only on failure, then supplies
// the accepted free boundary's debug-file/zero values alongside that block.
__attribute__((naked, noipa)) void ReleaseFailedSelection(const volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\t"
        "movl 8(%%ebp),%%eax\n\tmovl (%%eax),%%eax\n\tpushl $0\n\tpushl %[file]\n\tpushl %%eax\n\t"
        "call %P[release]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [file] "i"(NFS_AT_INT(rdata_008B2B40)), [release] "i"(&memory::runtime::ReleaseUnspecified));
}

// Both Apply words precede disarm; the undo field is published afterwards.
__attribute__((naked, noipa)) void PublishSelection(VisibleSectionManager*, OverlayNode*,
                                                  void*, volatile int*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $8,%%esp\n\t"
        "movl 8(%%ebp),%%edx\n\tmovl 16(%%ebp),%%eax\n\tpushl %%eax\n\tpushl 12(%%ebp)\n\t"
        "movl 20(%%ebp),%%ecx\n\tmovl $-1,(%%ecx)\n\tmovl %%eax,0x5c(%%edx)\n\tmovl %%edx,%%ecx\n\t"
        "call %P[apply]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [apply] "i"(&ApplyVisibleSectionChanges));
}
void ReleaseSelection(void* payload) {
    auto& work = *static_cast<Selection*>(payload);
    if (work.credit >= 0) {
        work.credit = -1;
        ReleaseFailedSelection(work.arguments);
    }
}
void RunSelection(void* payload) {
    auto& work = *static_cast<Selection*>(payload);
    auto* const manager = work.manager;
    auto* const head = reinterpret_cast<OverlayNode*>(&manager->field_48);
    auto* entry = static_cast<OverlayNode*>(Pointer(Read(&manager->field_48)));
    if (entry == head) return;
    const char* const name = static_cast<const char*>(Pointer(work.arguments[0]));
    for (;;) {
        if (str::CompareNoCase(entry->name, name) == 0) break;
        entry = entry->next;
        if (entry == head) return;
    }
    void* const current = Pointer(Read(&manager->field_58));
    if (entry == current) return;
    auto& counter = ::nfs::SceneVisibilityOverrideCountVolatile();
    if (current != nullptr) {
        asm volatile("decl %0" : "+m"(counter) : : "cc", "memory");
        void* const previousUndo = Pointer(Read(&manager->field_5c));
        ApplyVisibleSectionChanges(manager, previousUndo, nullptr);
        void* const freshUndo = Pointer(Read(&manager->field_5c));
        if (freshUndo != nullptr) memory::runtime::Release(freshUndo);
        Store(&manager->field_58, 0);
    }
    asm volatile("incl %0" : "+m"(counter) : : "cc", "memory");
    void* const allocation = AllocateSelection(manager, entry);
    work.arguments[0] = reinterpret_cast<unsigned>(allocation);
    work.credit = 0;
    void* undo = nullptr;
    if (allocation != nullptr)
        undo = InitNamed_726700(allocation, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B2B58)));
    PublishSelection(manager, entry, undo, &work.credit);
    RefreshWorldTrackLoading();
}
void SelectIncoming(VisibleSectionManager*, volatile unsigned*)
    __attribute__((noipa, force_align_arg_pointer));
void SelectIncoming(VisibleSectionManager* manager, volatile unsigned* arguments) {
    Selection work{manager, arguments, -1};
    platform::RunWithRuntimeCleanup(RunSelection, ReleaseSelection, &work);
}
}

void VisibleSectionManager::SelectOverlay(const char* name) {
    volatile unsigned argument = reinterpret_cast<unsigned>(name);
    SelectIncoming(this, &argument);
}
void NFS_THISCALL VisibleSectionManager::SelectOverlayEntry(VisibleSectionManager*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tleal 8(%%ebp),%%eax\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
        : : [body] "i"(&SelectIncoming) : "memory", "cc");
}
}
NFS_BIND_CODE(0x00731d80, nfs::world::VisibleSectionManager::SelectOverlayEntry);
NFS_DIAGNOSTIC_CODE(0x00731d80, nfs::world::VisibleSectionManager::SelectOverlayEntry);
