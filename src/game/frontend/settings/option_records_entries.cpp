#include "game/frontend/settings/option_records.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::sweep08 {
void NFS_THISCALL Construct_56d430(void* self) {
    static_cast<frontend::PlayerSettings*>(self)->Initialize();
}

void NFS_THISCALL Construct_57fe80(void* self) {
    static_cast<frontend::OnlineSettings*>(self)->Initialize();
}
}  // namespace nfs::sweep08

namespace nfs::leaf18 {
void NFS_THISCALL Init_56d500(void* self) {
    static_cast<frontend::ControlSettings*>(self)->Initialize();
}
}  // namespace nfs::leaf18

namespace nfs::sweep07 {
void* NFS_THISCALL InitConstantFields(void* self) {
    static_cast<frontend::DisplaySettings*>(self)->Initialize();
    return self;
}
}  // namespace nfs::sweep07

namespace nfs::frontend {
// Native reuses the actual writer argument as the second reserved word.
// Keep its reset/first-store boundary outside the C++ field stage. The last
// triplet reconstructs ECX/EDX without another call after the final stores.
__attribute__((naked, noinline)) void* NFS_THISCALL Save_57ffb0(void*, void*) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tpushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "movl %%ecx,%%edi\n\tleal %c[bytes](%%eax),%%edx\n\tleal 4(%%eax),%%esi\n\t"
        "xorl %%ecx,%%ecx\n\tcmpl %%edx,%%esi\n\tmovl $0,16(%%esp)\n\tja 1f\n\t"
        "movl %%ecx,(%%eax)\n\tmovl %%esi,%%eax\n"
        "1:\n\tleal 16(%%esp),%%esi\n\tpushl %%esi\n\tpushl %%edx\n\tpushl %%eax\n\tpushl %%edi\n\t"
        "call %c[fields]\n\taddl $16,%%esp\n\tleal 3(%%eax),%%ecx\n\tcmpl %%edx,%%ecx\n\tja 2f\n\t"
        "addl %[triplet],%%edi\n\tmovw (%%edi),%%dx\n\tmovw %%dx,(%%eax)\n\t"
        "movb 2(%%edi),%%dl\n\tmovb %%dl,2(%%eax)\n\tmovl %%ecx,%%eax\n"
        "2:\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\tret $4"
        :: [bytes] "i"(online_profile_tail::kBytes),
           [triplet] "i"(offsetof(OnlineSettings, unk_3b)),
           [fields] "i"(&online_profile_tail::WriteFields) : "memory");
}

// The initial byte transfers precede native's late EBX save. Restore EBX
// before the last WORD/BYTE stores: their target can alias that saved cell.
__attribute__((naked, noinline)) void* NFS_THISCALL Load_580080(void*, void*) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "leal %c[bytes](%%eax),%%edi\n\tleal 8(%%eax),%%esi\n\tleal 1(%%esi),%%eax\n\t"
        "cmpl %%edi,%%eax\n\tja 1f\n\tmovb (%%esi),%%dl\n\tmovb %%dl,%c[byte40](%%ecx)\n"
        "1:\n\tleal 1(%%eax),%%edx\n\tcmpl %%edi,%%edx\n\tja 2f\n\t"
        "movb (%%eax),%%al\n\tmovb %%al,%c[byte41](%%ecx)\n"
        "2:\n\tmovl %%edx,%%eax\n\tleal 1(%%eax),%%edx\n\tcmpl %%edi,%%edx\n\tja 3f\n\t"
        "movb (%%eax),%%al\n\tmovb %%al,%c[byte42](%%ecx)\n"
        "3:\n\tleal 20(%%edx),%%eax\n\tcmpl %%edi,%%eax\n\tpushl %%ebx\n\t"
        "pushl %%edi\n\tpushl %%edx\n\tpushl %%ecx\n\tcall %c[words]\n\taddl $12,%%esp\n\t"
        "movl %%edx,%%ecx\n\tmovl %%eax,%%edx\n\tleal 3(%%edx),%%eax\n\tcmpl %%edi,%%eax\n\t"
        "popl %%ebx\n\tja 4f\n\tmovw (%%edx),%%si\n\taddl %[triplet],%%ecx\n\t"
        "movw %%si,(%%ecx)\n\tmovb 2(%%edx),%%dl\n\tmovb %%dl,2(%%ecx)\n"
        "4:\n\tpopl %%edi\n\tpopl %%esi\n\tret $4"
        :: [bytes] "i"(online_profile_tail::kBytes),
           [byte40] "i"(offsetof(OnlineSettings, unk_40)),
           [byte41] "i"(offsetof(OnlineSettings, unk_41)),
           [byte42] "i"(offsetof(OnlineSettings, unk_42)),
           [triplet] "i"(offsetof(OnlineSettings, unk_3b)),
           [words] "i"(&online_profile_tail::ReadWordRuns) : "memory");
}

__attribute__((naked, noinline)) void* NFS_THISCALL OnlineSettings::WriteProfileTail(void*) const {
    asm volatile("jmp %c0" :: "i"(&Save_57ffb0) : "memory");
}
__attribute__((naked, noinline)) void* NFS_THISCALL OnlineSettings::ReadProfileTail(void*) {
    asm volatile("jmp %c0" :: "i"(&Load_580080) : "memory");
}

// These two unregistered names remain compatible with existing named callers.
void NFS_THISCALL Init_56d430(void* self) {
    static_cast<PlayerSettings*>(self)->Initialize();
}

void NFS_THISCALL Init_56d500(void* self) {
    static_cast<ControlSettings*>(self)->Initialize();
}

void NFS_THISCALL Init_56d480(void* self) {
    static_cast<PlayerSettings*>(self)->ResetDefaults();
}

