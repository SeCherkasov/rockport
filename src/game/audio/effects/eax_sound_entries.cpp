#include "game/audio/effects/audio_system.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
__attribute__((naked, noipa))
EAXSound* NFS_THISCALL DeleteEAXSoundEntry(EAXSound*, unsigned) {
    // The destructor can call out before the original tests this stack byte.
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[destroy]\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 :: [destroy] "i"(&EAXSound::Delete) : "memory", "cc");
}
}  // namespace

void* NFS_THISCALL EAXSound_EAXSound(void* self) {
    return EAXSound::Construct(self);
}
void NFS_THISCALL Destroy_4b8de0(void* self) {
    static_cast<EAXSound*>(self)->Destroy();
}
void NFS_THISCALL SelectLocale_4aed40(void* self) {
    static_cast<EAXSound*>(self)->SelectLocale();
}
void NFS_THISCALL Initialize_4d1b30(void* self) {
    static_cast<EAXSound*>(self)->InitializeResources();
}
void NFS_THISCALL InitializeInGame_4c74f0(void* self) {
    static_cast<EAXSound*>(self)->InitializeInGame();
}
void NFS_THISCALL InitializeFrontEnd_4d10f0(void* self) {
    static_cast<EAXSound*>(self)->InitializeFrontEnd();
}
void NFS_THISCALL StartFrontEnd_4d1330(void* self, void* callback, void* context) {
    static_cast<EAXSound*>(self)->StartFrontEnd(
        reinterpret_cast<unsigned>(callback), reinterpret_cast<unsigned>(context));
}
void NFS_THISCALL BeginIngameAudio_4d1630(void* self, unsigned callback, unsigned context) {
    static_cast<EAXSound*>(self)->BeginInGame(callback, context);
}
void NFS_THISCALL EAXSound_StartNewGamePlay(void* self) {
    static_cast<EAXSound*>(self)->StartNewGamePlay();
}
void NFS_THISCALL EAXSound_ReStartRace(void* self, int flag) {
    static_cast<EAXSound*>(self)->RestartRace(static_cast<unsigned>(flag));
}
void NFS_THISCALL EAXSound_UnloadFrontEndSoundBanks(void* self) {
    static_cast<EAXSound*>(self)->UnloadFrontEndBanks();
}
void NFS_THISCALL StopModeSix_4d17e0(void* self) {
    static_cast<EAXSound*>(self)->UnloadInGameBanks();
}
void NFS_THISCALL SetSFXBaseObject_4b8f80(void* self, void* object, int kind, int sub, int /*unused*/) {
    static_cast<EAXSound*>(self)->AttachObject(object, kind, sub);
}
void NFS_THISCALL ReleaseManagerParts_4d1be0(void* self) {
    static_cast<EAXSound*>(self)->ReleaseParts();
}
int NFS_THISCALL ShutDownFrame_4d09a0(void* self) {
    return static_cast<EAXSound*>(self)->ShutdownFrame();
}
void LoadFrontEnd_4d19c0(void (*completion)(void*), void* context) {
    AudioSystem::LoadFrontEnd(
        reinterpret_cast<unsigned>(completion), reinterpret_cast<unsigned>(context));
}
void LoadInGame_4d1a10(void (*completion)(void*), void* context) {
    AudioSystem::LoadInGame(
        reinterpret_cast<unsigned>(completion), reinterpret_cast<unsigned>(context));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004ae9a0, nfs::audio::EAXSound_EAXSound);
NFS_DIAGNOSTIC_CODE(0x004ae9a0, nfs::audio::EAXSound_EAXSound);
NFS_BIND_CODE(0x004b8de0, nfs::audio::Destroy_4b8de0);
NFS_DIAGNOSTIC_CODE(0x004b8de0, nfs::audio::Destroy_4b8de0);
NFS_BIND_CODE(0x004aed40, nfs::audio::SelectLocale_4aed40);
NFS_DIAGNOSTIC_CODE(0x004aed40, nfs::audio::SelectLocale_4aed40);
NFS_BIND_CODE(0x004d1b30, nfs::audio::Initialize_4d1b30);
NFS_DIAGNOSTIC_CODE(0x004d1b30, nfs::audio::Initialize_4d1b30);
NFS_BIND_CODE(0x004c74f0, nfs::audio::InitializeInGame_4c74f0);
NFS_DIAGNOSTIC_CODE(0x004c74f0, nfs::audio::InitializeInGame_4c74f0);
NFS_BIND_CODE(0x004d10f0, nfs::audio::InitializeFrontEnd_4d10f0);
NFS_DIAGNOSTIC_CODE(0x004d10f0, nfs::audio::InitializeFrontEnd_4d10f0);
NFS_BIND_CODE(0x004d1330, nfs::audio::StartFrontEnd_4d1330);
NFS_DIAGNOSTIC_CODE(0x004d1330, nfs::audio::StartFrontEnd_4d1330);
NFS_BIND_CODE(0x004d1630, nfs::audio::BeginIngameAudio_4d1630);
NFS_DIAGNOSTIC_CODE(0x004d1630, nfs::audio::BeginIngameAudio_4d1630);
NFS_BIND_CODE(0x004d0d70, nfs::audio::EAXSound_StartNewGamePlay);
NFS_DIAGNOSTIC_CODE(0x004d0d70, nfs::audio::EAXSound_StartNewGamePlay);
NFS_BIND_CODE(0x004c2170, nfs::audio::EAXSound_ReStartRace);
NFS_DIAGNOSTIC_CODE(0x004c2170, nfs::audio::EAXSound_ReStartRace);
NFS_BIND_CODE(0x004d1460, nfs::audio::EAXSound_UnloadFrontEndSoundBanks);
NFS_DIAGNOSTIC_CODE(0x004d1460, nfs::audio::EAXSound_UnloadFrontEndSoundBanks);
NFS_BIND_CODE(0x004d17e0, nfs::audio::StopModeSix_4d17e0);
NFS_DIAGNOSTIC_CODE(0x004d17e0, nfs::audio::StopModeSix_4d17e0);
NFS_BIND_CODE(0x004b8f80, nfs::audio::SetSFXBaseObject_4b8f80);
NFS_DIAGNOSTIC_CODE(0x004b8f80, nfs::audio::SetSFXBaseObject_4b8f80);
NFS_BIND_CODE(0x004d1be0, nfs::audio::ReleaseManagerParts_4d1be0);
NFS_DIAGNOSTIC_CODE(0x004d1be0, nfs::audio::ReleaseManagerParts_4d1be0);
NFS_BIND_CODE(0x004d09a0, nfs::audio::ShutDownFrame_4d09a0);
NFS_DIAGNOSTIC_CODE(0x004d09a0, nfs::audio::ShutDownFrame_4d09a0);
NFS_BIND_CODE(0x004c20d0, nfs::audio::DeleteEAXSoundEntry);
NFS_DIAGNOSTIC_CODE(0x004c20d0, nfs::audio::DeleteEAXSoundEntry);
NFS_BIND_CODE(0x004d19c0, nfs::audio::LoadFrontEnd_4d19c0);
NFS_DIAGNOSTIC_CODE(0x004d19c0, nfs::audio::LoadFrontEnd_4d19c0);
NFS_BIND_CODE(0x004d1a10, nfs::audio::LoadInGame_4d1a10);
NFS_DIAGNOSTIC_CODE(0x004d1a10, nfs::audio::LoadInGame_4d1a10);
