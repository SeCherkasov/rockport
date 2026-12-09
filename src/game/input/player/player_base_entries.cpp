#include "game/input/player/player_input.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/legacy/memory.h"
#include "game/input/player/player_interface.h"
#include "game/input/player/input_player_drag.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::car {
using nfs::input::PlayerInput;
using nfs::input::PlayerControls;
using nfs::input::InputPlayerDrag;

void* NFS_THISCALL PInput_PInput(void* self, void* parameters) {
    static_cast<PlayerInput*>(self)->Initialize(parameters);
    return self;
}

void NFS_THISCALL Destroy_69ccc0(void* self) {
    static_cast<PlayerInput*>(self)->Destroy();
}

void NFS_THISCALL PInput_SetControlSteering(void* self, unsigned word) {
    static_cast<PlayerControls*>(self)->SetSteering(word);
}

void NFS_THISCALL PInput_SetControlGas(void* self, unsigned word) {
    static_cast<PlayerControls*>(self)->SetGas(word);
}

void NFS_THISCALL PInput_SetControlBrake(void* self, unsigned word) {
    static_cast<PlayerControls*>(self)->SetBrake(word);
}

void* NFS_THISCALL PInput_GetControls(void* self) {
    return static_cast<PlayerControls*>(self)->Values();
}

void NFS_THISCALL PInput_SetControlHandBrake(void* self, unsigned word) {
    static_cast<PlayerControls*>(self)->SetHandBrake(word);
}

void NFS_THISCALL PInput_SetControlSteeringVertical(void* self, unsigned word) {
    static_cast<PlayerControls*>(self)->SetSteeringVertical(word);
}

void NFS_THISCALL PInput_SetControlBanking(void* self, unsigned word) {
    static_cast<PlayerControls*>(self)->SetBanking(word);
}

long double NFS_THISCALL PInput_GetControlBanking(void* self) {
    return static_cast<PlayerControls*>(self)->Banking();
}

void NFS_THISCALL PInput_SetControlNOS(void* self, unsigned char on) {
    static_cast<PlayerControls*>(self)->SetNOS(on);
}

void NFS_THISCALL PInput_SetControlStrafeVertical(void* self, unsigned word) {
    static_cast<PlayerInput*>(self)->SetStrafeVertical(word);
}

void NFS_THISCALL PInput_SetControlStrafeHorizontal(void* self, unsigned word) {
    static_cast<PlayerInput*>(self)->SetStrafeHorizontal(word);
}

void* NFS_THISCALL Construct_6b69b0(void* self, void* parameters) {
    static_cast<InputPlayerDrag*>(self)->Initialize(parameters);
    return self;
}

}  // namespace nfs::car

namespace nfs::sweep01 {
using nfs::input::PlayerControls;

void NFS_THISCALL PInput_ClearInput(void* self) {
    static_cast<PlayerControls*>(self)->Clear();
}

}  // namespace nfs::sweep01

namespace nfs::input {

// 0x006A8840. Keep flags captured by value across destruction.
void* NFS_THISCALL PlayerInput::DeleteScalar(void* self, unsigned flags) {
    ::nfs::car::Destroy_69ccc0(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x74u, nullptr);
    }
    return self;
}

bool NFS_THISCALL PlayerControls_HasHandBrake_69cbd0(void* self) {
    return static_cast<PlayerControls*>(self)->HasHandBrake();
}

unsigned char NFS_THISCALL PlayerControls_FlagIsSet_69cc00(void* self) {
    return static_cast<PlayerControls*>(self)->FlagIsSet();
}

