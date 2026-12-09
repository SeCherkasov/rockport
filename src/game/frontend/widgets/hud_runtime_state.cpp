#include "core/hook.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/message/queues/actionqueue.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* p, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(p)) + offset);
}
using OwnerPort = int NFS_THISCALL(void*);
int ReadOwnerPort(void* owner) {
    void* const table = At<Pointer>(owner, 0);
    return reinterpret_cast<OwnerPort*>(At<Word>(table, 0x34))(owner);
}
}
void FEngHud::JoyDisable() {
    ReadOwnerPort(static_cast<volatile FEngHud*>(this)->owner);
    auto* const queue = reinterpret_cast<message::ActionQueue*>(reinterpret_cast<unsigned char*>(this) + 0x30);
    if (!queue->IsEnabled()) return;
    queue->SetEnabled(0);
    queue->Reset();
}
void FEngHud::JoyEnable() {
    const int port = ReadOwnerPort(static_cast<volatile FEngHud*>(this)->owner);
    auto* const queue = reinterpret_cast<message::ActionQueue*>(reinterpret_cast<unsigned char*>(this) + 0x30);
    if (queue->IsEnabled()) return;
    queue->SetPort(port);
    queue->SetEnabled(1);
    queue->Reset();
}
unsigned FEngHud::IsVisible() const {
    const unsigned low = static_cast<const volatile FEngHud*>(this)->featureLow;
    const unsigned high = static_cast<const volatile FEngHud*>(this)->featureHigh;
    return (low | high) != 0 ? 1u : 0u;
}
void NFS_THISCALL FEngHud::JoyDisableStorage(FEngHud* self) { self->JoyDisable(); }
void NFS_THISCALL FEngHud::JoyEnableStorage(FEngHud* self) { self->JoyEnable(); }
unsigned __attribute__((noipa, force_align_arg_pointer))
FEngHud::VisibleBody(FEngHud* self) { return self->IsVisible(); }
// The native predicate changes only EAX; retain ECX and EDX across C++.
unsigned NFS_THISCALL __attribute__((naked, noipa)) FEngHud::IsVisibleStorage(FEngHud*) {
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 2, -8\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&FEngHud::VisibleBody) : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00569610, nfs::frontend::FEngHud::JoyDisableStorage);
NFS_DIAGNOSTIC_CODE(0x00569610, nfs::frontend::FEngHud::JoyDisableStorage);
NFS_BIND_CODE(0x00569640, nfs::frontend::FEngHud::JoyEnableStorage);
NFS_DIAGNOSTIC_CODE(0x00569640, nfs::frontend::FEngHud::JoyEnableStorage);
NFS_BIND_CODE(0x005a0c20, nfs::frontend::FEngHud::IsVisibleStorage);
NFS_DIAGNOSTIC_CODE(0x005a0c20, nfs::frontend::FEngHud::IsVisibleStorage);
