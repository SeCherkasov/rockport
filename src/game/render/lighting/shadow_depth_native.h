#pragma once
#include "game/render/lighting/shadow_projection.h"
#include "game/render/scene/view_projection.h"
#include "game/render/scene/frustum.h"
#include "game/camera/views/frame_publication.h"
#include <span>
namespace nfs::render {
struct ShadowBounds {float minimum[3],maximum[3];};
struct ShadowVehicle {void* owner;const volatile int* detail;};
// Required owner operations retain resource selection, allocation, and drawing
// at the renderer boundary. All light-space arithmetic stays in this module.
class ShadowDepthServices {
public:
    virtual ~ShadowDepthServices()=default;
    virtual void PrepareDepthTarget()=0;
    virtual void SelectTarget(SceneView&,int)=0;
    virtual void ClearBounds()=0;
    virtual std::span<const ShadowBounds> Bounds()=0;
    virtual float* ReservePoints(std::size_t count)=0;
    virtual void ReleasePoints(float* points,std::size_t count)=0;
    virtual void SetAlphaBlend(unsigned,unsigned,unsigned)=0;
    virtual void SetShadowInteger(int)=0;
    virtual void RenderWorld(SceneView&)=0;
    virtual void RenderScenery(void* culling,SceneView&,unsigned request)=0;
    virtual void* PreferredVehicle(SceneView&)=0;
    virtual std::span<const ShadowVehicle> Vehicles()=0;
    virtual void RenderVehicle(void* owner,SceneView&)=0;
    virtual void SortAndFlush()=0;
    virtual void DrawPending()=0;
    virtual void ResetBatchMarker()=0;
    virtual void DrawMeshBuffers(SceneView&)=0;
    virtual void BeginDepthPass()=0;
    virtual void EndDepthPass(bool completed)=0;
};
struct ShadowFrustumSettings {
    const volatile float& lightAspect;
    const volatile float& lightAngle;
    const volatile float& worldAspect;
    const volatile float& worldAngle;
    const volatile float& nearPlane;
    const volatile float& farPlane;
    const volatile float& horizontalScale;
};
struct ShadowViewSettings {
    const float* viewAngles;
    const volatile unsigned& gate;
    const volatile unsigned& nearWord;
    const volatile unsigned& farWord;
    const ProjectionEnvironment& projection;
};
struct ShadowDepthState {
    volatile int& activeIndex;
    volatile unsigned char& busy;
    void* volatile& sourcePlatform;
    volatile int& unknownDepthState;
    volatile int& worldPass;
    volatile int& vehiclePass;
    volatile unsigned& tintMode;
    float* cameraEye;
    float* cameraTarget;
    float* cameraProjection;
    float* forward;
    Frustum& lightFrustum;
    Frustum& worldFrustum;
};
struct ShadowDepthEnvironment {
    SceneView* shadowViews;
    const float* skyDirection;
    const volatile float& reach;
    const volatile unsigned& cameraStep;
    camera::FramePublicationEnvironment& cameraPublication;
    const ShadowViewSettings& viewSettings;
    const ShadowFrustumSettings& frustumSettings;
    const ShadowProjectionSettings& fitSettings;
    const volatile int& selectTarget;
    const volatile int& sceneryEnabled;
    const volatile unsigned& sceneryFlags;
    const volatile int& vehiclesEnabled;
    const volatile bool& detailedScenery;
    const bool& xboxProfile;
    ShadowDepthState& state;
    ShadowDepthServices& services;
};
struct ShadowDepthArguments {SceneView* volatile view;void* volatile culling;volatile int index;};
void BuildShadowFrustum(const ShadowFrustumSettings&,const camera::CameraFrame&,
                        float aspectScale,float angleScale,float* projection,Frustum&);
void PrepareShadowView(SceneView&,unsigned index,const ShadowViewSettings&);
void RenderShadowDepth(ShadowDepthEnvironment&,ShadowDepthArguments&);
}
