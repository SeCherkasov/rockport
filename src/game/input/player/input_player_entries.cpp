#include "game/input/player/input_player.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::car {

void NFS_THISCALL ResetInput_68cf90(void* self) {
    input::InputPlayer::FromControls(self)->ResetControls();
}

void NFS_THISCALL BlockInput_68d050(void* self, unsigned char blocked) {
    input::InputPlayer::FromPlayerInterface(self)->SetBlocked(blocked);
}

bool NFS_THISCALL IsAutomaticShift_68d090(void* self) {
    return input::InputPlayer::FromControls(self)->IsAutomaticShift();
}

void NFS_THISCALL Nudge_69cd70(void* self, float throttle, float brake) {
    static_cast<input::InputPlayer*>(self)->ApplyBrakeAssist(
        reinterpret_cast<const unsigned&>(throttle),
        reinterpret_cast<const unsigned&>(brake));
}

void NFS_THISCALL Switch_69cef0(void* self, float throttle, float brake) {
    static_cast<input::InputPlayer*>(self)->ApplyDirectionAssist(
        reinterpret_cast<const unsigned&>(throttle),
        reinterpret_cast<const unsigned&>(brake));
}

unsigned char NFS_THISCALL InputPlayer_IsBlocked(void* self) {
    return input::InputPlayer::FromPlayerInterface(self)->IsBlocked();
}

unsigned NFS_THISCALL InputPlayer_HasAuxiliaryControl_6b6890(void* self) {
    return input::InputPlayer::FromControls(self)->HasAuxiliaryControl();
}

unsigned NFS_THISCALL InputPlayer_HasSecondaryControl_6b68b0(void* self) {
    return input::InputPlayer::FromControls(self)->HasSecondaryControl();
}

void NFS_THISCALL Destroy_6b6910(void* self) {
    static_cast<input::InputPlayer*>(self)->Destroy();
}

}  // namespace nfs::car

namespace nfs::input {

void NFS_THISCALL Simulate_68cfe0(void* self, unsigned /*unused*/) {
    static_cast<InputPlayer*>(self)->Simulate();
}

bool NFS_THISCALL InputPlayer_DoShifting(void* self, int direction) {
    return static_cast<InputPlayer*>(self)->ShiftBy(direction);
}

void NFS_THISCALL FetchInput_6a8870(void* self) {
    InputPlayer::FromPlayerInterface(self)->FetchInput();
}

void* NFS_THISCALL Construct_6b6790(void* self, void* parameters) {
    static_cast<InputPlayer*>(self)->Initialize(parameters);
    return self;
}

void NFS_THISCALL ClearInput_6b6900(void* self) {
    InputPlayer::FromPlayerInterface(self)->ResetControls();
}

void* CreateInputPlayer_6b8c20(unsigned parameters) {
    return InputPlayer::Create(parameters);
}

namespace {

__attribute__((force_align_arg_pointer, noipa))
InputPlayer* DeleteInputPlayerStorage(InputPlayer* player, const unsigned* flags) {
    return player->Delete(*flags);
}

template <unsigned Offset>
__attribute__((naked, noipa))
InputPlayer* NFS_THISCALL DeleteInputPlayerInterface(void*, unsigned) {
    asm volatile("sub %0,%%ecx\n\tjmp %P1"
        : : "i"(Offset), "i"(&InputPlayer::DeleteEntry));
}

}  // namespace

InputPlayer* NFS_THISCALL InputPlayer::DeleteEntry(InputPlayer*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteInputPlayerStorage) : "memory");
}

}  // namespace nfs::input

