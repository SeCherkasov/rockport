#include "game/camera/controllers/camera_influence.h"
#if defined(__i386__)
#include "game/camera/controllers/camera_registry_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/math/original_data/objects.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
namespace nfs::camera {
namespace {
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(object)+offset);
}
template<class Function, class Object> Function Slot(Object* object, unsigned offset) {
    return At<Function>(At<void*>(object,0),offset);
}
struct EnclosureOwners final : CameraEnclosureOwners {
    CameraInfluenceEntry* const* Entries() override {
        return *reinterpret_cast<CameraInfluenceEntry* const* volatile*>(sim::ObjectIndexStorage::Address(sim::ObjectIndexStorage::WordsOffset(9)));
    }
    unsigned Count() override {
        return *reinterpret_cast<volatile unsigned*>(sim::ObjectIndexStorage::Address(sim::ObjectIndexStorage::CountOffset(9)));
    }
    bool Enabled(CameraInfluenceEntry* entry) override {
        return Slot<bool NFS_THISCALL(*)(void*)>(entry,0x88)(entry);
    }
    bool Excluded(CameraInfluenceEntry* entry) override {
        return Slot<bool NFS_THISCALL(*)(void*)>(entry,0x5c)(entry);
    }
    CameraInfluenceVolume* Volume(CameraInfluenceEntry* entry) override {
        return Slot<CameraInfluenceVolume* NFS_THISCALL(*)(void*)>(entry,4)(entry);
    }
    const void* Token(CameraInfluenceVolume* volume) override {
        return Slot<const void* NFS_THISCALL(*)(void*)>(volume,0x70)(volume);
    }
    const void* HeldToken(const void* observer) override {
        return At<const void*>(const_cast<void*>(observer),0x94);
    }
    CameraInfluenceGeometry* Geometry(CameraInfluenceVolume* volume) override {
        return Slot<CameraInfluenceGeometry* NFS_THISCALL(*)(void*)>(volume,0x54)(volume);
    }
    const float* Place(CameraInfluenceEntry* entry) override {
        return Slot<const float* NFS_THISCALL(*)(void*)>(entry,0xc)(entry);
    }
    void Extents(CameraInfluenceGeometry* geometry,float* result) override {
        Slot<void NFS_THISCALL(*)(void*,float*)>(geometry,0x48)(geometry,result);
    }
    void Matrix(CameraInfluenceGeometry* geometry,float* result) override {
        Slot<void NFS_THISCALL(*)(void*,float*)>(geometry,0x40)(geometry,result);
    }
    void Direction(CameraInfluenceGeometry* geometry,float* result) override {
        Slot<void NFS_THISCALL(*)(void*,float*)>(geometry,0x34)(geometry,result);
    }
    math::Calculation Radius(CameraInfluenceGeometry* geometry) override {
        return Slot<math::Calculation NFS_THISCALL(*)(void*)>(geometry,0x14)(geometry);
    }
};
struct NearbyOwners final : CameraNearbyOwners {
    CameraNearbyNode* Sentinel() override {
        return static_cast<CameraNearbyNode*>(CameraMembershipListSlot()->sentinel);
    }
    void Placement(CameraInfluenceSubject* subject,float* result) override {
        Slot<void NFS_THISCALL(*)(void*,float*)>(subject,4)(subject,result);
    }
    void Aim(CameraInfluenceSubject* subject,float* result) override {
        Slot<void NFS_THISCALL(*)(void*,float*)>(subject,8)(subject,result);
    }
};
EnclosureOwners enclosureOwners;
NearbyOwners nearbyOwners;
static_assert(sizeof(CameraNearbyNode)==0xc);
static_assert(__builtin_offsetof(CameraNearbyNode,subject)==8);
}
CameraEnclosureContext OriginalCameraEnclosureContext() { return {enclosureOwners}; }
CameraNearbyPullContext OriginalCameraNearbyPullContext() {
    return {nearbyOwners,*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00911280)),
        reinterpret_cast<float*>(NFS_AT(bss_00911270))};
}
}
#endif
