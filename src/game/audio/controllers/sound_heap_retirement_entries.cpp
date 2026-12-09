#include "game/audio/state/sound_dispatch_tables.h"
#include "core/hook.h"
#include "game/audio/banks/stream_bank.h"
#include "game/audio/controllers/ai_physics_sound_controller.h"
#include "game/audio/controllers/object_position_sound_controller.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/legacy/class_00896a30.h"
#include "game/audio/legacy/class_00898614.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/skid_sound.h"
#include "game/memory/heap/general_heap.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

void NFS_THISCALL DestroyAIPhysicsSound(AIPhysicsSoundController* self);
void NFS_THISCALL Destroy_4b9c30(void* self);

namespace {

__attribute__((naked, noipa))
void NFS_THISCALL DestroyAuxiliarySound(Class_00896A30*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tjmp %P[base]"
                 : : [table] "i"(NFS_AT(rdata_00896A14, 0x1c)),
                     [base] "i"(&Class_00898614::Destroy) : "memory");
}

void NFS_THISCALL DestroyShiftSound(ShiftSoundController* self) {
    self->Destroy();
}

// The wheel, wind, fountain and woosh factories construct a position
// controller before publishing each derived table.
template <auto& Table>
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyPositionSound(ObjectPositionSoundController* sound) {
    static_cast<volatile ObjectPositionSoundController*>(sound)->base.vtable =
        reinterpret_cast<unsigned>(&Table);
    sound->Destroy();
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyRearPositionSound(SoundController* sound) {
    static_cast<volatile SoundController*>(sound)->vtable = NFS_AT(rdata_008985D0);
    DestroyRegisteredSourceController(sound);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroySkidSoundVariant(SkidSound* sound) {
    static_cast<volatile SkidSound*>(sound)->table = ::nfs::audio::kTrafficSkidSoundDispatch.Address();
    sound->Destroy();
}

template <auto& Table>
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyGinsuBank(StreamBank* sound) {
    static_cast<volatile StreamBank*>(sound)->vtable = reinterpret_cast<unsigned>(&Table);
    sound->Destroy();
}

// The audio allocator consumes its block argument; ordinary heap entries
// below use a separate cdecl release. Both read the actual caller flag after
// callbacks have finished.
template <class Sound, unsigned Identity, auto Destroy>
__attribute__((naked, noipa, no_icf))
Sound* NFS_THISCALL DeleteAudioPoolSound(Sound*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\t"
        "jz 1f\n\tpushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $%c[pool],%%ecx\n\tcall %P[release]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\tret $4"
        : : [destroy] "i"(Destroy),
            [pool] "i"(::nfs::audio::kPool), [release] "i"(&AudioFree)
        : "memory", "cc");
}

// The cleanup may run callbacks before the deleting entry reads its caller's
// low flag byte. Destroy first; only then check the flag and the object.
template <class Sound, unsigned Identity, auto Destroy>
__attribute__((naked, noipa, no_icf))
Sound* NFS_THISCALL DeleteHeapSound(Sound*, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "test %%esi,%%esi\n\tje 1f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[free]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [destroy] "i"(Destroy), [free] "i"(&memory::GeneralHeap::Free)
        : "memory", "cc");
}

}  // namespace
}  // namespace nfs::audio

