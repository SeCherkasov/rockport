#include "game/audio/controllers/pathfinder_sound_detail.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
#include "core/hook.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_4b6240(void* self) {
    return static_cast<PathfinderSoundController*>(self)->Construct();
}
void NFS_THISCALL Destroy_4bf600(void* self) {
    static_cast<PathfinderSoundController*>(self)->Destroy();
}
void NFS_THISCALL Poll_4b62a0(void*, unsigned) {
    PathfinderSoundController::Update();
}
void NFS_THISCALL Start_4b6550(void*) {
    PathfinderSoundController::Configure();
}
int NFS_THISCALL GetHandle_4b6590(void* self, unsigned index) {
    return static_cast<PathfinderSoundController*>(self)->GetHandle(index);
}
void NFS_THISCALL AttachStreamInstance_4b6600(void*, void* voice) {
    PathfinderSoundController::AttachStream(static_cast<PathfinderVoice*>(voice));
}
void NFS_THISCALL StopVoice_4b6650(void* self, void* voice) {
    static_cast<PathfinderSoundController*>(self)->StopVoice(static_cast<PathfinderVoice*>(voice));
}
void NFS_THISCALL CreateTrack_4bf6a0(void* self, int index) {
    static_cast<PathfinderSoundController*>(self)->CreateTrack(static_cast<unsigned>(index));
}
int InitializePathfinderArguments(PathfinderSoundController* self,
                                 volatile PathfinderVoiceArguments* arguments) {
    return self->InitializeIncoming(*arguments);
}
void SendPathfinderArgument(volatile unsigned* argument) {
    pathfinderdetail::SendIncoming(argument);
}
__attribute__((naked, noipa))
int NFS_THISCALL PathfinderSoundController::InitializeVoice(
    PathfinderSoundController*, PathfinderVoice*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : "i"(&InitializePathfinderArguments));
}
__attribute__((naked, noipa))
void NFS_THISCALL PathfinderSoundController::SendVoice(PathfinderSoundController*, PathfinderVoice*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                 : : "i"(&SendPathfinderArgument));
}

__attribute__((naked, noipa))
void NFS_THISCALL PathfinderSoundController::PublishActiveEntry(PathfinderSoundController*, unsigned) {
    asm volatile("movl %%ecx,%c0\n\tret $4" : : "i"(NFS_AT(bss_00911EBC)) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b6240, nfs::audio::Construct_4b6240);
NFS_DIAGNOSTIC_CODE(0x004b6240, nfs::audio::Construct_4b6240);
NFS_BIND_CODE(0x004bf600, nfs::audio::Destroy_4bf600);
NFS_DIAGNOSTIC_CODE(0x004bf600, nfs::audio::Destroy_4bf600);
NFS_BIND_CODE(0x004c62b0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::PathfinderSoundController>);
NFS_DIAGNOSTIC_CODE(0x004c62b0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::PathfinderSoundController>);
NFS_BIND_CODE(0x004b62a0, nfs::audio::Poll_4b62a0);
NFS_DIAGNOSTIC_CODE(0x004b62a0, nfs::audio::Poll_4b62a0);
NFS_BIND_CODE(0x004b6300, nfs::audio::PathfinderSoundController::PublishActiveEntry);
NFS_DIAGNOSTIC_CODE(0x004b6300, nfs::audio::PathfinderSoundController::PublishActiveEntry);
NFS_BIND_CODE(0x004b6550, nfs::audio::Start_4b6550);
NFS_DIAGNOSTIC_CODE(0x004b6550, nfs::audio::Start_4b6550);
NFS_BIND_CODE(0x004b6590, nfs::audio::GetHandle_4b6590);
NFS_DIAGNOSTIC_CODE(0x004b6590, nfs::audio::GetHandle_4b6590);
NFS_BIND_CODE(0x004b65b0, nfs::audio::PathfinderSoundController::SendVoice);
NFS_DIAGNOSTIC_CODE(0x004b65b0, nfs::audio::PathfinderSoundController::SendVoice);
NFS_BIND_CODE(0x004b6600, nfs::audio::AttachStreamInstance_4b6600);
NFS_DIAGNOSTIC_CODE(0x004b6600, nfs::audio::AttachStreamInstance_4b6600);
NFS_BIND_CODE(0x004b6650, nfs::audio::StopVoice_4b6650);
NFS_DIAGNOSTIC_CODE(0x004b6650, nfs::audio::StopVoice_4b6650);
NFS_BIND_CODE(0x004bf6a0, nfs::audio::CreateTrack_4bf6a0);
NFS_DIAGNOSTIC_CODE(0x004bf6a0, nfs::audio::CreateTrack_4bf6a0);
NFS_BIND_CODE(0x004c62e0, nfs::audio::PathfinderSoundController::InitializeVoice);
NFS_DIAGNOSTIC_CODE(0x004c62e0, nfs::audio::PathfinderSoundController::InitializeVoice);
