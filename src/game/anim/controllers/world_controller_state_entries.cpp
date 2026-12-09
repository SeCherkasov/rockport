#include "game/anim/controllers/world_controller.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct WorldControllerStateEntries {
    static void Reset(CWorldAnimCtrl* self) { self->Reset(); }
    static unsigned Range(CWorldAnimCtrl* self, const volatile unsigned* words, unsigned* second) {
        return self->SetLoopRangeArguments(words, *second);
    }
    static long double Start(const CWorldAnimCtrl* self) { return self->GetLoopStartTime(); }
    static long double End(const CWorldAnimCtrl* self) { return self->GetLoopEndTime(); }
    static unsigned Step(CWorldAnimCtrl* self) { return self->StepStatus(); }
    static unsigned HoldEnd(CWorldAnimCtrl* self) { return self->HoldAtEndResult(); }
    static unsigned HoldStart(CWorldAnimCtrl* self) { self->HoldAtStart(); return 0; }
    static unsigned FirstBlend(const CWorldAnimCtrl* self) { return self->FirstBlendResult(); }
    static unsigned SecondBlend(const CWorldAnimCtrl* self) { return self->SecondBlendResult(); }
    static long double Cursor(const CWorldAnimCtrl* self) { return self->GetFrameCursor(); }
    static void SetCursor(CWorldAnimCtrl* self, const volatile float* frames) {
        self->SetFrameCursorArgument(*frames);
    }
    static long double Length(const CWorldAnimCtrl* self) { return self->GetFrameLength(); }
};

__attribute__((naked)) void NFS_THISCALL Reset_447d60(void*) {
    asm volatile("push %%ecx; push %%ecx; call %P0; add $4,%%esp; pop %%ecx; "
                 "mov $0x3f800000,%%edx; xor %%eax,%%eax; ret"
                 :: "i"(&WorldControllerStateEntries::Reset));
}
__attribute__((naked)) void NFS_THISCALL StorePair_447e10(void*, unsigned, unsigned) {
    asm volatile("push %%ecx; sub $4,%%esp; lea 12(%%esp),%%eax; mov %%esp,%%edx; "
                 "push %%edx; push %%eax; push %%ecx; call %P0; add $12,%%esp; "
                 "pop %%edx; pop %%ecx; ret $8"
                 :: "i"(&WorldControllerStateEntries::Range));
}

template<unsigned Offset>
__attribute__((naked)) long double NFS_THISCALL ScaledField(void*) {
    static_assert(Offset == 0x38 || Offset == 0x3c);
    if constexpr (Offset == 0x38) {
        asm volatile("push %%eax; push %%ecx; push %%edx; push %%ecx; call %P0; "
                     "add $4,%%esp; pop %%edx; pop %%ecx; pop %%eax; ret"
                     :: "i"(&WorldControllerStateEntries::Start));
    } else {
        asm volatile("push %%eax; push %%ecx; push %%edx; push %%ecx; call %P0; "
                     "add $4,%%esp; pop %%edx; pop %%ecx; pop %%eax; ret"
                     :: "i"(&WorldControllerStateEntries::End));
    }
}
__attribute__((naked)) void NFS_THISCALL StepAndReset_447f20(void*) {
    asm volatile("push %%ecx; push %%edx; push %%eax; push %%ecx; call %P0; "
                 "add $4,%%esp; mov %%ax,(%%esp); pop %%eax; pop %%edx; pop %%ecx; ret"
                 :: "i"(&WorldControllerStateEntries::Step));
}
__attribute__((naked)) void NFS_THISCALL Set_448060(void*) {
    asm volatile("push %%ecx; push %%edx; push %%ecx; call %P0; add $4,%%esp; "
                 "pop %%edx; pop %%ecx; ret" :: "i"(&WorldControllerStateEntries::HoldEnd));
}
__attribute__((naked)) void NFS_THISCALL Set_448080(void*) {
    asm volatile("push %%ecx; push %%edx; push %%ecx; call %P0; add $4,%%esp; "
                 "pop %%edx; pop %%ecx; ret" :: "i"(&WorldControllerStateEntries::HoldStart));
}
template<unsigned FlagBit, unsigned RateOffset, unsigned ValueOffset>
__attribute__((naked)) bool NFS_THISCALL CheckThreshold(void*) {
    static_assert((FlagBit == 0x80 && RateOffset == 0x14 && ValueOffset == 0x68) ||
                  (FlagBit == 0x100 && RateOffset == 0x18 && ValueOffset == 0x6c));
    if constexpr (FlagBit == 0x80) {
        asm volatile("push %%ecx; push %%edx; push %%ecx; call %P0; add $4,%%esp; "
                     "pop %%edx; pop %%ecx; ret" :: "i"(&WorldControllerStateEntries::FirstBlend));
    } else {
        asm volatile("push %%ecx; push %%edx; push %%ecx; call %P0; add $4,%%esp; "
                     "pop %%edx; pop %%ecx; ret" :: "i"(&WorldControllerStateEntries::SecondBlend));
    }
}
template<unsigned Offset>
__attribute__((naked)) long double NFS_THISCALL ScaledRatio(void*) {
    static_assert(Offset == 0x64 || Offset == 0x60);
    if constexpr (Offset == 0x64) {
        asm volatile("push %%eax; push %%ecx; push %%edx; push %%ecx; call %P0; "
                     "add $4,%%esp; pop %%edx; pop %%ecx; pop %%eax; ret"
                     :: "i"(&WorldControllerStateEntries::Cursor));
    } else {
        asm volatile("push %%eax; push %%ecx; push %%edx; push %%ecx; call %P0; "
                     "add $4,%%esp; pop %%edx; pop %%ecx; pop %%eax; ret"
                     :: "i"(&WorldControllerStateEntries::Length));
    }
}
__attribute__((naked)) void NFS_THISCALL Store_448160(void*, float) {
    asm volatile("push %%eax; push %%ecx; push %%edx; lea 16(%%esp),%%eax; "
                 "push %%eax; push %%ecx; call %P0; add $8,%%esp; "
                 "pop %%edx; pop %%ecx; pop %%eax; ret $4"
                 :: "i"(&WorldControllerStateEntries::SetCursor));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00447d60, nfs::anim::Reset_447d60);
