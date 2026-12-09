#if defined(__i386__)
#include "game/camera/movers/track_camera_start.h"
#include "game/camera/controllers/camera_registry.h"
#include "core/original.h"
namespace nfs::frontend { void HideEverySingleHud_57d0f0(); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*,unsigned); }
namespace nfs::camera {
namespace {
template<class T> T& At(void* owner,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(owner)+offset);}
template<class Function> Function* Slot(void* owner,unsigned offset){return At<Function*>(*static_cast<void**>(owner),offset);}
struct CandidateServices final:TrackCameraCandidateServices{
    bool Active(void* owner) override{return Slot<bool NFS_THISCALL(void*)>(owner,0x88)(owner);}
    unsigned Kind(void* owner) override{return *static_cast<unsigned*>(Slot<void* NFS_THISCALL(void*)>(owner,0x44)(owner));}
    void* Interface(void* owner) override{return nfs::stl::SortedFindValue8(At<void*>(owner,4),CodeAddress(0x403700));}
    void* Record(void* owner) override{return Slot<void* NFS_THISCALL(void*)>(owner,0x64)(owner);}
    bool RecordEnabled(void* owner) override{return At<unsigned char>(owner,0x2c)!=0;}
    void* RecordOwner(void* owner) override{return At<void*>(owner,0x1c);}
    int OwnerId(void* owner) override{return Slot<int NFS_THISCALL(void*)>(owner,0x70)(owner);}
    bool Part(void* owner,void*& part) override{using Reply=bool NFS_THISCALL(void*,void**);return CodeAt<Reply>(0x40e100)(owner,&part);}
    bool PartActive(void* owner) override{return Slot<bool NFS_THISCALL(void*)>(owner,0x14)(owner);}
    math::Calculation PartRate(void* owner) override{return Slot<math::Calculation NFS_THISCALL(void*)>(owner,0x74)(owner);}
    const float* Position(void* owner) override{return Slot<const float* NFS_THISCALL(void*)>(owner,0xc)(owner);}
};
}
TrackCameraCandidateServices& OriginalTrackCameraCandidateServices(){static CandidateServices services;return services;}
void HideTrackCameraHud(void*){frontend::HideEverySingleHud_57d0f0();}
float* TrackCameraDirectorTimer(void*,unsigned id){auto* director=CameraRegistry::FindForTargetEntry(__builtin_bit_cast(int,id));return director?reinterpret_cast<float*>(reinterpret_cast<unsigned char*>(director)+0x2b4):nullptr;}
}
#endif
#if defined(__i386__)
#include "game/camera/movers/track_camera_runtime.h"
#include "game/frontend/manager/manager.h"
namespace nfs::frontend { bool Test_525b20(unsigned char); }
namespace nfs::camera {
bool TrackCameraFrontendBlocked(void*) {return frontend::FEManager::Current()!=nullptr&&frontend::Test_525b20(1);}
}
#endif
