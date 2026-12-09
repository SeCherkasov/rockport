#include "game/audio/effects/frontend_sound.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
__attribute__((naked, noipa))
FrontEndSound* NFS_THISCALL DeleteFrontEndSoundEntry(FrontEndSound*, unsigned) {
    // The destructor can call out before the original tests this stack byte.
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[destroy]\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 :: [destroy] "i"(&FrontEndSound::Delete) : "memory", "cc");
}
}  // namespace

void* NFS_THISCALL EAXFrontEnd_EAXFrontEnd(void* self) {
    static_cast<FrontEndSound*>(self)->Initialize();
    return self;
}
void NFS_THISCALL Destroy_4b9390(void* self) {
    static_cast<FrontEndSound*>(self)->Destroy();
}
int NFS_THISCALL EAXFrontEnd_Play(void* self, int number) {
    return static_cast<FrontEndSound*>(self)->Play(number);
}
int NFS_THISCALL Fire_4b96d0(void* self, void* parameters) {
    return static_cast<FrontEndSound*>(self)->PlayParameters(parameters);
}
void NFS_THISCALL StoreFc_4af5a0(void* self, unsigned source, unsigned kind) {
    static_cast<FrontEndSound*>(self)->SetSource(source, kind);
}
void NFS_THISCALL Release_4af5d0(void* self, unsigned token) {
    static_cast<FrontEndSound*>(self)->StopToken(token);
}
void NFS_THISCALL MakeHydraulicsVoice_4af640(void* self, int kind, unsigned slot) {
    static_cast<FrontEndSound*>(self)->EnsureHydraulicsVoice(kind, slot);
}
void NFS_THISCALL Mark_4af730(void* self, unsigned slot) {
    static_cast<FrontEndSound*>(self)->ActivateHydraulicsVoice(slot);
}
void NFS_THISCALL CreateBounce_4af750(void* self, int slot) {
    static_cast<FrontEndSound*>(self)->EnsureBounceVoice(slot);
}
unsigned NFS_THISCALL FrontEndStatus_4af800(void* self, unsigned word) {
    return static_cast<FrontEndSound*>(self)->sub_004af800(word);
}
}  // namespace nfs::audio


NFS_BIND_CODE(0x004b92c0, nfs::audio::EAXFrontEnd_EAXFrontEnd);
NFS_DIAGNOSTIC_CODE(0x004b92c0, nfs::audio::EAXFrontEnd_EAXFrontEnd);
NFS_BIND_CODE(0x004b9390, nfs::audio::Destroy_4b9390);
NFS_DIAGNOSTIC_CODE(0x004b9390, nfs::audio::Destroy_4b9390);
NFS_BIND_CODE(0x004c37c0, nfs::audio::DeleteFrontEndSoundEntry);
NFS_DIAGNOSTIC_CODE(0x004c37c0, nfs::audio::DeleteFrontEndSoundEntry);
NFS_BIND_CODE(0x004b9470, nfs::audio::EAXFrontEnd_Play);
NFS_DIAGNOSTIC_CODE(0x004b9470, nfs::audio::EAXFrontEnd_Play);
NFS_BIND_CODE(0x004b96d0, nfs::audio::Fire_4b96d0);
NFS_DIAGNOSTIC_CODE(0x004b96d0, nfs::audio::Fire_4b96d0);
NFS_BIND_CODE(0x004af5a0, nfs::audio::StoreFc_4af5a0);
NFS_DIAGNOSTIC_CODE(0x004af5a0, nfs::audio::StoreFc_4af5a0);
NFS_BIND_CODE(0x004af5d0, nfs::audio::Release_4af5d0);
NFS_DIAGNOSTIC_CODE(0x004af5d0, nfs::audio::Release_4af5d0);
NFS_BIND_CODE(0x004af640, nfs::audio::MakeHydraulicsVoice_4af640);
NFS_DIAGNOSTIC_CODE(0x004af640, nfs::audio::MakeHydraulicsVoice_4af640);
NFS_BIND_CODE(0x004af730, nfs::audio::Mark_4af730);
NFS_DIAGNOSTIC_CODE(0x004af730, nfs::audio::Mark_4af730);
NFS_BIND_CODE(0x004af750, nfs::audio::CreateBounce_4af750);
NFS_DIAGNOSTIC_CODE(0x004af750, nfs::audio::CreateBounce_4af750);
NFS_BIND_CODE(0x004af800, nfs::audio::FrontEndStatus_4af800);
NFS_DIAGNOSTIC_CODE(0x004af800, nfs::audio::FrontEndStatus_4af800);
