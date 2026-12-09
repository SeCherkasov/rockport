#include "game/frontend/screens/uieatraxscreen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
struct EATraxScreenCreation {
    void* const volatile& setup;
    UIEATraxScreen* volatile storage = nullptr;
    UIEATraxScreen* result = nullptr;
    volatile bool armed = false;

    static void Construct(void* payload) {
        auto& c = *static_cast<EATraxScreenCreation*>(payload);
        auto* const storage = static_cast<UIEATraxScreen*>(
            ::nfs::memory::runtime::Allocate(0x10c));
        c.storage = storage;
        c.armed = true; // Native571B88 credits even a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Late original public factory S4.
            c.result = UIEATraxScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<EATraxScreenCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            // Native action871CA0 uses the accepted block-only CRT release.
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

UIEATraxScreen* UIEATraxScreen::CreateBorrowed(void* const volatile& setup) {
    EATraxScreenCreation c{setup};
    platform::RunWithRuntimeCleanup(EATraxScreenCreation::Construct,
                                    EATraxScreenCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native571B60..571BBD,94bytes; cdecl1/bareRET/full constructor reply or null.
UIEATraxScreen* UIEATraxScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

// The accepted whole constructor and its base/slider credits remain in Initialize.
UIEATraxScreen* NFS_THISCALL UIEATraxScreen::Construct(UIEATraxScreen* self, void* setup) {
    return self->Initialize(setup);
}

// The accepted whole destructor retains its snapshot release and base credit.
void NFS_THISCALL UIEATraxScreen::DestroyEntry(UIEATraxScreen* self) {
    self->Destroy();
}

UIEATraxScreen* UIEATraxScreen::DeleteFromFlags(
    UIEATraxScreen* self, const volatile unsigned char& flags) {
    DestroyEntry(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native5464F0..54650D,30bytes; held self, late original S4 BYTE, RET4.
UIEATraxScreen* NFS_THISCALL UIEATraxScreen::Delete(UIEATraxScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00571b60, nfs::frontend::UIEATraxScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00571b60, nfs::frontend::UIEATraxScreen::Create);
NFS_BIND_CODE(0x0055a370, nfs::frontend::UIEATraxScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0055a370, nfs::frontend::UIEATraxScreen::Construct);
NFS_BIND_CODE(0x0052c560, nfs::frontend::UIEATraxScreen::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0052c560, nfs::frontend::UIEATraxScreen::DestroyEntry);
NFS_BIND_CODE(0x005464f0, nfs::frontend::UIEATraxScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005464f0, nfs::frontend::UIEATraxScreen::Delete);
