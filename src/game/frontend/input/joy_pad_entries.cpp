#include "game/frontend/input/joy_pad.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::frontend {
int NFS_THISCALL Any_5ae8d0(void* self) {
    return static_cast<FEJoyPad*>(self)->HasInput();
}

void NFS_THISCALL Reset_5ae8e0Body(void* self) {
    static_cast<FEJoyPad*>(self)->Reset();
}

NFS_KEEP_EDX_THISCALL_R(0, void, FEJoyPad_Reset, (void*), Reset_5ae8e0Body)

void NFS_THISCALL Advance_5ae960(void* self, unsigned mask, unsigned step) {
    static_cast<FEJoyPad*>(self)->Advance(mask, step);
}

int NFS_THISCALL Pressed_5ae9b0(void* self, unsigned mask) {
    return static_cast<FEJoyPad*>(self)->WasPressed(mask);
}

int NFS_THISCALL Held_5ae9e0(void* self, unsigned mask) {
    return static_cast<FEJoyPad*>(self)->IsHeld(mask);
}

int NFS_THISCALL Released_5aea90(void* self, unsigned mask) {
    return static_cast<FEJoyPad*>(self)->WasReleased(mask);
}

unsigned NFS_THISCALL Smallest_5aea10(void* self, unsigned mask) {
    return static_cast<FEJoyPad*>(self)->SmallestCounter(mask);
}

void NFS_THISCALL Decay_5aeac0(void* self, unsigned mask, unsigned amount) {
    static_cast<FEJoyPad*>(self)->DecayCounters(mask, amount);
}

void* NFS_THISCALL Reset_5b54c0(void* self) {
    static_cast<FEJoyPad*>(self)->Reset();
    return self;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ae8d0, nfs::frontend::Any_5ae8d0);
NFS_DIAGNOSTIC_CODE(0x005ae8d0, nfs::frontend::Any_5ae8d0);
NFS_BIND_CODE(0x005ae8e0, nfs::frontend::FEJoyPad_Reset);
NFS_DIAGNOSTIC_CODE(0x005ae8e0, nfs::frontend::FEJoyPad_Reset);
NFS_BIND_CODE(0x005ae960, nfs::frontend::Advance_5ae960);
NFS_DIAGNOSTIC_CODE(0x005ae960, nfs::frontend::Advance_5ae960);
NFS_BIND_CODE(0x005ae9b0, nfs::frontend::Pressed_5ae9b0);
NFS_DIAGNOSTIC_CODE(0x005ae9b0, nfs::frontend::Pressed_5ae9b0);
NFS_BIND_CODE(0x005ae9e0, nfs::frontend::Held_5ae9e0);
NFS_DIAGNOSTIC_CODE(0x005ae9e0, nfs::frontend::Held_5ae9e0);
NFS_BIND_CODE(0x005aea90, nfs::frontend::Released_5aea90);
NFS_DIAGNOSTIC_CODE(0x005aea90, nfs::frontend::Released_5aea90);
NFS_BIND_CODE(0x005aea10, nfs::frontend::Smallest_5aea10);
NFS_DIAGNOSTIC_CODE(0x005aea10, nfs::frontend::Smallest_5aea10);
NFS_BIND_CODE(0x005aeac0, nfs::frontend::Decay_5aeac0);
NFS_DIAGNOSTIC_CODE(0x005aeac0, nfs::frontend::Decay_5aeac0);
NFS_BIND_CODE(0x005b54c0, nfs::frontend::Reset_5b54c0);
NFS_DIAGNOSTIC_CODE(0x005b54c0, nfs::frontend::Reset_5b54c0);
