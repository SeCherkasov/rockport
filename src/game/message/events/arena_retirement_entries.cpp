#include "game/sim/interface_list_storage.h"
#include "game/message/events/arena_storage.h"
#include "game/message/events/arena.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/sim/system.h"
#include "game/world/roads/world_prop_restoration.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Destroy_62c810(void* self);
void NFS_THISCALL Destroy_62f220(void* self);
}  // namespace nfs::frontend
namespace nfs::init {
void NFS_THISCALL Destroy_620290(void* self);
void NFS_THISCALL Destroy_620930(void* self);
void NFS_THISCALL Destroy_620df0(void* self);
void NFS_THISCALL Destroy_621220(void* self);
void NFS_THISCALL Destroy_621290(void* self);
void NFS_THISCALL Destroy_621490(void* self);
void NFS_THISCALL Destroy_622600(void* self);
void NFS_THISCALL Destroy_624300(void* self);
void NFS_THISCALL Destroy_624830(void* self);
void NFS_THISCALL Destroy_625090(void* self);
void NFS_THISCALL Destroy_625a50(void* self);
void NFS_THISCALL Destroy_637d30(void* self);
void NFS_THISCALL Destroy_63aa10(void* self);
void NFS_THISCALL Destroy_63b320(void* self);
void NFS_THISCALL Destroy_63b790(void* self);
void NFS_THISCALL Destroy_646570(void* self);
void NFS_THISCALL Destroy_647020(void* self);
void NFS_THISCALL Destroy_647fa0(void* self);
void NFS_THISCALL Destruct_6206a0(void*);
void NFS_THISCALL Destruct_62ac30(void* self);
void NFS_THISCALL Destruct_638c90(void* self);
void NFS_THISCALL Destruct_638da0(void* self);
void NFS_THISCALL Destruct_638f00(void* self);
void NFS_THISCALL Destruct_639c70(void* self);
void NFS_THISCALL Destruct_63a320(void* self);
void NFS_THISCALL Destruct_63a600(void* self);
void NFS_THISCALL Destruct_63a720(void* self);
void NFS_THISCALL Destruct_63a7f0(void* self);
void NFS_THISCALL Destruct_63a890(void* self);
void NFS_THISCALL Destruct_63a940(void* self);
void NFS_THISCALL Destruct_63af20(void* self);
void NFS_THISCALL Destruct_63b000(void* self);
void NFS_THISCALL Destruct_63b120(void* self);
void NFS_THISCALL Destruct_63b9e0(void* self);
void NFS_THISCALL Destruct_63baf0(void* self);
void NFS_THISCALL Destruct_63bcc0(void* self);
void NFS_THISCALL Destruct_63be40(void* self);
void NFS_THISCALL Destruct_63bfa0(void* self);
void NFS_THISCALL Destruct_63c150(void* self);
void NFS_THISCALL Destruct_63c210(void* self);
void NFS_THISCALL Destruct_640250(void* self);
void NFS_THISCALL Destruct_640340(void* self);
void NFS_THISCALL Destruct_640410(void* self);
void NFS_THISCALL Destruct_6404c0(void* self);
void NFS_THISCALL Destruct_640550(void* self);
void NFS_THISCALL Destruct_6407d0(void* self);
void NFS_THISCALL Destruct_640870(void* self);
void NFS_THISCALL Destruct_6409a0(void* self);
void NFS_THISCALL Destruct_640b70(void* self);
}  // namespace nfs::init
namespace nfs::message {
void NFS_THISCALL Destroy_621090(void* self);
void NFS_THISCALL Destroy_622fd0(void* self);
void NFS_THISCALL Destroy_6232c0(void* self);
void NFS_THISCALL Destroy_624620(void* self);
void NFS_THISCALL Destroy_624d30(void* self);
void NFS_THISCALL Destroy_625660(void* self);
void NFS_THISCALL Destroy_62b180(void* self);
void NFS_THISCALL Destroy_631100(void* self);
void NFS_THISCALL Destroy_631200(void* self);
void NFS_THISCALL Destroy_631660(void* self);
void NFS_THISCALL Destroy_640120(void* self);
void NFS_THISCALL Destroy_641a30(void* self);
void NFS_THISCALL Destroy_641e20(void* self);
void NFS_THISCALL Destroy_641ec0(void* self);
void NFS_THISCALL Destroy_6424e0(void* self);
void NFS_THISCALL Destroy_643d50(void* self);
void NFS_THISCALL Destroy_643e60(void* self);
void NFS_THISCALL Destruct_637e70(void* self);
void NFS_THISCALL Destruct_638040(void* self);
void NFS_THISCALL Destruct_638160(void* self);
void NFS_THISCALL Destruct_638200(void* self);
void NFS_THISCALL Destruct_638850(void* self);
void NFS_THISCALL Destruct_638ad0(void* self);
template <auto Table, unsigned Interface, unsigned Slot>
void NFS_THISCALL Destruct_637f20(void* self);
}  // namespace nfs::message