void NFS_THISCALL Init_56e2d0(void* self) {
    static_cast<OnlineSettings*>(self)->ResetDefaults();
}

void NFS_THISCALL ResetTuning_56d5e0(void* self) {
    static_cast<LevelSettings*>(self)->Initialize();
}

unsigned NFS_THISCALL PlayerSettings_GetControllerAttribs(
    void* self, int which, unsigned char overrideSelection) {
    return static_cast<PlayerSettings*>(self)->ControllerAttributes(
        which, overrideSelection);
}

unsigned NFS_THISCALL ControlSettings_SetFlags_56d550(
    void* self, unsigned mask, unsigned enabled) {
    return static_cast<ControlSettings*>(self)->SetFlagsRegisters(mask, enabled);
}

unsigned NFS_THISCALL PlayerSettings_Matches_56d460(
    const unsigned* self, const unsigned* other) {
    return reinterpret_cast<const PlayerSettings*>(self)->Matches(
        reinterpret_cast<const PlayerSettings*>(other)) ? 1u : 0u;
}

unsigned NFS_THISCALL ControlSettings_Matches_56d580(
    const unsigned* self, const unsigned* other) {
    return reinterpret_cast<const ControlSettings*>(self)->Matches(
        reinterpret_cast<const ControlSettings*>(other)) ? 1u : 0u;
}

unsigned NFS_THISCALL LevelSettings_Matches_56d640(
    const unsigned* self, const unsigned* other) {
    return reinterpret_cast<const LevelSettings*>(self)->Matches(
        reinterpret_cast<const LevelSettings*>(other)) ? 1u : 0u;
}

unsigned NFS_THISCALL OnlineSettings_Matches_56e2e0(
    const unsigned* self, const unsigned* other) {
    return reinterpret_cast<const OnlineSettings*>(self)->Matches(
        reinterpret_cast<const OnlineSettings*>(other)) ? 1u : 0u;
}

unsigned NFS_THISCALL DisplaySettings_Matches_50f020(
    const unsigned* self, const unsigned* other) {
    return reinterpret_cast<const DisplaySettings*>(self)->Matches(
        reinterpret_cast<const DisplaySettings*>(other)) ? 1u : 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056d430, nfs::sweep08::Construct_56d430);
NFS_DIAGNOSTIC_CODE(0x0056d430, nfs::sweep08::Construct_56d430);
NFS_BIND_CODE(0x0056d460, nfs::frontend::PlayerSettings_Matches_56d460);
NFS_DIAGNOSTIC_CODE(0x0056d460, nfs::frontend::PlayerSettings_Matches_56d460);
NFS_BIND_CODE(0x0056d480, nfs::frontend::Init_56d480);
NFS_DIAGNOSTIC_CODE(0x0056d480, nfs::frontend::Init_56d480);
NFS_BIND_CODE(0x0056d4b0, nfs::frontend::PlayerSettings_GetControllerAttribs);
NFS_DIAGNOSTIC_CODE(0x0056d4b0, nfs::frontend::PlayerSettings_GetControllerAttribs);
NFS_BIND_CODE(0x0056d500, nfs::leaf18::Init_56d500);
NFS_DIAGNOSTIC_CODE(0x0056d500, nfs::leaf18::Init_56d500);
NFS_BIND_CODE(0x0056d550, nfs::frontend::ControlSettings_SetFlags_56d550);
NFS_DIAGNOSTIC_CODE(0x0056d550, nfs::frontend::ControlSettings_SetFlags_56d550);
NFS_BIND_CODE(0x0056d580, nfs::frontend::ControlSettings_Matches_56d580);
NFS_DIAGNOSTIC_CODE(0x0056d580, nfs::frontend::ControlSettings_Matches_56d580);
NFS_BIND_CODE(0x0056d5e0, nfs::frontend::ResetTuning_56d5e0);
NFS_DIAGNOSTIC_CODE(0x0056d5e0, nfs::frontend::ResetTuning_56d5e0);
NFS_BIND_CODE(0x0056d640, nfs::frontend::LevelSettings_Matches_56d640);
NFS_DIAGNOSTIC_CODE(0x0056d640, nfs::frontend::LevelSettings_Matches_56d640);
NFS_BIND_CODE(0x0056e2d0, nfs::frontend::Init_56e2d0);
NFS_DIAGNOSTIC_CODE(0x0056e2d0, nfs::frontend::Init_56e2d0);
NFS_BIND_CODE(0x0056e2e0, nfs::frontend::OnlineSettings_Matches_56e2e0);
NFS_DIAGNOSTIC_CODE(0x0056e2e0, nfs::frontend::OnlineSettings_Matches_56e2e0);
NFS_BIND_CODE(0x0057fe80, nfs::sweep08::Construct_57fe80);
NFS_DIAGNOSTIC_CODE(0x0057fe80, nfs::sweep08::Construct_57fe80);
NFS_BIND_CODE(0x0050efb0, nfs::sweep07::InitConstantFields);
NFS_DIAGNOSTIC_CODE(0x0050efb0, nfs::sweep07::InitConstantFields);
NFS_BIND_CODE(0x0050f020, nfs::frontend::DisplaySettings_Matches_50f020);
NFS_DIAGNOSTIC_CODE(0x0050f020, nfs::frontend::DisplaySettings_Matches_50f020);

NFS_BIND_CODE(0x0057ffb0, nfs::frontend::Save_57ffb0);
NFS_DIAGNOSTIC_CODE(0x0057ffb0, nfs::frontend::Save_57ffb0);
NFS_BIND_CODE(0x00580080, nfs::frontend::Load_580080);
NFS_DIAGNOSTIC_CODE(0x00580080, nfs::frontend::Load_580080);
