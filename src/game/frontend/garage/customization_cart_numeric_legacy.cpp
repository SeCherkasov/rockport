#include "game/frontend/garage/customization_cart_numeric.h"
#if defined(__i386__)
#include "game/frontend/garage/customization_cart_detail.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/state_storage.h"
namespace nfs::frontend { namespace {
template<class T> volatile T& Global(unsigned a) { return *reinterpret_cast<volatile T*>(a); }
template<class T> volatile T& At(void*p,unsigned o) { return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p)+o); }
CarCustomizeManager* Manager() { return reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage)); }
void* Profile() { return At<void*>(NFS_OBJ(bss_0091CF90,.field_00),0x10); }
struct Legacy final:GarageCostRuntime {
unsigned char BackRoom()override { return customization_mode::IsBackRoom(); }
unsigned char CareerFlags()override { return At<unsigned char>(NFS_OBJ(bss_0091CF90,.field_00),0x12c); }
unsigned char AllowHeat()override { return Global<unsigned char>(NFS_AT(bss_009B9E8D)); }
volatile unsigned& Balance()override { return At<unsigned>(Profile(),0xb4); }
volatile float* CareerHeat()override {
 void*car=Manager()->field_4;
 void*record=CodeAt<void* NFS_THISCALL(void*,unsigned char)>(0x56f120)(static_cast<unsigned char*>(Profile())+0x414,At<unsigned char>(car,0x11));
 return record?&At<float>(record,0xc):nullptr;
}
void ReleaseCategory(unsigned key)override { CodeAt<void NFS_THISCALL(void*,unsigned)>(0x576e30)(reinterpret_cast<void*>(0x91d928),key); }
void ReleasePart(unsigned key)override { CodeAt<void NFS_THISCALL(void*,unsigned)>(0x576ce0)(reinterpret_cast<void*>(0x91d928),key); }
void CommitLevel(unsigned category,unsigned kind)override { Manager()->CommitCustomizationLevel(category,kind); }
void StorePart(GarageCostPart& p)override {
 void* const item=p.heat.installedRecord;const unsigned code=p.heat.slot;
 const unsigned char index=At<unsigned char>(Manager()->field_4,0x10);
 void* const target=CodeAt<void* NFS_THISCALL(void*,unsigned char)>(0x56f100)(static_cast<unsigned char*>(Profile())+0x414,index);
 CodeAt<void NFS_THISCALL(void*,unsigned,void*)>(0x56f270)(target,code,item);
}
void PublishPart(unsigned code,void* item)override { Manager()->PublishPart(code,item); }
void ClearCarriers()override {
 auto* const head=reinterpret_cast<SelectablePartLink*>(&Manager()->field_1b4);
 auto* node=static_cast<SelectablePartLink*>(static_cast<volatile CarCustomizeManager*>(Manager())->field_1b4);
 while(node!=head) {
  node->Unlink();
  auto* const carrier=reinterpret_cast<unsigned char*>(node)-4;
  if(carrier) customization_cart::DeleteCarrier(carrier);
  node=static_cast<SelectablePartLink*>(static_cast<volatile CarCustomizeManager*>(Manager())->field_1b4);
 }
}
void RefreshGarage()override { Manager()->RefreshGarage(); }
};
}
GarageCostRuntime& LegacyGarageCostRuntime() { static Legacy runtime;return runtime; }
} // namespace nfs::frontend
#endif