// The same registered-source destructor is also entered by EH funclets.
NFS_BIND_CODE(0x004b3310, nfs::audio::DestroyRegisteredSourceController);
NFS_DIAGNOSTIC_CODE(0x004b3310, nfs::audio::DestroyRegisteredSourceController);
NFS_BIND_CODE(0x004b9e30, nfs::audio::DeleteHeapSound<nfs::audio::Class_00896A30, 0x004b9e30u, &nfs::audio::DestroyAuxiliarySound>);
NFS_DIAGNOSTIC_CODE(0x004b9e30, nfs::audio::DeleteHeapSound<nfs::audio::Class_00896A30, 0x004b9e30u, &nfs::audio::DestroyAuxiliarySound>);
NFS_BIND_CODE(0x004bb2b0, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bb2b0u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004bb2b0, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bb2b0u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004bbab0, nfs::audio::DeleteHeapSound<nfs::audio::ShiftSoundController, 0x004bbab0u, &nfs::audio::DestroyShiftSound>);
NFS_DIAGNOSTIC_CODE(0x004bbab0, nfs::audio::DeleteHeapSound<nfs::audio::ShiftSoundController, 0x004bbab0u, &nfs::audio::DestroyShiftSound>);
NFS_BIND_CODE(0x004bc3b0, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bc3b0u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004bc3b0, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bc3b0u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004bf220, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bf220u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004bf220, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bf220u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004bf770, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bf770u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004bf770, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bf770u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004bfa00, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bfa00u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004bfa00, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004bfa00u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004c3950, nfs::audio::DeleteHeapSound<nfs::audio::EaxCar, 0x004c3950u, &nfs::audio::Destroy_4b9c30>);
NFS_DIAGNOSTIC_CODE(0x004c3950, nfs::audio::DeleteHeapSound<nfs::audio::EaxCar, 0x004c3950u, &nfs::audio::Destroy_4b9c30>);
NFS_BIND_CODE(0x004c3c50, nfs::audio::DeleteHeapSound<nfs::audio::EaxCar, 0x004c3c50u, &nfs::audio::Destroy_4b9c30>);
NFS_DIAGNOSTIC_CODE(0x004c3c50, nfs::audio::DeleteHeapSound<nfs::audio::EaxCar, 0x004c3c50u, &nfs::audio::Destroy_4b9c30>);
NFS_BIND_CODE(0x004c3dc0, nfs::audio::DeleteHeapSound<nfs::audio::EaxCar, 0x004c3dc0u, &nfs::audio::Destroy_4b9c30>);
NFS_DIAGNOSTIC_CODE(0x004c3dc0, nfs::audio::DeleteHeapSound<nfs::audio::EaxCar, 0x004c3dc0u, &nfs::audio::Destroy_4b9c30>);
NFS_BIND_CODE(0x004c5bc0, nfs::audio::DeleteHeapSound<nfs::audio::AIPhysicsSoundController, 0x004c5bc0u, &nfs::audio::DestroyAIPhysicsSound>);
NFS_DIAGNOSTIC_CODE(0x004c5bc0, nfs::audio::DeleteHeapSound<nfs::audio::AIPhysicsSoundController, 0x004c5bc0u, &nfs::audio::DestroyAIPhysicsSound>);
NFS_BIND_CODE(0x004c5df0, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004c5df0u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004c5df0, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004c5df0u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004c5e70, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004c5e70u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004c5e70, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004c5e70u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_BIND_CODE(0x004c6110, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004c6110u, &nfs::audio::DestroyRegisteredSourceController>);
NFS_DIAGNOSTIC_CODE(0x004c6110, nfs::audio::DeleteHeapSound<nfs::audio::SoundController, 0x004c6110u, &nfs::audio::DestroyRegisteredSourceController>);

// The virtual slots own storage in the audio pool.
NFS_BIND_CODE(0x004eb860,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004eb860u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_DIAGNOSTIC_CODE(0x004eb860,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004eb860u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_BIND_CODE(0x004eba30,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004eba30u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_DIAGNOSTIC_CODE(0x004eba30,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004eba30u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_BIND_CODE(0x004ebaa0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004ebaa0u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_DIAGNOSTIC_CODE(0x004ebaa0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004ebaa0u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_BIND_CODE(0x004ebb20,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004ebb20u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_DIAGNOSTIC_CODE(0x004ebb20,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004ebb20u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_BIND_CODE(0x004ebba0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004ebba0u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_DIAGNOSTIC_CODE(0x004ebba0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::Class_00898614, 0x004ebba0u,
        &nfs::audio::Class_00898614::Destroy>);
NFS_BIND_CODE(0x004d88c0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d88c0u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898420>>);
NFS_DIAGNOSTIC_CODE(0x004d88c0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d88c0u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898420>>);
NFS_BIND_CODE(0x004d8920,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8920u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898468>>);
NFS_DIAGNOSTIC_CODE(0x004d8920,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8920u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898468>>);
NFS_BIND_CODE(0x004d89f0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d89f0u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_008984B0>>);
NFS_DIAGNOSTIC_CODE(0x004d89f0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d89f0u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_008984B0>>);
NFS_BIND_CODE(0x004d8a50,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8a50u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_008984F8>>);
NFS_DIAGNOSTIC_CODE(0x004d8a50,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8a50u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_008984F8>>);
NFS_BIND_CODE(0x004d8b60,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8b60u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898540>>);
NFS_DIAGNOSTIC_CODE(0x004d8b60,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8b60u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898540>>);
NFS_BIND_CODE(0x004d8bf0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8bf0u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898588>>);
NFS_DIAGNOSTIC_CODE(0x004d8bf0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::ObjectPositionSoundController, 0x004d8bf0u,
        &nfs::audio::DestroyPositionSound<::nfs::copy::raw::rdata_00898588>>);
NFS_BIND_CODE(0x004d8e70,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::SoundController, 0x004d8e70u,
        &nfs::audio::DestroyRearPositionSound>);
NFS_DIAGNOSTIC_CODE(0x004d8e70,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::SoundController, 0x004d8e70u,
        &nfs::audio::DestroyRearPositionSound>);
NFS_BIND_CODE(0x004f7df0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::SkidSound, 0x004f7df0u,
        &nfs::audio::DestroySkidSoundVariant>);
NFS_DIAGNOSTIC_CODE(0x004f7df0,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::SkidSound, 0x004f7df0u,
        &nfs::audio::DestroySkidSoundVariant>);
NFS_BIND_CODE(0x004f7f10,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::StreamBank, 0x004f7f10u,
        &nfs::audio::DestroyGinsuBank<::nfs::copy::raw::rdata_008995C8>>);
NFS_DIAGNOSTIC_CODE(0x004f7f10,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::StreamBank, 0x004f7f10u,
        &nfs::audio::DestroyGinsuBank<::nfs::copy::raw::rdata_008995C8>>);
NFS_BIND_CODE(0x004f7f80,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::StreamBank, 0x004f7f80u,
        &nfs::audio::DestroyGinsuBank<::nfs::copy::raw::rdata_00899610>>);
NFS_DIAGNOSTIC_CODE(0x004f7f80,
    nfs::audio::DeleteAudioPoolSound<nfs::audio::StreamBank, 0x004f7f80u,
        &nfs::audio::DestroyGinsuBank<::nfs::copy::raw::rdata_00899610>>);
