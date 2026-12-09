#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/eax_car_factory_descriptor.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
__attribute__((naked, noipa)) unsigned char NFS_THISCALL EaxCarDefaultSlot15(const EaxCar*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

void* NFS_THISCALL Construct_4eb610(void* self) {
    return static_cast<EaxCar*>(self)->Initialize();
}
void NFS_THISCALL Destroy_4eb720(void* self) {
    static_cast<EaxCar*>(self)->Destroy();
}
void* NFS_THISCALL Delete_4f2740(void* self, unsigned flags) {
    return static_cast<EaxCar*>(self)->Delete(flags);
}
void* CreateCar_4f26d0() {
    return EaxCar::Create();
}

constinit EaxCarFactoryDescriptor eaxCarFactoryDescriptor{
    {0x0000, 0x02, 0x00}, ::nfs::copy::rdata_008983CC.field_00, nullptr, &CreateCar_4f26d0,
};

EaxCarFactoryDescriptor& GetEaxCarFactoryDescriptor() {
    return eaxCarFactoryDescriptor;
}

void NFS_THISCALL EAXCar_Attach(void* self, void* record) {
    static_cast<EaxCar*>(self)->Attach(static_cast<VehicleSoundState*>(record));
}
void NFS_THISCALL Reset_4f4ac0(void* self, unsigned mask) {
    static_cast<EaxCar*>(self)->Reset(mask);
}
void NFS_THISCALL Refresh_4e52a0(void* self, void* stepWord) {
    static_cast<EaxCar*>(self)->Update(stepWord);
}
void NFS_THISCALL VisitAll_4e5280(void* self) {
    static_cast<EaxCar*>(self)->UpdateControls();
}
int NFS_THISCALL SfxMessage_4d5c70(void*, int message, unsigned first, unsigned second) {
    return EaxCar::HandleMessage(message, first, second);
}
}  // namespace nfs::audio

namespace nfs::shape20 {
template <unsigned Field, unsigned Target>
void NFS_THISCALL ClearFieldThenTail(void* self);
template <>
__attribute__((naked, noipa))
void NFS_THISCALL ClearFieldThenTail<0x34u, 0x4f4af0u>(void*) {
    asm volatile("jmp %P[detach]" :: [detach] "i"(&audio::EaxCar::Detach) : "memory");
}
}  // namespace nfs::shape20


NFS_BIND_CODE(0x004eb610, nfs::audio::Construct_4eb610);
NFS_DIAGNOSTIC_CODE(0x004eb610, nfs::audio::Construct_4eb610);
NFS_BIND_CODE(0x004eb720, nfs::audio::Destroy_4eb720);
NFS_DIAGNOSTIC_CODE(0x004eb720, nfs::audio::Destroy_4eb720);
NFS_BIND_CODE(0x004f2740, nfs::audio::Delete_4f2740);
NFS_DIAGNOSTIC_CODE(0x004f2740, nfs::audio::Delete_4f2740);
NFS_BIND_CODE(0x004f26d0, nfs::audio::CreateCar_4f26d0);
NFS_DIAGNOSTIC_CODE(0x004f26d0, nfs::audio::CreateCar_4f26d0);
NFS_BIND_CODE(0x004e4fd0, nfs::audio::EAXCar_Attach);
NFS_DIAGNOSTIC_CODE(0x004e4fd0, nfs::audio::EAXCar_Attach);
NFS_BIND_CODE(0x004f4ac0, nfs::audio::Reset_4f4ac0);
NFS_DIAGNOSTIC_CODE(0x004f4ac0, nfs::audio::Reset_4f4ac0);
NFS_BIND_CODE(0x004e52a0, nfs::audio::Refresh_4e52a0);
NFS_DIAGNOSTIC_CODE(0x004e52a0, nfs::audio::Refresh_4e52a0);
NFS_BIND_CODE(0x004e5280, nfs::audio::VisitAll_4e5280);
NFS_DIAGNOSTIC_CODE(0x004e5280, nfs::audio::VisitAll_4e5280);
NFS_BIND_CODE(0x004f51d0, nfs::shape20::ClearFieldThenTail<0x34u, 0x4f4af0u>);
NFS_DIAGNOSTIC_CODE(0x004f51d0, nfs::shape20::ClearFieldThenTail<0x34u, 0x4f4af0u>);
NFS_BIND_CODE(0x004d5c70, nfs::audio::SfxMessage_4d5c70);
NFS_DIAGNOSTIC_CODE(0x004d5c70, nfs::audio::SfxMessage_4d5c70);

NFS_BIND_CODE(0x004afc00, nfs::audio::EaxCarDefaultSlot15);
NFS_DIAGNOSTIC_CODE(0x004afc00, nfs::audio::EaxCarDefaultSlot15);
