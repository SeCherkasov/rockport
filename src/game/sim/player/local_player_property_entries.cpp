#include "game/sim/player/local_player.h"

#include "core/hook.h"

namespace nfs::sim {
// These native leaves preserve ECX, EDX and flags. Setters additionally leave
// the stored word in EAX; the byte getter leaves upper EAX unchanged.
// Physical self is the controls interface at whole-object offset 0x4c.
__attribute__((naked)) unsigned NFS_THISCALL LocalPlayer_GetFFB(void*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tret"
                 :: "i"(offsetof(LocalPlayer, feedback) - 0x4cu));
}
__attribute__((naked)) unsigned NFS_THISCALL LocalPlayer_GetSteeringDevice(void*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tret"
                 :: "i"(offsetof(LocalPlayer, steeringInput) - 0x4cu));
}
__attribute__((naked)) void NFS_THISCALL LocalPlayer_SetRenderPort(void*, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov %%eax,%c0(%%ecx)\n\tret $4"
                 :: "i"(offsetof(LocalPlayer, renderPort) - 0x4cu));
}
__attribute__((naked)) unsigned NFS_THISCALL LocalPlayer_GetRenderPort(void*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tret"
                 :: "i"(offsetof(LocalPlayer, renderPort) - 0x4cu));
}
__attribute__((naked)) unsigned NFS_THISCALL LocalPlayer_GetSettingsIndex(void*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tret"
                 :: "i"(offsetof(LocalPlayer, settingsIndex) - 0x4cu));
}
__attribute__((naked)) void NFS_THISCALL LocalPlayer_SetSettings(void*, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov %%eax,%c0(%%ecx)\n\tret $4"
                 :: "i"(offsetof(LocalPlayer, settingsIndex) - 0x4cu));
}
__attribute__((naked)) unsigned NFS_THISCALL LocalPlayer_GetHud(void*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tret"
                 :: "i"(offsetof(LocalPlayer, hud) - 0x4cu));
}
__attribute__((naked)) unsigned NFS_THISCALL LocalPlayer_GetControllerPort(void*) {
    asm volatile("mov %c0(%%ecx),%%eax\n\tret"
                 :: "i"(offsetof(LocalPlayer, controllerPort) - 0x4cu));
}
__attribute__((naked)) unsigned char NFS_THISCALL LocalPlayer_InGameBreaker(void*) {
    asm volatile("mov %c0(%%ecx),%%al\n\tret"
                 :: "i"(offsetof(LocalPlayer, gameBreakerEnabled) - 0x4cu));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006e9b60, nfs::sim::LocalPlayer_GetFFB);
NFS_DIAGNOSTIC_CODE(0x006e9b60, nfs::sim::LocalPlayer_GetFFB);
NFS_BIND_CODE(0x006e9b70, nfs::sim::LocalPlayer_GetSteeringDevice);
NFS_DIAGNOSTIC_CODE(0x006e9b70, nfs::sim::LocalPlayer_GetSteeringDevice);
NFS_BIND_CODE(0x006f8ed0, nfs::sim::LocalPlayer_SetRenderPort);
NFS_DIAGNOSTIC_CODE(0x006f8ed0, nfs::sim::LocalPlayer_SetRenderPort);
NFS_BIND_CODE(0x006f8ee0, nfs::sim::LocalPlayer_GetRenderPort);
NFS_DIAGNOSTIC_CODE(0x006f8ee0, nfs::sim::LocalPlayer_GetRenderPort);
NFS_BIND_CODE(0x006f8ef0, nfs::sim::LocalPlayer_GetSettingsIndex);
NFS_DIAGNOSTIC_CODE(0x006f8ef0, nfs::sim::LocalPlayer_GetSettingsIndex);
NFS_BIND_CODE(0x006f8f00, nfs::sim::LocalPlayer_SetSettings);
NFS_DIAGNOSTIC_CODE(0x006f8f00, nfs::sim::LocalPlayer_SetSettings);
NFS_BIND_CODE(0x006f8f10, nfs::sim::LocalPlayer_GetHud);
NFS_DIAGNOSTIC_CODE(0x006f8f10, nfs::sim::LocalPlayer_GetHud);
NFS_BIND_CODE(0x006f8f20, nfs::sim::LocalPlayer_GetControllerPort);
NFS_DIAGNOSTIC_CODE(0x006f8f20, nfs::sim::LocalPlayer_GetControllerPort);
NFS_BIND_CODE(0x006f8f50, nfs::sim::LocalPlayer_InGameBreaker);
NFS_DIAGNOSTIC_CODE(0x006f8f50, nfs::sim::LocalPlayer_InGameBreaker);