NFS_DIAGNOSTIC_CODE(0x00447d60, nfs::anim::Reset_447d60);
NFS_BIND_CODE(0x00447e10, nfs::anim::StorePair_447e10);
NFS_DIAGNOSTIC_CODE(0x00447e10, nfs::anim::StorePair_447e10);
NFS_BIND_CODE(0x00447e30, nfs::anim::ScaledField<0x38>);
NFS_DIAGNOSTIC_CODE(0x00447e30, nfs::anim::ScaledField<0x38>);
NFS_BIND_CODE(0x00447e40, nfs::anim::ScaledField<0x3c>);
NFS_DIAGNOSTIC_CODE(0x00447e40, nfs::anim::ScaledField<0x3c>);
NFS_BIND_CODE(0x00447f20, nfs::anim::StepAndReset_447f20);
NFS_DIAGNOSTIC_CODE(0x00447f20, nfs::anim::StepAndReset_447f20);
NFS_BIND_CODE(0x00448060, nfs::anim::Set_448060);
NFS_DIAGNOSTIC_CODE(0x00448060, nfs::anim::Set_448060);
NFS_BIND_CODE(0x00448080, nfs::anim::Set_448080);
NFS_DIAGNOSTIC_CODE(0x00448080, nfs::anim::Set_448080);
NFS_BIND_CODE(0x004480a0, nfs::anim::CheckThreshold<0x80, 0x14, 0x68>);
NFS_DIAGNOSTIC_CODE(0x004480a0, nfs::anim::CheckThreshold<0x80, 0x14, 0x68>);
NFS_BIND_CODE(0x004480f0, nfs::anim::CheckThreshold<0x100, 0x18, 0x6c>);
NFS_DIAGNOSTIC_CODE(0x004480f0, nfs::anim::CheckThreshold<0x100, 0x18, 0x6c>);
NFS_BIND_CODE(0x00448140, nfs::anim::ScaledRatio<0x64>);
NFS_DIAGNOSTIC_CODE(0x00448140, nfs::anim::ScaledRatio<0x64>);
NFS_BIND_CODE(0x00448180, nfs::anim::ScaledRatio<0x60>);
NFS_DIAGNOSTIC_CODE(0x00448180, nfs::anim::ScaledRatio<0x60>);
NFS_BIND_CODE(0x00448160, nfs::anim::Store_448160);
NFS_DIAGNOSTIC_CODE(0x00448160, nfs::anim::Store_448160);