NFS_BIND_CODE(0x0068cf90, nfs::car::ResetInput_68cf90);
NFS_DIAGNOSTIC_CODE(0x0068cf90, nfs::car::ResetInput_68cf90);
NFS_BIND_CODE(0x0068cfe0, nfs::input::Simulate_68cfe0);
NFS_DIAGNOSTIC_CODE(0x0068cfe0, nfs::input::Simulate_68cfe0);
NFS_BIND_CODE(0x0068d050, nfs::car::BlockInput_68d050);
NFS_DIAGNOSTIC_CODE(0x0068d050, nfs::car::BlockInput_68d050);
NFS_BIND_CODE(0x0068d090, nfs::car::IsAutomaticShift_68d090);
NFS_DIAGNOSTIC_CODE(0x0068d090, nfs::car::IsAutomaticShift_68d090);
NFS_BIND_CODE(0x0069cd70, nfs::car::Nudge_69cd70);
NFS_DIAGNOSTIC_CODE(0x0069cd70, nfs::car::Nudge_69cd70);
NFS_BIND_CODE(0x0069ce20, nfs::input::InputPlayer_DoShifting);
NFS_DIAGNOSTIC_CODE(0x0069ce20, nfs::input::InputPlayer_DoShifting);
NFS_BIND_CODE(0x0069cef0, nfs::car::Switch_69cef0);
NFS_DIAGNOSTIC_CODE(0x0069cef0, nfs::car::Switch_69cef0);
NFS_BIND_CODE(0x006a8870, nfs::input::FetchInput_6a8870);
NFS_DIAGNOSTIC_CODE(0x006a8870, nfs::input::FetchInput_6a8870);
NFS_BIND_CODE(0x006a8e70, nfs::input::FetchInput_6a8870);
NFS_DIAGNOSTIC_CODE(0x006a8e70, nfs::input::FetchInput_6a8870);
NFS_BIND_CODE(0x006b6790, nfs::input::Construct_6b6790);
NFS_DIAGNOSTIC_CODE(0x006b6790, nfs::input::Construct_6b6790);
NFS_BIND_CODE(0x006b6880, nfs::car::InputPlayer_IsBlocked);
NFS_DIAGNOSTIC_CODE(0x006b6880, nfs::car::InputPlayer_IsBlocked);
NFS_BIND_CODE(0x006b6890, nfs::car::InputPlayer_HasAuxiliaryControl_6b6890);
NFS_DIAGNOSTIC_CODE(0x006b6890, nfs::car::InputPlayer_HasAuxiliaryControl_6b6890);
NFS_BIND_CODE(0x006b68b0, nfs::car::InputPlayer_HasSecondaryControl_6b68b0);
NFS_DIAGNOSTIC_CODE(0x006b68b0, nfs::car::InputPlayer_HasSecondaryControl_6b68b0);
NFS_BIND_CODE(0x006b6900, nfs::input::ClearInput_6b6900);
NFS_DIAGNOSTIC_CODE(0x006b6900, nfs::input::ClearInput_6b6900);
NFS_BIND_CODE(0x006b6910, nfs::car::Destroy_6b6910);
NFS_DIAGNOSTIC_CODE(0x006b6910, nfs::car::Destroy_6b6910);
NFS_BIND_CODE(0x006b8c20, nfs::input::CreateInputPlayer_6b8c20);
NFS_DIAGNOSTIC_CODE(0x006b8c20, nfs::input::CreateInputPlayer_6b8c20);
NFS_BIND_CODE(0x006b8c90, nfs::input::InputPlayer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b8c90, nfs::input::InputPlayer::DeleteEntry);
NFS_BIND_CODE(0x006b8d50, nfs::input::InputPlayer::DeleteEntry);
NFS_BIND_CODE(0x006b68d0, nfs::input::DeleteInputPlayerInterface<0x08>);
NFS_DIAGNOSTIC_CODE(0x006b68d0, nfs::input::DeleteInputPlayerInterface<0x08>);
NFS_BIND_CODE(0x006b68e0, nfs::input::DeleteInputPlayerInterface<0x48>);
NFS_DIAGNOSTIC_CODE(0x006b68e0, nfs::input::DeleteInputPlayerInterface<0x48>);
NFS_BIND_CODE(0x006b68f0, nfs::input::DeleteInputPlayerInterface<0x74>);
NFS_DIAGNOSTIC_CODE(0x006b68f0, nfs::input::DeleteInputPlayerInterface<0x74>);
NFS_BIND_CODE(0x006b69e0, nfs::input::DeleteInputPlayerInterface<0x08>);
NFS_BIND_CODE(0x006b69f0, nfs::input::DeleteInputPlayerInterface<0x48>);
NFS_BIND_CODE(0x006b6a00, nfs::input::DeleteInputPlayerInterface<0x74>);