namespace nfs::shape35 {
template <auto OwnVtable, auto CountGlobal, auto FirstGlobal, unsigned Slot>
void NFS_THISCALL DetachRegistered(void* self);
}  // namespace nfs::shape35

namespace nfs::message {
namespace {

template <auto EventTable, void (*Run)(void*)>
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DispatchEventOnRetirement(void* object) {
    auto& event = *static_cast<QueuedEvent*>(object);
    static_cast<volatile unsigned&>(event.vtable) = EventTable.Address();
    platform::RunWithRuntimeCleanup(
        Run, [](void* retired) { static_cast<QueuedEvent*>(retired)->ResetBase(); },
        object);
}

unsigned char SpeechPayload(void* event) {
    // 71DCE0 / 71DD00 select the high byte of the saved incoming ECX (this).
    return static_cast<unsigned char>(reinterpret_cast<unsigned>(event) >> 24);
}

void PlayDDay(void* event) {
    audio::ScheduledSpeechEvent::ScheduleDDay(SpeechPayload(event));
}

void PlayIntroRace(void* event) {
    audio::ScheduledSpeechEvent::ScheduleDispIntroRace(SpeechPayload(event));
}

void RestoreWorldProps(void*) {
    world::WorldPropRestoration::RestoreAll();
}

void DispatchSimulationFrame(void*) {
    sim::SimSystem::DispatchFrame();
}

}  // namespace

using EventDestructor = void NFS_THISCALL(void*);

template <EventDestructor* Destroy>
__attribute__((naked, noipa))
QueuedEvent* NFS_THISCALL DestroyAndRetire(QueuedEvent*, unsigned) {
    // Charge the size left by the destructor. Storage still belongs to the arena.
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\tje 1f\n\t"
        "mov %[retired],%%ecx\n\tmov 4(%%esi),%%eax\n\tadd %%eax,%%ecx\n\t"
        "mov %%ecx,%[retired]\n\t1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : [retired] "+m"(*reinterpret_cast<volatile unsigned*>(::nfs::message::EventArenaRetirementAddress()))
        : [destroy] "i"(Destroy) : "memory", "cc");
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062a6a0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_620290>);
NFS_DIAGNOSTIC_CODE(0x0062a6a0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_620290>);
NFS_BIND_CODE(0x0062a950,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6206a0>);
NFS_DIAGNOSTIC_CODE(0x0062a950,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6206a0>);
NFS_BIND_CODE(0x0062a9f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_620930>);
NFS_DIAGNOSTIC_CODE(0x0062a9f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_620930>);
NFS_BIND_CODE(0x0062af60,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_620df0>);
NFS_DIAGNOSTIC_CODE(0x0062af60,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_620df0>);
NFS_BIND_CODE(0x0062b3c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_621090>);
NFS_DIAGNOSTIC_CODE(0x0062b3c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_621090>);
NFS_BIND_CODE(0x0062b4f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_621220>);
NFS_DIAGNOSTIC_CODE(0x0062b4f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_621220>);
NFS_BIND_CODE(0x0062b550,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_621290>);
NFS_DIAGNOSTIC_CODE(0x0062b550,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_621290>);
NFS_BIND_CODE(0x0062b680,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A69C8, 0x10), &nfs::message::PlayDDay>>);
NFS_DIAGNOSTIC_CODE(0x0062b680,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A69C8, 0x10), &nfs::message::PlayDDay>>);
NFS_BIND_CODE(0x0062bad0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_621490>);
NFS_DIAGNOSTIC_CODE(0x0062bad0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_621490>);
NFS_BIND_CODE(0x0062bcd0,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A6A64, 0x10), &nfs::message::PlayIntroRace>>);
NFS_DIAGNOSTIC_CODE(0x0062bcd0,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A6A64, 0x10), &nfs::message::PlayIntroRace>>);
NFS_BIND_CODE(0x0062d4f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_622600>);
NFS_DIAGNOSTIC_CODE(0x0062d4f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_622600>);
NFS_BIND_CODE(0x0062e3c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_622fd0>);
NFS_DIAGNOSTIC_CODE(0x0062e3c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_622fd0>);
NFS_BIND_CODE(0x0062e6b0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_6232c0>);
NFS_DIAGNOSTIC_CODE(0x0062e6b0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_6232c0>);
NFS_BIND_CODE(0x0062ff50,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_624300>);
NFS_DIAGNOSTIC_CODE(0x0062ff50,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_624300>);
NFS_BIND_CODE(0x00630200,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_624620>);
NFS_DIAGNOSTIC_CODE(0x00630200,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_624620>);
NFS_BIND_CODE(0x00630430,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_624830>);
NFS_DIAGNOSTIC_CODE(0x00630430,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_624830>);
NFS_BIND_CODE(0x00630580,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A7354, 0x10), &nfs::message::RestoreWorldProps>>);
NFS_DIAGNOSTIC_CODE(0x00630580,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A7354, 0x10), &nfs::message::RestoreWorldProps>>);
NFS_BIND_CODE(0x00630b60,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_624d30>);
NFS_DIAGNOSTIC_CODE(0x00630b60,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_624d30>);
NFS_BIND_CODE(0x00630ff0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_625090>);
NFS_DIAGNOSTIC_CODE(0x00630ff0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_625090>);
NFS_BIND_CODE(0x00631780,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A7568, 0x14), &nfs::message::DispatchSimulationFrame>>);
NFS_DIAGNOSTIC_CODE(0x00631780,
    nfs::message::DestroyAndRetire<&nfs::message::DispatchEventOnRetirement<NFS_COPY_LOCATION(rdata_008A7568, 0x14), &nfs::message::DispatchSimulationFrame>>);
