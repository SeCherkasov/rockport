#include "game/anim/directory/control_scenarios.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {

void InitScenarios_44d2b0(void** scenarios) {
    reinterpret_cast<ControlScenarios*>(scenarios)->Initialize();
}

void CleanScenarios_447cc0(void** scenarios) {
    reinterpret_cast<ControlScenarios*>(scenarios)->Clear();
}

static void* InitializeGenericScenario(GenericNISControlScenario* scenario) {
    return scenario->Initialize();
}

// The original constructor leaves both ECX and EDX intact and returns self.
__attribute__((naked)) void* NFS_THISCALL InitializeGenericNISScenario(void*) {
    asm volatile("push %%edx; push %%ecx; push %%ecx; call %P0; add $4,%%esp; pop %%ecx; pop %%edx; ret"
                 :: "i"(&InitializeGenericScenario));
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044d2b0, nfs::anim::InitScenarios_44d2b0);
NFS_DIAGNOSTIC_CODE(0x0044d2b0, nfs::anim::InitScenarios_44d2b0);
NFS_BIND_CODE(0x00447cc0, nfs::anim::CleanScenarios_447cc0);
NFS_DIAGNOSTIC_CODE(0x00447cc0, nfs::anim::CleanScenarios_447cc0);
NFS_BIND_CODE(0x0044b9c0, nfs::anim::InitializeGenericNISScenario);
NFS_DIAGNOSTIC_CODE(0x0044b9c0, nfs::anim::InitializeGenericNISScenario);
