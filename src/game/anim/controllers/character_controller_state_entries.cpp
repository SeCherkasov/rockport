#include "game/anim/controllers/character_controller.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct ControllerStateEntries {
    static void Reset(CAnimCtrl* self) { self->Reset(); }
    static unsigned Range(CAnimCtrl* self, const volatile unsigned* words, unsigned* second) {
        return self->SetLoopRangeArguments(words, *second);
    }
    static unsigned Step(CAnimCtrl* self) { return self->StepStatus(); }
    static long double Cursor(const CAnimCtrl* self) { return self->GetFrameCursor(); }
    static void SetCursor(CAnimCtrl* self, const volatile float* frames) {
        self->SetFrameCursorArgument(*frames);
    }
    static long double Length(const CAnimCtrl* self) { return self->GetFrameLength(); }
};

__attribute__((naked)) void NFS_THISCALL Reset_445c80(void*) {
    asm volatile("push %%ecx; push %%edx; push %%ecx; call %P0; add $4,%%esp; "
                 "pop %%edx; pop %%ecx; xor %%eax,%%eax; ret"
                 :: "i"(&ControllerStateEntries::Reset));
}
__attribute__((naked)) void NFS_THISCALL CAnimCtrl_SetLoopRange(void*, int, int) {
    asm volatile("push %%ecx; sub $4,%%esp; lea 12(%%esp),%%eax; mov %%esp,%%edx; "
                 "push %%edx; push %%eax; push %%ecx; call %P0; add $12,%%esp; "
                 "pop %%edx; pop %%ecx; ret $8"
                 :: "i"(&ControllerStateEntries::Range));
}
__attribute__((naked)) void NFS_THISCALL StepAndReset_445db0(void*) {
    // Native FNSTSW changes AX only; retain the incoming upper EAX word.
    asm volatile("push %%ecx; push %%edx; push %%eax; push %%ecx; call %P0; "
                 "add $4,%%esp; mov %%ax,(%%esp); pop %%eax; pop %%edx; pop %%ecx; ret"
                 :: "i"(&ControllerStateEntries::Step));
}
__attribute__((naked)) long double NFS_THISCALL Get_445ef0(void*) {
    asm volatile("push %%eax; push %%ecx; push %%edx; push %%ecx; call %P0; "
                 "add $4,%%esp; pop %%edx; pop %%ecx; pop %%eax; ret"
                 :: "i"(&ControllerStateEntries::Cursor));
}
__attribute__((naked)) void NFS_THISCALL Store_445f00(void*, float) {
    asm volatile("push %%eax; push %%ecx; push %%edx; lea 16(%%esp),%%eax; "
                 "push %%eax; push %%ecx; call %P0; add $8,%%esp; "
                 "pop %%edx; pop %%ecx; pop %%eax; ret $4"
                 :: "i"(&ControllerStateEntries::SetCursor));
}
__attribute__((naked)) long double NFS_THISCALL Get_445f20(void*) {
    asm volatile("push %%eax; push %%ecx; push %%edx; push %%ecx; call %P0; "
                 "add $4,%%esp; pop %%edx; pop %%ecx; pop %%eax; ret"
                 :: "i"(&ControllerStateEntries::Length));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00445c80, nfs::anim::Reset_445c80);
NFS_DIAGNOSTIC_CODE(0x00445c80, nfs::anim::Reset_445c80);
NFS_BIND_CODE(0x00445cd0, nfs::anim::CAnimCtrl_SetLoopRange);
NFS_DIAGNOSTIC_CODE(0x00445cd0, nfs::anim::CAnimCtrl_SetLoopRange);
NFS_BIND_CODE(0x00445db0, nfs::anim::StepAndReset_445db0);
NFS_DIAGNOSTIC_CODE(0x00445db0, nfs::anim::StepAndReset_445db0);
NFS_BIND_CODE(0x00445ef0, nfs::anim::Get_445ef0);
NFS_DIAGNOSTIC_CODE(0x00445ef0, nfs::anim::Get_445ef0);
NFS_BIND_CODE(0x00445f00, nfs::anim::Store_445f00);
NFS_DIAGNOSTIC_CODE(0x00445f00, nfs::anim::Store_445f00);
NFS_BIND_CODE(0x00445f20, nfs::anim::Get_445f20);
NFS_DIAGNOSTIC_CODE(0x00445f20, nfs::anim::Get_445f20);