NFS_BIND_CODE(0x00631e80,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_625660>);
NFS_DIAGNOSTIC_CODE(0x00631e80,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_625660>);
NFS_BIND_CODE(0x006322e0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_625a50>);
NFS_DIAGNOSTIC_CODE(0x006322e0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_625a50>);
NFS_BIND_CODE(0x00637cd0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_62ac30>);
NFS_DIAGNOSTIC_CODE(0x00637cd0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_62ac30>);
NFS_BIND_CODE(0x00637d00,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_62b180>);
NFS_DIAGNOSTIC_CODE(0x00637d00,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_62b180>);
NFS_BIND_CODE(0x00638510,
    nfs::message::DestroyAndRetire<&::nfs::frontend::Destroy_62c810>);
NFS_DIAGNOSTIC_CODE(0x00638510,
    nfs::message::DestroyAndRetire<&::nfs::frontend::Destroy_62c810>);
NFS_BIND_CODE(0x0063a5d0,
    nfs::message::DestroyAndRetire<&::nfs::frontend::Destroy_62f220>);
NFS_DIAGNOSTIC_CODE(0x0063a5d0,
    nfs::message::DestroyAndRetire<&::nfs::frontend::Destroy_62f220>);
NFS_BIND_CODE(0x0063b090,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_631100>);
NFS_DIAGNOSTIC_CODE(0x0063b090,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_631100>);
NFS_BIND_CODE(0x0063b0c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_631200>);
NFS_DIAGNOSTIC_CODE(0x0063b0c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_631200>);
NFS_BIND_CODE(0x0063b0f0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_631660>);
NFS_DIAGNOSTIC_CODE(0x0063b0f0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_631660>);
NFS_BIND_CODE(0x006405d0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_637d30>);
NFS_DIAGNOSTIC_CODE(0x006405d0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_637d30>);
NFS_BIND_CODE(0x00640600,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_637e70>);
NFS_DIAGNOSTIC_CODE(0x00640600,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_637e70>);
NFS_BIND_CODE(0x00640630,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_637f20<
        NFS_COPY_LOCATION(rdata_008A6A14, 0x10), 0x00405000u, 0x1cu>>);
NFS_DIAGNOSTIC_CODE(0x00640630,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_637f20<
        NFS_COPY_LOCATION(rdata_008A6A14, 0x10), 0x00405000u, 0x1cu>>);
NFS_BIND_CODE(0x00640660,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_637f20<
        NFS_COPY_LOCATION(rdata_008A6A2C, 0x10), 0x004038e0u, 0x8u>>);
NFS_DIAGNOSTIC_CODE(0x00640660,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_637f20<
        NFS_COPY_LOCATION(rdata_008A6A2C, 0x10), 0x004038e0u, 0x8u>>);
NFS_BIND_CODE(0x00640690,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638040>);
NFS_DIAGNOSTIC_CODE(0x00640690,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638040>);
NFS_BIND_CODE(0x006406c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638160>);
NFS_DIAGNOSTIC_CODE(0x006406c0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638160>);
NFS_BIND_CODE(0x006406f0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638200>);
NFS_DIAGNOSTIC_CODE(0x006406f0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638200>);
NFS_BIND_CODE(0x00640970,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638850>);
NFS_DIAGNOSTIC_CODE(0x00640970,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638850>);
NFS_BIND_CODE(0x00640a80,
    nfs::message::DestroyAndRetire<&::nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6CF0, 0x14), NFS_COPY_LOCATION(carModelIdRegistry, 0xc), NFS_COPY_LOCATION(carModelIdRegistry, 0x4), 0x28u>>);