// Optional PInput callbacks at control table slots 14, 15 and 16.
__attribute__((naked, noipa)) bool NFS_THISCALL DefaultControlSlot14(PlayerControls*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL DefaultControlSlot15(PlayerControls*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL DefaultControlSlot16(PlayerControls*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

void* PlayerInput_CreateStamped_6a8e80(unsigned parameters) {
    return PlayerInput::CreateStamped(parameters);
}

void* NFS_THISCALL PlayerInterface_Initialize_6b55a0(void* self, void* registry) {
    static_cast<PlayerInterface*>(self)->Initialize(registry);
    return self;
}

void NFS_THISCALL PlayerInterface_Destroy_6b5570(void* self) {
    static_cast<PlayerInterface*>(self)->Destroy();
}

void* Create_6b8cc0(void* parameters) {
    return InputPlayerDrag::Create(parameters);
}


void* NFS_THISCALL DeletePlayerInput(void* self, unsigned flags) {
    return static_cast<PlayerInput*>(self)->Delete(flags);
}

template <unsigned Offset, auto Delete>
void* NFS_THISCALL DeleteFromInterface(void* face, unsigned flags) {
    return Delete(static_cast<char*>(face) - Offset, flags);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x0069cad0, nfs::car::PInput_PInput);
NFS_DIAGNOSTIC_CODE(0x0069cad0, nfs::car::PInput_PInput);
NFS_BIND_CODE(0x0069ccc0, nfs::car::Destroy_69ccc0);
NFS_DIAGNOSTIC_CODE(0x0069ccc0, nfs::car::Destroy_69ccc0);
NFS_BIND_CODE(0x006a8f30, nfs::car::Destroy_69ccc0);
NFS_DIAGNOSTIC_CODE(0x006a8f30, nfs::car::Destroy_69ccc0);
NFS_BIND_CODE(0x0068cee0, nfs::sweep01::PInput_ClearInput);
NFS_DIAGNOSTIC_CODE(0x0068cee0, nfs::sweep01::PInput_ClearInput);
NFS_BIND_CODE(0x0069cb80, nfs::car::PInput_SetControlSteering);
NFS_DIAGNOSTIC_CODE(0x0069cb80, nfs::car::PInput_SetControlSteering);
NFS_BIND_CODE(0x0069cb90, nfs::car::PInput_SetControlGas);
NFS_DIAGNOSTIC_CODE(0x0069cb90, nfs::car::PInput_SetControlGas);
NFS_BIND_CODE(0x0069cba0, nfs::car::PInput_SetControlBrake);
NFS_DIAGNOSTIC_CODE(0x0069cba0, nfs::car::PInput_SetControlBrake);
NFS_BIND_CODE(0x0069cbb0, nfs::car::PInput_GetControls);
NFS_DIAGNOSTIC_CODE(0x0069cbb0, nfs::car::PInput_GetControls);
NFS_BIND_CODE(0x0069cbc0, nfs::car::PInput_SetControlHandBrake);
NFS_DIAGNOSTIC_CODE(0x0069cbc0, nfs::car::PInput_SetControlHandBrake);
NFS_BIND_CODE(0x0069cbd0, nfs::input::PlayerControls_HasHandBrake_69cbd0);
NFS_DIAGNOSTIC_CODE(0x0069cbd0, nfs::input::PlayerControls_HasHandBrake_69cbd0);
NFS_BIND_CODE(0x0069cbf0, nfs::input::PlayerControls::SetFlag);
NFS_DIAGNOSTIC_CODE(0x0069cbf0, nfs::input::PlayerControls::SetFlag);
NFS_BIND_CODE(0x0069cc00, nfs::input::PlayerControls_FlagIsSet_69cc00);
NFS_DIAGNOSTIC_CODE(0x0069cc00, nfs::input::PlayerControls_FlagIsSet_69cc00);
NFS_BIND_CODE(0x0069cc10, nfs::car::PInput_SetControlSteeringVertical);
NFS_DIAGNOSTIC_CODE(0x0069cc10, nfs::car::PInput_SetControlSteeringVertical);
NFS_BIND_CODE(0x0069cc20, nfs::car::PInput_SetControlBanking);
NFS_DIAGNOSTIC_CODE(0x0069cc20, nfs::car::PInput_SetControlBanking);
NFS_BIND_CODE(0x0069cc30, nfs::car::PInput_GetControlBanking);
NFS_DIAGNOSTIC_CODE(0x0069cc30, nfs::car::PInput_GetControlBanking);
NFS_BIND_CODE(0x0069cc40, nfs::car::PInput_SetControlNOS);
NFS_DIAGNOSTIC_CODE(0x0069cc40, nfs::car::PInput_SetControlNOS);
NFS_BIND_CODE(0x0069cc80, nfs::car::PInput_SetControlStrafeVertical);
NFS_DIAGNOSTIC_CODE(0x0069cc80, nfs::car::PInput_SetControlStrafeVertical);
NFS_BIND_CODE(0x0069cc90, nfs::car::PInput_SetControlStrafeHorizontal);
NFS_DIAGNOSTIC_CODE(0x0069cc90, nfs::car::PInput_SetControlStrafeHorizontal);
NFS_BIND_CODE(0x006a8e80, nfs::input::PlayerInput_CreateStamped_6a8e80);
NFS_DIAGNOSTIC_CODE(0x006a8e80, nfs::input::PlayerInput_CreateStamped_6a8e80);
NFS_BIND_CODE(0x006a8f00, nfs::input::DeletePlayerInput);
NFS_DIAGNOSTIC_CODE(0x006a8f00, nfs::input::DeletePlayerInput);
NFS_BIND_CODE(0x006b55a0, nfs::input::PlayerInterface_Initialize_6b55a0);
NFS_DIAGNOSTIC_CODE(0x006b55a0, nfs::input::PlayerInterface_Initialize_6b55a0);
NFS_BIND_CODE(0x006b5570, nfs::input::PlayerInterface_Destroy_6b5570);
NFS_DIAGNOSTIC_CODE(0x006b5570, nfs::input::PlayerInterface_Destroy_6b5570);
NFS_BIND_CODE(0x006b69b0, nfs::car::Construct_6b69b0);
NFS_DIAGNOSTIC_CODE(0x006b69b0, nfs::car::Construct_6b69b0);
NFS_BIND_CODE(0x006b8cc0, nfs::input::Create_6b8cc0);
NFS_DIAGNOSTIC_CODE(0x006b8cc0, nfs::input::Create_6b8cc0);

NFS_BIND_CODE(0x006a8840, nfs::input::PlayerInput::DeleteScalar);
NFS_DIAGNOSTIC_CODE(0x006a8840, nfs::input::PlayerInput::DeleteScalar);

NFS_BIND_CODE(0x0069cca0, nfs::input::DeleteFromInterface<0x08u, &nfs::input::PlayerInput::DeleteScalar>);
NFS_DIAGNOSTIC_CODE(0x0069cca0, nfs::input::DeleteFromInterface<0x08u, &nfs::input::PlayerInput::DeleteScalar>);
NFS_BIND_CODE(0x0069ccb0, nfs::input::DeleteFromInterface<0x48u, &nfs::input::PlayerInput::DeleteScalar>);
NFS_DIAGNOSTIC_CODE(0x0069ccb0, nfs::input::DeleteFromInterface<0x48u, &nfs::input::PlayerInput::DeleteScalar>);
NFS_BIND_CODE(0x0069d070, nfs::input::DeleteFromInterface<0x08u, &nfs::input::DeletePlayerInput>);
NFS_DIAGNOSTIC_CODE(0x0069d070, nfs::input::DeleteFromInterface<0x08u, &nfs::input::DeletePlayerInput>);
NFS_BIND_CODE(0x0069d080, nfs::input::DeleteFromInterface<0x48u, &nfs::input::DeletePlayerInput>);
NFS_DIAGNOSTIC_CODE(0x0069d080, nfs::input::DeleteFromInterface<0x48u, &nfs::input::DeletePlayerInput>);

NFS_BIND_CODE(0x006b5600,
    nfs::memory::DeleteOwnedStorage<0x006b5600, &nfs::input::PlayerInterface_Destroy_6b5570>);
NFS_DIAGNOSTIC_CODE(0x006b5600,
    nfs::memory::DeleteOwnedStorage<0x006b5600, &nfs::input::PlayerInterface_Destroy_6b5570>);

NFS_BIND_CODE(0x0069cc50, nfs::input::DefaultControlSlot14);
NFS_DIAGNOSTIC_CODE(0x0069cc50, nfs::input::DefaultControlSlot14);

NFS_BIND_CODE(0x0069cc60, nfs::input::DefaultControlSlot15);
NFS_DIAGNOSTIC_CODE(0x0069cc60, nfs::input::DefaultControlSlot15);

NFS_BIND_CODE(0x0069cc70, nfs::input::DefaultControlSlot16);
NFS_DIAGNOSTIC_CODE(0x0069cc70, nfs::input::DefaultControlSlot16);
