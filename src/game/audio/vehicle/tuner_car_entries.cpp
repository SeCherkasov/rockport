#include "game/audio/vehicle/tuner_car.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
__attribute__((naked, noipa))
TunerCar* NFS_THISCALL DeleteTunerCarEntry(TunerCar*, unsigned) {
    // The destructor can call out before the original tests this stack byte.
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[destroy]\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 :: [destroy] "i"(&TunerCar::Delete) : "memory", "cc");
}
}  // namespace

void* NFS_THISCALL EAXTunerCar_EAXTunerCar(void* self) {
    return static_cast<TunerCar*>(self)->Initialize();
}
void* MakeEAXCar_4b9e60(int variant) {
    return TunerCar::Create(variant);
}
int NFS_THISCALL EAXTunerCar_SFXMessage(void* self, unsigned message, unsigned value,
                                     unsigned extra) {
    return static_cast<TunerCar*>(self)->HandleMessage(message, value, extra);
}
void NFS_THISCALL Update_4afd00(void* self, unsigned word) {
    static_cast<TunerCar*>(self)->Update(word);
}
int NFS_THISCALL ClearCc_4afce0(void* self) {
    return static_cast<TunerCar*>(self)->ResetUnkCC();
}
}  // namespace nfs::audio

namespace nfs::sweep24 {
void NFS_THISCALL ReadAnchoredPair_4b9fe0(void* self) {
    static_cast<audio::TunerCar*>(self)->ReadAnchoredPair();
}
}  // namespace nfs::sweep24


NFS_BIND_CODE(0x004afb90, nfs::audio::EAXTunerCar_EAXTunerCar);
NFS_DIAGNOSTIC_CODE(0x004afb90, nfs::audio::EAXTunerCar_EAXTunerCar);
NFS_BIND_CODE(0x004b9fb0, nfs::audio::DeleteTunerCarEntry);
NFS_DIAGNOSTIC_CODE(0x004b9fb0, nfs::audio::DeleteTunerCarEntry);
NFS_BIND_CODE(0x004b9e60, nfs::audio::MakeEAXCar_4b9e60);
NFS_DIAGNOSTIC_CODE(0x004b9e60, nfs::audio::MakeEAXCar_4b9e60);
NFS_BIND_CODE(0x004afc60, nfs::audio::EAXTunerCar_SFXMessage);
NFS_DIAGNOSTIC_CODE(0x004afc60, nfs::audio::EAXTunerCar_SFXMessage);
NFS_BIND_CODE(0x004afd00, nfs::audio::Update_4afd00);
NFS_DIAGNOSTIC_CODE(0x004afd00, nfs::audio::Update_4afd00);
NFS_BIND_CODE(0x004b9fe0, nfs::sweep24::ReadAnchoredPair_4b9fe0);
NFS_DIAGNOSTIC_CODE(0x004b9fe0, nfs::sweep24::ReadAnchoredPair_4b9fe0);
NFS_BIND_CODE(0x004afce0, nfs::audio::ClearCc_4afce0);
NFS_DIAGNOSTIC_CODE(0x004afce0, nfs::audio::ClearCc_4afce0);