NFS_DIAGNOSTIC_CODE(0x00640a80,
    nfs::message::DestroyAndRetire<&::nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6CF0, 0x14), NFS_COPY_LOCATION(carModelIdRegistry, 0xc), NFS_COPY_LOCATION(carModelIdRegistry, 0x4), 0x28u>>);
NFS_BIND_CODE(0x00640ab0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638ad0>);
NFS_DIAGNOSTIC_CODE(0x00640ab0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destruct_638ad0>);
NFS_BIND_CODE(0x00640b10,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_638c90>);
NFS_DIAGNOSTIC_CODE(0x00640b10,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_638c90>);
NFS_BIND_CODE(0x00640b40,
    nfs::message::DestroyAndRetire<&::nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6DAC, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4), 0x8u>>);
NFS_DIAGNOSTIC_CODE(0x00640b40,
    nfs::message::DestroyAndRetire<&::nfs::shape35::DetachRegistered<NFS_COPY_LOCATION(rdata_008A6DAC, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4), 0x8u>>);
NFS_BIND_CODE(0x00640d20,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_638da0>);
NFS_DIAGNOSTIC_CODE(0x00640d20,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_638da0>);
NFS_BIND_CODE(0x00640d50,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_638f00>);
NFS_DIAGNOSTIC_CODE(0x00640d50,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_638f00>);
NFS_BIND_CODE(0x00640d80,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_639c70>);
NFS_DIAGNOSTIC_CODE(0x00640d80,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_639c70>);
NFS_BIND_CODE(0x00640db0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a320>);
NFS_DIAGNOSTIC_CODE(0x00640db0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a320>);
NFS_BIND_CODE(0x00640de0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a600>);
NFS_DIAGNOSTIC_CODE(0x00640de0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a600>);
NFS_BIND_CODE(0x00640e10,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a720>);
NFS_DIAGNOSTIC_CODE(0x00640e10,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a720>);
NFS_BIND_CODE(0x00640e40,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a7f0>);
NFS_DIAGNOSTIC_CODE(0x00640e40,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a7f0>);
NFS_BIND_CODE(0x00640e70,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a890>);
NFS_DIAGNOSTIC_CODE(0x00640e70,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a890>);
NFS_BIND_CODE(0x00640ea0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a940>);
NFS_DIAGNOSTIC_CODE(0x00640ea0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63a940>);
NFS_BIND_CODE(0x00640ed0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_63aa10>);
NFS_DIAGNOSTIC_CODE(0x00640ed0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_63aa10>);
NFS_BIND_CODE(0x00641e90,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63af20>);
NFS_DIAGNOSTIC_CODE(0x00641e90,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63af20>);
NFS_BIND_CODE(0x00641fb0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63b000>);
NFS_DIAGNOSTIC_CODE(0x00641fb0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63b000>);
NFS_BIND_CODE(0x00642360,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63b120>);
NFS_DIAGNOSTIC_CODE(0x00642360,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63b120>);
NFS_BIND_CODE(0x00642390,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_63b320>);
NFS_DIAGNOSTIC_CODE(0x00642390,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_63b320>);
NFS_BIND_CODE(0x006423c0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_63b790>);
NFS_DIAGNOSTIC_CODE(0x006423c0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_63b790>);
NFS_BIND_CODE(0x006423f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63b9e0>);
NFS_DIAGNOSTIC_CODE(0x006423f0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63b9e0>);
NFS_BIND_CODE(0x00642450,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63baf0>);
NFS_DIAGNOSTIC_CODE(0x00642450,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63baf0>);
NFS_BIND_CODE(0x00642480,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63bcc0>);
NFS_DIAGNOSTIC_CODE(0x00642480,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63bcc0>);
NFS_BIND_CODE(0x006424b0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63be40>);
NFS_DIAGNOSTIC_CODE(0x006424b0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63be40>);
NFS_BIND_CODE(0x00642600,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63bfa0>);
NFS_DIAGNOSTIC_CODE(0x00642600,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63bfa0>);
NFS_BIND_CODE(0x00642630,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63c150>);
NFS_DIAGNOSTIC_CODE(0x00642630,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63c150>);
NFS_BIND_CODE(0x00642660,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63c210>);
NFS_DIAGNOSTIC_CODE(0x00642660,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_63c210>);
NFS_BIND_CODE(0x00643a70,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_640120>);
NFS_DIAGNOSTIC_CODE(0x00643a70,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_640120>);
NFS_BIND_CODE(0x00643aa0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640250>);
NFS_DIAGNOSTIC_CODE(0x00643aa0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640250>);
NFS_BIND_CODE(0x00643ad0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640340>);
NFS_DIAGNOSTIC_CODE(0x00643ad0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640340>);
NFS_BIND_CODE(0x00643b00,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640410>);
NFS_DIAGNOSTIC_CODE(0x00643b00,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640410>);
NFS_BIND_CODE(0x00643b30,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6404c0>);
NFS_DIAGNOSTIC_CODE(0x00643b30,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6404c0>);
NFS_BIND_CODE(0x00643c60,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640550>);
NFS_DIAGNOSTIC_CODE(0x00643c60,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640550>);
NFS_BIND_CODE(0x00643c90,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6407d0>);
NFS_DIAGNOSTIC_CODE(0x00643c90,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6407d0>);
NFS_BIND_CODE(0x00643cc0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640870>);
NFS_DIAGNOSTIC_CODE(0x00643cc0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640870>);
NFS_BIND_CODE(0x00643cf0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6409a0>);
NFS_DIAGNOSTIC_CODE(0x00643cf0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_6409a0>);
NFS_BIND_CODE(0x00643d20,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640b70>);
NFS_DIAGNOSTIC_CODE(0x00643d20,
    nfs::message::DestroyAndRetire<&::nfs::init::Destruct_640b70>);
