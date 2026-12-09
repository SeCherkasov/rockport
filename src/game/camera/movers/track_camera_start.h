#pragma once
#include "game/camera/movers/track_camera_mover.h"
#include "game/camera/views/frame_publication.h"
#include "game/world/collision/world_queries.h"
namespace nfs::camera {
// Runtime interface access, with the numerical filtering and nearest-distance
// selection in FindTrackCameraTarget. Each reply comes from the actual owner.
struct TrackCameraCandidateServices {
    virtual bool Active(void*)=0;
    virtual unsigned Kind(void*)=0;
    virtual void* Interface(void*)=0;
    virtual void* Record(void*)=0;
    virtual bool RecordEnabled(void*)=0;
    virtual void* RecordOwner(void*)=0;
    virtual int OwnerId(void*)=0;
    virtual bool Part(void*,void*&)=0;
    virtual bool PartActive(void*)=0;
    virtual math::Calculation PartRate(void*)=0;
    virtual const float* Position(void*)=0;
    virtual ~TrackCameraCandidateServices()=default;
};
struct TrackCameraNearestContext {
    void* const volatile* const volatile& candidates;
    const volatile int& count;
    const volatile unsigned& kind;
    TrackCameraCandidateServices& services;
    const world::WorldQueryScene& scene;
};
struct TrackCameraStartRuntime {
    volatile unsigned char& started;
    void* context;
    void(*hideHud)(void*);
    float*(*directorTimer)(void*,unsigned);
    TrackCameraNearestContext& nearest;
    FramePublicationEnvironment& publication;
};
#if defined(__x86_64__)
void SetTrackCameraStartRuntime(TrackCameraStartRuntime&);
void ClearTrackCameraStartRuntime(TrackCameraStartRuntime&);
bool ProbeCameraTrackSegment(const world::WorldQueryScene&,const void*,const void*,bool flip);
bool FindTrackCameraTarget(TrackCameraNearestContext&,const TrackCameraMover&,float*);
#else
TrackCameraCandidateServices& OriginalTrackCameraCandidateServices();
void HideTrackCameraHud(void*);
float* TrackCameraDirectorTimer(void*,unsigned);
#endif
}
