#include "game/audio/vehicle/precollision_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
unsigned PreCollisionSound::TypeInfo() { return NFS_AT(data_008EFB5C); }
unsigned PreCollisionSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFB60));
}
void NFS_THISCALL Reset_4dc800(void* self) {
    static_cast<PreCollisionSound*>(self)->InitializeEffect();
}
void NFS_THISCALL StartFade_4dc840(void* self, void* message) {
    static_cast<PreCollisionSound*>(self)->OnBarrier(message);
}
void NFS_THISCALL Arm_4e69b0(void* self, void* message) {
    static_cast<PreCollisionSound*>(self)->OnBarrierHit(message);
}
void NFS_THISCALL Update_4eed00(void* self) {
    static_cast<PreCollisionSound*>(self)->UpdateParameters();
}
void* NFS_THISCALL Construct_4f5e90(void* self) {
    return static_cast<PreCollisionSound*>(self)->Initialize();
}
void NFS_THISCALL Destroy_4f5f60(void* self) {
    static_cast<PreCollisionSound*>(self)->Destroy();
}
extern "C" __attribute__((noinline, used)) void* PreCollisionCreateCell(volatile unsigned& cell) {
    return PreCollisionSound::Create(cell);
}
extern "C" __attribute__((noinline, used)) void* NFS_THISCALL PreCollisionDeleteCell(
    void* self, const volatile unsigned& cell) {
    return static_cast<PreCollisionSound*>(self)->Delete(cell);
}
extern "C" __attribute__((noinline, used)) void NFS_THISCALL PreCollisionStepCell(
    void* self, volatile unsigned& cell) {
    static_cast<PreCollisionSound*>(self)->UpdateState(cell);
}
__attribute__((naked, noinline, noclone)) void* New_4f7fa0(unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\taddl $4, %%esp\n\tret"
        : : "i"(&PreCollisionCreateCell) : "memory");
}
__attribute__((naked, noinline, noclone)) void* NFS_THISCALL Delete_4f8030(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4"
        : : "i"(&PreCollisionDeleteCell) : "memory");
}
__attribute__((naked, noinline, noclone)) void NFS_THISCALL Update_4dc8e0(void*, float) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4"
        : : "i"(&PreCollisionStepCell) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004dc7e0, nfs::audio::PreCollisionSound::TypeInfo);
NFS_DIAGNOSTIC_CODE(0x004dc7e0, nfs::audio::PreCollisionSound::TypeInfo);
NFS_BIND_CODE(0x004dc7f0, nfs::audio::PreCollisionSound::TypeName);
NFS_DIAGNOSTIC_CODE(0x004dc7f0, nfs::audio::PreCollisionSound::TypeName);
NFS_BIND_CODE(0x004dc800, nfs::audio::Reset_4dc800);
NFS_DIAGNOSTIC_CODE(0x004dc800, nfs::audio::Reset_4dc800);
NFS_BIND_CODE(0x004dc840, nfs::audio::StartFade_4dc840);
NFS_DIAGNOSTIC_CODE(0x004dc840, nfs::audio::StartFade_4dc840);
NFS_BIND_CODE(0x004dc8e0, nfs::audio::Update_4dc8e0);
NFS_DIAGNOSTIC_CODE(0x004dc8e0, nfs::audio::Update_4dc8e0);
NFS_BIND_CODE(0x004e69b0, nfs::audio::Arm_4e69b0);
NFS_DIAGNOSTIC_CODE(0x004e69b0, nfs::audio::Arm_4e69b0);
NFS_BIND_CODE(0x004eed00, nfs::audio::Update_4eed00);
NFS_DIAGNOSTIC_CODE(0x004eed00, nfs::audio::Update_4eed00);
NFS_BIND_CODE(0x004f5e90, nfs::audio::Construct_4f5e90);
NFS_DIAGNOSTIC_CODE(0x004f5e90, nfs::audio::Construct_4f5e90);
NFS_BIND_CODE(0x004f5f60, nfs::audio::Destroy_4f5f60);
NFS_DIAGNOSTIC_CODE(0x004f5f60, nfs::audio::Destroy_4f5f60);
NFS_BIND_CODE(0x004f7fa0, nfs::audio::New_4f7fa0);
NFS_DIAGNOSTIC_CODE(0x004f7fa0, nfs::audio::New_4f7fa0);
NFS_BIND_CODE(0x004f8030, nfs::audio::Delete_4f8030);
NFS_DIAGNOSTIC_CODE(0x004f8030, nfs::audio::Delete_4f8030);