NFS_BIND_CODE(0x00643e00,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_641a30>);
NFS_DIAGNOSTIC_CODE(0x00643e00,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_641a30>);
NFS_BIND_CODE(0x00643e30,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_641e20>);
NFS_DIAGNOSTIC_CODE(0x00643e30,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_641e20>);
NFS_BIND_CODE(0x00643f50,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_641ec0>);
NFS_DIAGNOSTIC_CODE(0x00643f50,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_641ec0>);
NFS_BIND_CODE(0x00643f80,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_6424e0>);
NFS_DIAGNOSTIC_CODE(0x00643f80,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_6424e0>);
NFS_BIND_CODE(0x006447e0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_643d50>);
NFS_DIAGNOSTIC_CODE(0x006447e0,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_643d50>);
NFS_BIND_CODE(0x00644810,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_643e60>);
NFS_DIAGNOSTIC_CODE(0x00644810,
    nfs::message::DestroyAndRetire<&::nfs::message::Destroy_643e60>);
NFS_BIND_CODE(0x00646ff0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_646570>);
NFS_DIAGNOSTIC_CODE(0x00646ff0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_646570>);
NFS_BIND_CODE(0x006478a0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_647020>);
NFS_DIAGNOSTIC_CODE(0x006478a0,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_647020>);
NFS_BIND_CODE(0x00648560,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_647fa0>);
NFS_DIAGNOSTIC_CODE(0x00648560,
    nfs::message::DestroyAndRetire<&::nfs::init::Destroy_647fa0>);

namespace nfs::message {

// These event types have no derived cleanup: their destructor only resets
// the base table. Preserve the original byte flag and cursor-before-charge
// reads. Distinct entry identities remain available to the native tables.
template <unsigned Identity>
__attribute__((naked, noipa, no_icf))
static QueuedEvent* NFS_THISCALL RetireTrivialEvent(QueuedEvent*, unsigned) {
    asm volatile(
        "mov %%ecx,%%eax\n\t"
        "movl %[base],(%%ecx)\n\t"
        "testb $1,4(%%esp)\n\tje 1f\n\t"
        "mov %[cursor],%%edx\n\tmov 4(%%eax),%%ecx\n\tadd %%ecx,%%edx\n\t"
        "mov %%edx,%[cursor]\n\t1: ret $4"
        : [cursor] "+m"(*reinterpret_cast<volatile unsigned*>(::nfs::message::EventArenaRetirementAddress()))
        : [base] "i"(NFS_AT(rdata_008A66F8)) : "memory", "cc");
}

}  // namespace nfs::message

