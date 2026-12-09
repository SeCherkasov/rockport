#include "game/frontend/garage/main_screen_numeric.h"
#if defined(__i386__)
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/manager/resources.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend { namespace {
template<class T> volatile T& Global(unsigned a) { return *reinterpret_cast<volatile T*>(a); }
template<class T> volatile T& At(void*p,unsigned n) { return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p)+n); }
struct Legacy final:GarageMainRuntime {
void RefreshPendingCar(void*p)override {
 auto*const screen=static_cast<volatile GarageMainScreen*>(p);
 if(screen->unk_54) return;
 auto*car=screen->previewCar;
 if(!At<unsigned char>(car,0x62c)) return;
 At<unsigned char>(car,0x62c)=0;
 car=screen->previewCar;screen->unk_54=1;
 if(!At<unsigned char>(car,0x621))return;
 const unsigned rigAddress=reinterpret_cast<unsigned>(car)+0x310u;
 if(!rigAddress)return;
 FrontEndRenderingCar::ReinitializeFrom(static_cast<FrontEndRenderingCar*>(screen->unk_34),reinterpret_cast<void*>(rigAddress));
 At<unsigned>(screen->unk_34,0x574)=1;
 ScreenEventQueue::QueueWithDefaultCommand(reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)),0x913fa282u,nullptr,0);
}
void DrainInputAxes(void*p)override { static_cast<GarageMainScreen*>(p)->DrainInputAxes(); }
bool CollectionKeys(int variant,unsigned& selected,unsigned&base)override {
 auto*const head=CodeAt<void* NFS_THISCALL(void*)>(0x516ac0)(NFS_OBJ(publishedFrontendController));
 if(!head)return false;
 selected=attrib::CollectionHandle::FrontendScreenCollectionKey(At<const char*>(head,0xc),variant);
 base=attrib::CollectionHandle::FrontendBaseCollectionKey(selected);
 return true;
}
void Acquire(unsigned key,GarageCameraLease& lease)override {
 static_assert(sizeof(lease.owner)==sizeof(attrib::CollectionHandle));
 auto*handle=reinterpret_cast<attrib::CollectionHandle*>(lease.owner);
 CodeAt<void* NFS_THISCALL(void*,unsigned,unsigned,unsigned)>(0x51e1a0)(handle,key,0,0);
 lease.record=reinterpret_cast<const volatile GarageCameraRecord*>(static_cast<volatile attrib::CollectionHandle*>(handle)->base);
}
void Release(GarageCameraLease& lease)override { attrib::HandleRelease(reinterpret_cast<attrib::CollectionHandle*>(lease.owner)); }
void NotifyPreviewFrame()override {
 void*const listener=NFS_OBJ(bss_00919650,.field_64);
 if(listener) CodeAt<void NFS_THISCALL(void*,unsigned,unsigned,unsigned,unsigned,unsigned)>(0x72a990)(listener,4,NFS_OBJ(bss_009B9E60),0,0,0);
}
void ReloadResources(void*p)override { FrontendResources::ReloadIfPlatformChanged(p); }
};
}
GarageMainRuntime& LegacyGarageMainRuntime() { static Legacy runtime;return runtime; }
} // namespace nfs::frontend
#endif
