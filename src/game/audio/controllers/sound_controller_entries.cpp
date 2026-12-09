#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/controllers/sound_object_base.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include "game/audio/controllers/sound_controller.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
namespace nfs::audio {

void SoundObjectBase::RestoreDispatch() {
    static_cast<volatile SoundObjectBase*>(this)->dispatch =
        NFS_AT(soundObjectBaseDispatch);
}

namespace {

// This root uses the game heap, unlike CRT-owned sound packet and flow bases.

__attribute__((naked, noipa))
SoundObjectBase* NFS_THISCALL DeleteSoundObjectBase(SoundObjectBase*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(soundObjectBaseDispatch), &memory::GeneralHeap::Free);
}
}  // namespace

// Common virtual forwarding slot in the vehicle and effects controller tables.
__attribute__((naked, noipa))
void NFS_THISCALL DispatchControllerSlot1c(SoundController*) {
    asm volatile("movl (%%ecx),%%eax\n\tjmp *0x1c(%%eax)" ::: "eax", "memory");
    __builtin_unreachable();
}

__attribute__((naked, noipa))
void NFS_THISCALL SoundController::Detach(SoundController*) {
    asm volatile("ret");
}

__attribute__((naked, noipa))
void NFS_THISCALL SoundController::UpdateMixerOutputs(SoundController*) {
    asm volatile("ret");
}

__attribute__((naked, noipa))
void NFS_THISCALL SoundController::Reset(SoundController*) {
    asm volatile("ret");
}

void NFS_THISCALL Construct_4d61d0(void* self) {
    static_cast<SoundController*>(self)->Initialize();
}
void NFS_THISCALL DestroyRegisteredSourceController(void* self) {
    auto* const controller = static_cast<SoundController*>(self);
    controller->vtable = NFS_AT(rdata_00896AF0);
    controller->Destroy();
}

unsigned NFS_THISCALL SoundController::AttachSourceEntry(SoundController* self, unsigned* source) {
    return self->AttachSource(source);
}

void NFS_THISCALL SoundController::DestroyEntry(SoundController* self) {
    self->Destroy();
}

__attribute__((naked, noipa))
void NFS_THISCALL SoundController::RestoreBaseDispatchEntry(SoundController*) {
    asm volatile("movl $%c0,(%%ecx)\n\tret"
                 : : "i"(NFS_AT(soundObjectBaseDispatch)) : "memory");
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x004b32f0, nfs::audio::SoundController::Detach);
NFS_DIAGNOSTIC_CODE(0x004b32f0, nfs::audio::SoundController::Detach);
NFS_BIND_CODE(0x004b3300, nfs::audio::SoundController::UpdateMixerOutputs);
NFS_DIAGNOSTIC_CODE(0x004b3300, nfs::audio::SoundController::UpdateMixerOutputs);
NFS_BIND_CODE(0x004b3320, nfs::audio::SoundController::Reset);
NFS_DIAGNOSTIC_CODE(0x004b3320, nfs::audio::SoundController::Reset);
NFS_BIND_CODE(0x004b32c0, nfs::audio::DispatchControllerSlot1c);
NFS_DIAGNOSTIC_CODE(0x004b32c0, nfs::audio::DispatchControllerSlot1c);
NFS_BIND_CODE(0x004d61d0, nfs::audio::Construct_4d61d0);
NFS_DIAGNOSTIC_CODE(0x004d61d0, nfs::audio::Construct_4d61d0);
NFS_BIND_CODE(0x004f4a30, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f4a30, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004f5160, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f5160, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004f5310, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f5310, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004f6450, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f6450, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004f6600, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f6600, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004f74f0, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f74f0, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004f7810, nfs::audio::SoundController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f7810, nfs::audio::SoundController::DestroyEntry);
NFS_BIND_CODE(0x004bf260, nfs::audio::DestroyRegisteredSourceController);
NFS_DIAGNOSTIC_CODE(0x004bf260, nfs::audio::DestroyRegisteredSourceController);
NFS_BIND_CODE(0x004b6810, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004b6810, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004d6270, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004d6270, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004daad0, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004daad0, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dbab0, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dbab0, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dbd70, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dbd70, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dc230, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dc230, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dc320, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dc320, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dc610, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dc610, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dce00, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dce00, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dee80, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dee80, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004dfca0, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004dfca0, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004e0a30, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004e0a30, nfs::audio::SoundController::AttachSourceEntry);
NFS_BIND_CODE(0x004e0e20, nfs::audio::SoundController::AttachSourceEntry);
NFS_DIAGNOSTIC_CODE(0x004e0e20, nfs::audio::SoundController::AttachSourceEntry);

NFS_BIND_CODE(0x004aabb0, nfs::audio::SoundController::RestoreBaseDispatchEntry);
NFS_DIAGNOSTIC_CODE(0x004aabb0, nfs::audio::SoundController::RestoreBaseDispatchEntry);

NFS_BIND_CODE(0x004b8780, nfs::audio::DeleteSoundObjectBase);
NFS_DIAGNOSTIC_CODE(0x004b8780, nfs::audio::DeleteSoundObjectBase);