NFS_BIND_CODE(0x0062a460, nfs::message::RetireTrivialEvent<0x0062a460u>);
NFS_DIAGNOSTIC_CODE(0x0062a460, nfs::message::RetireTrivialEvent<0x0062a460u>);
NFS_BIND_CODE(0x0062a810, nfs::message::RetireTrivialEvent<0x0062a810u>);
NFS_DIAGNOSTIC_CODE(0x0062a810, nfs::message::RetireTrivialEvent<0x0062a810u>);
NFS_BIND_CODE(0x0062a870, nfs::message::RetireTrivialEvent<0x0062a870u>);
NFS_DIAGNOSTIC_CODE(0x0062a870, nfs::message::RetireTrivialEvent<0x0062a870u>);
NFS_BIND_CODE(0x0062abb0, nfs::message::RetireTrivialEvent<0x0062abb0u>);
NFS_DIAGNOSTIC_CODE(0x0062abb0, nfs::message::RetireTrivialEvent<0x0062abb0u>);
NFS_BIND_CODE(0x0062b780, nfs::message::RetireTrivialEvent<0x0062b780u>);
NFS_DIAGNOSTIC_CODE(0x0062b780, nfs::message::RetireTrivialEvent<0x0062b780u>);
NFS_BIND_CODE(0x0062b900, nfs::message::RetireTrivialEvent<0x0062b900u>);
NFS_DIAGNOSTIC_CODE(0x0062b900, nfs::message::RetireTrivialEvent<0x0062b900u>);
NFS_BIND_CODE(0x0062c440, nfs::message::RetireTrivialEvent<0x0062c440u>);
NFS_DIAGNOSTIC_CODE(0x0062c440, nfs::message::RetireTrivialEvent<0x0062c440u>);
NFS_BIND_CODE(0x0062c650, nfs::message::RetireTrivialEvent<0x0062c650u>);
NFS_DIAGNOSTIC_CODE(0x0062c650, nfs::message::RetireTrivialEvent<0x0062c650u>);
NFS_BIND_CODE(0x0062c730, nfs::message::RetireTrivialEvent<0x0062c730u>);
NFS_DIAGNOSTIC_CODE(0x0062c730, nfs::message::RetireTrivialEvent<0x0062c730u>);
NFS_BIND_CODE(0x0062cad0, nfs::message::RetireTrivialEvent<0x0062cad0u>);
NFS_DIAGNOSTIC_CODE(0x0062cad0, nfs::message::RetireTrivialEvent<0x0062cad0u>);
NFS_BIND_CODE(0x0062ce70, nfs::message::RetireTrivialEvent<0x0062ce70u>);
NFS_DIAGNOSTIC_CODE(0x0062ce70, nfs::message::RetireTrivialEvent<0x0062ce70u>);
NFS_BIND_CODE(0x0062d0d0, nfs::message::RetireTrivialEvent<0x0062d0d0u>);
NFS_DIAGNOSTIC_CODE(0x0062d0d0, nfs::message::RetireTrivialEvent<0x0062d0d0u>);
NFS_BIND_CODE(0x0062d6c0, nfs::message::RetireTrivialEvent<0x0062d6c0u>);
NFS_DIAGNOSTIC_CODE(0x0062d6c0, nfs::message::RetireTrivialEvent<0x0062d6c0u>);
NFS_BIND_CODE(0x0062da20, nfs::message::RetireTrivialEvent<0x0062da20u>);
NFS_DIAGNOSTIC_CODE(0x0062da20, nfs::message::RetireTrivialEvent<0x0062da20u>);
NFS_BIND_CODE(0x0062daf0, nfs::message::RetireTrivialEvent<0x0062daf0u>);
NFS_DIAGNOSTIC_CODE(0x0062daf0, nfs::message::RetireTrivialEvent<0x0062daf0u>);
NFS_BIND_CODE(0x0062dc40, nfs::message::RetireTrivialEvent<0x0062dc40u>);
NFS_DIAGNOSTIC_CODE(0x0062dc40, nfs::message::RetireTrivialEvent<0x0062dc40u>);
NFS_BIND_CODE(0x0062de90, nfs::message::RetireTrivialEvent<0x0062de90u>);
NFS_DIAGNOSTIC_CODE(0x0062de90, nfs::message::RetireTrivialEvent<0x0062de90u>);
NFS_BIND_CODE(0x0062dfc0, nfs::message::RetireTrivialEvent<0x0062dfc0u>);
NFS_DIAGNOSTIC_CODE(0x0062dfc0, nfs::message::RetireTrivialEvent<0x0062dfc0u>);
NFS_BIND_CODE(0x0062e1c0, nfs::message::RetireTrivialEvent<0x0062e1c0u>);
NFS_DIAGNOSTIC_CODE(0x0062e1c0, nfs::message::RetireTrivialEvent<0x0062e1c0u>);
NFS_BIND_CODE(0x0062e2f0, nfs::message::RetireTrivialEvent<0x0062e2f0u>);
NFS_DIAGNOSTIC_CODE(0x0062e2f0, nfs::message::RetireTrivialEvent<0x0062e2f0u>);
NFS_BIND_CODE(0x0062e4c0, nfs::message::RetireTrivialEvent<0x0062e4c0u>);
NFS_DIAGNOSTIC_CODE(0x0062e4c0, nfs::message::RetireTrivialEvent<0x0062e4c0u>);
NFS_BIND_CODE(0x0062e5e0, nfs::message::RetireTrivialEvent<0x0062e5e0u>);
NFS_DIAGNOSTIC_CODE(0x0062e5e0, nfs::message::RetireTrivialEvent<0x0062e5e0u>);
NFS_BIND_CODE(0x0062e810, nfs::message::RetireTrivialEvent<0x0062e810u>);
NFS_DIAGNOSTIC_CODE(0x0062e810, nfs::message::RetireTrivialEvent<0x0062e810u>);
NFS_BIND_CODE(0x0062e9c0, nfs::message::RetireTrivialEvent<0x0062e9c0u>);
NFS_DIAGNOSTIC_CODE(0x0062e9c0, nfs::message::RetireTrivialEvent<0x0062e9c0u>);
NFS_BIND_CODE(0x0062ea90, nfs::message::RetireTrivialEvent<0x0062ea90u>);
NFS_DIAGNOSTIC_CODE(0x0062ea90, nfs::message::RetireTrivialEvent<0x0062ea90u>);
NFS_BIND_CODE(0x0062eba0, nfs::message::RetireTrivialEvent<0x0062eba0u>);
NFS_DIAGNOSTIC_CODE(0x0062eba0, nfs::message::RetireTrivialEvent<0x0062eba0u>);
NFS_BIND_CODE(0x0062ec80, nfs::message::RetireTrivialEvent<0x0062ec80u>);
NFS_DIAGNOSTIC_CODE(0x0062ec80, nfs::message::RetireTrivialEvent<0x0062ec80u>);
NFS_BIND_CODE(0x0062ed80, nfs::message::RetireTrivialEvent<0x0062ed80u>);
NFS_DIAGNOSTIC_CODE(0x0062ed80, nfs::message::RetireTrivialEvent<0x0062ed80u>);
NFS_BIND_CODE(0x0062efa0, nfs::message::RetireTrivialEvent<0x0062efa0u>);
NFS_DIAGNOSTIC_CODE(0x0062efa0, nfs::message::RetireTrivialEvent<0x0062efa0u>);
NFS_BIND_CODE(0x0062f0d0, nfs::message::RetireTrivialEvent<0x0062f0d0u>);
NFS_DIAGNOSTIC_CODE(0x0062f0d0, nfs::message::RetireTrivialEvent<0x0062f0d0u>);
NFS_BIND_CODE(0x0062f940, nfs::message::RetireTrivialEvent<0x0062f940u>);
NFS_DIAGNOSTIC_CODE(0x0062f940, nfs::message::RetireTrivialEvent<0x0062f940u>);
NFS_BIND_CODE(0x0062ffb0, nfs::message::RetireTrivialEvent<0x0062ffb0u>);
NFS_DIAGNOSTIC_CODE(0x0062ffb0, nfs::message::RetireTrivialEvent<0x0062ffb0u>);
NFS_BIND_CODE(0x00630110, nfs::message::RetireTrivialEvent<0x00630110u>);
NFS_DIAGNOSTIC_CODE(0x00630110, nfs::message::RetireTrivialEvent<0x00630110u>);
NFS_BIND_CODE(0x00630cc0, nfs::message::RetireTrivialEvent<0x00630cc0u>);
NFS_DIAGNOSTIC_CODE(0x00630cc0, nfs::message::RetireTrivialEvent<0x00630cc0u>);
NFS_BIND_CODE(0x00630d60, nfs::message::RetireTrivialEvent<0x00630d60u>);
NFS_DIAGNOSTIC_CODE(0x00630d60, nfs::message::RetireTrivialEvent<0x00630d60u>);
NFS_BIND_CODE(0x00630ee0, nfs::message::RetireTrivialEvent<0x00630ee0u>);
NFS_DIAGNOSTIC_CODE(0x00630ee0, nfs::message::RetireTrivialEvent<0x00630ee0u>);
NFS_BIND_CODE(0x00631550, nfs::message::RetireTrivialEvent<0x00631550u>);
NFS_DIAGNOSTIC_CODE(0x00631550, nfs::message::RetireTrivialEvent<0x00631550u>);
NFS_BIND_CODE(0x00631f20, nfs::message::RetireTrivialEvent<0x00631f20u>);
NFS_DIAGNOSTIC_CODE(0x00631f20, nfs::message::RetireTrivialEvent<0x00631f20u>);
NFS_BIND_CODE(0x00632340, nfs::message::RetireTrivialEvent<0x00632340u>);
NFS_DIAGNOSTIC_CODE(0x00632340, nfs::message::RetireTrivialEvent<0x00632340u>);
NFS_BIND_CODE(0x00637ba0, nfs::message::RetireTrivialEvent<0x00637ba0u>);
NFS_DIAGNOSTIC_CODE(0x00637ba0, nfs::message::RetireTrivialEvent<0x00637ba0u>);
NFS_BIND_CODE(0x006389c0, nfs::message::RetireTrivialEvent<0x006389c0u>);
NFS_DIAGNOSTIC_CODE(0x006389c0, nfs::message::RetireTrivialEvent<0x006389c0u>);
NFS_BIND_CODE(0x00639060, nfs::message::RetireTrivialEvent<0x00639060u>);
NFS_DIAGNOSTIC_CODE(0x00639060, nfs::message::RetireTrivialEvent<0x00639060u>);
NFS_BIND_CODE(0x00639230, nfs::message::RetireTrivialEvent<0x00639230u>);
NFS_DIAGNOSTIC_CODE(0x00639230, nfs::message::RetireTrivialEvent<0x00639230u>);
NFS_BIND_CODE(0x006393e0, nfs::message::RetireTrivialEvent<0x006393e0u>);
NFS_DIAGNOSTIC_CODE(0x006393e0, nfs::message::RetireTrivialEvent<0x006393e0u>);
NFS_BIND_CODE(0x00639580, nfs::message::RetireTrivialEvent<0x00639580u>);
NFS_DIAGNOSTIC_CODE(0x00639580, nfs::message::RetireTrivialEvent<0x00639580u>);
NFS_BIND_CODE(0x00639760, nfs::message::RetireTrivialEvent<0x00639760u>);
NFS_DIAGNOSTIC_CODE(0x00639760, nfs::message::RetireTrivialEvent<0x00639760u>);
NFS_BIND_CODE(0x00639950, nfs::message::RetireTrivialEvent<0x00639950u>);
NFS_DIAGNOSTIC_CODE(0x00639950, nfs::message::RetireTrivialEvent<0x00639950u>);
NFS_BIND_CODE(0x00639b50, nfs::message::RetireTrivialEvent<0x00639b50u>);
NFS_DIAGNOSTIC_CODE(0x00639b50, nfs::message::RetireTrivialEvent<0x00639b50u>);
NFS_BIND_CODE(0x00639df0, nfs::message::RetireTrivialEvent<0x00639df0u>);
NFS_DIAGNOSTIC_CODE(0x00639df0, nfs::message::RetireTrivialEvent<0x00639df0u>);
NFS_BIND_CODE(0x0063a000, nfs::message::RetireTrivialEvent<0x0063a000u>);
NFS_DIAGNOSTIC_CODE(0x0063a000, nfs::message::RetireTrivialEvent<0x0063a000u>);
NFS_BIND_CODE(0x0063a200, nfs::message::RetireTrivialEvent<0x0063a200u>);
NFS_DIAGNOSTIC_CODE(0x0063a200, nfs::message::RetireTrivialEvent<0x0063a200u>);
NFS_BIND_CODE(0x0063a4a0, nfs::message::RetireTrivialEvent<0x0063a4a0u>);
NFS_DIAGNOSTIC_CODE(0x0063a4a0, nfs::message::RetireTrivialEvent<0x0063a4a0u>);
NFS_BIND_CODE(0x0063ae00, nfs::message::RetireTrivialEvent<0x0063ae00u>);
NFS_DIAGNOSTIC_CODE(0x0063ae00, nfs::message::RetireTrivialEvent<0x0063ae00u>);
NFS_BIND_CODE(0x006414f0, nfs::message::RetireTrivialEvent<0x006414f0u>);
NFS_DIAGNOSTIC_CODE(0x006414f0, nfs::message::RetireTrivialEvent<0x006414f0u>);
NFS_BIND_CODE(0x00641d10, nfs::message::RetireTrivialEvent<0x00641d10u>);
NFS_DIAGNOSTIC_CODE(0x00641d10, nfs::message::RetireTrivialEvent<0x00641d10u>);
NFS_BIND_CODE(0x006420c0, nfs::message::RetireTrivialEvent<0x006420c0u>);
NFS_DIAGNOSTIC_CODE(0x006420c0, nfs::message::RetireTrivialEvent<0x006420c0u>);
NFS_BIND_CODE(0x006422d0, nfs::message::RetireTrivialEvent<0x006422d0u>);
NFS_DIAGNOSTIC_CODE(0x006422d0, nfs::message::RetireTrivialEvent<0x006422d0u>);
