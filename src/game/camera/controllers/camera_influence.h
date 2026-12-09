#pragma once
#include "game/math/calculation.h"
namespace nfs::camera {
struct CubicCameraMover;
struct CameraInfluenceEntry;
struct CameraInfluenceVolume;
struct CameraInfluenceGeometry;
struct CameraInfluenceSubject;
class CameraEnclosureOwners {
public:
    virtual CameraInfluenceEntry* const* Entries() = 0;
    virtual unsigned Count() = 0;
    virtual bool Enabled(CameraInfluenceEntry*) = 0;
    virtual bool Excluded(CameraInfluenceEntry*) = 0;
    virtual CameraInfluenceVolume* Volume(CameraInfluenceEntry*) = 0;
    virtual const void* Token(CameraInfluenceVolume*) = 0;
    virtual const void* HeldToken(const void* observer) = 0;
    virtual CameraInfluenceGeometry* Geometry(CameraInfluenceVolume*) = 0;
    virtual const float* Place(CameraInfluenceEntry*) = 0;
    virtual void Extents(CameraInfluenceGeometry*, float*) = 0;
    virtual void Matrix(CameraInfluenceGeometry*, float*) = 0;
    virtual void Direction(CameraInfluenceGeometry*, float*) = 0;
    virtual math::Calculation Radius(CameraInfluenceGeometry*) = 0;
    virtual ~CameraEnclosureOwners() = default;
};
struct CameraEnclosureContext { CameraEnclosureOwners& owners; };
struct __attribute__((may_alias)) CameraNearbyNode {
    CameraNearbyNode* next;
    CameraNearbyNode* previous;
    CameraInfluenceSubject* subject;
};
class CameraNearbyOwners {
public:
    virtual CameraNearbyNode* Sentinel() = 0;
    virtual void Placement(CameraInfluenceSubject*, float*) = 0;
    virtual void Aim(CameraInfluenceSubject*, float*) = 0;
    virtual ~CameraNearbyOwners() = default;
};
struct CameraNearbyPullContext {
    CameraNearbyOwners& owners;
    volatile unsigned& visited;
    float* total;
};
bool CameraEntryEncloses(CubicCameraMover&, const CameraEnclosureContext&);
float* AccumulateCameraNearbyPull(CameraNearbyPullContext&, const float* point, const float* direction);
#if defined(__i386__)
CameraEnclosureContext OriginalCameraEnclosureContext();
CameraNearbyPullContext OriginalCameraNearbyPullContext();
#endif
}
