#pragma once
#include <cstddef>
namespace nfs::render {
struct SceneView;
// Live fit controls belong to the renderer; no game resource values are copied.
struct ShadowProjectionSettings {
    const volatile float& nearPlane;
    const volatile float& offsetX;
    const volatile float& offsetY;
    const volatile float& farScale;
    const volatile float& heightScale;
    const volatile float& widthScale;
    const volatile unsigned& orthographicWidth;
    const volatile unsigned& orthographicHeight;
    const volatile unsigned& orthographicNear;
    const volatile unsigned& orthographicFar;
};
struct ShadowProjectionResult {
    float forward[3];
    float basis[16];
    float viewProjection[16];
    float textureProjection[16];
};
// Points are the eight frustum corners followed by the eight corners per box.
// Their light-space transformation is visible to the caller, as in 6E4A9E.
void FitShadowProjection(const ShadowProjectionSettings&,const float* viewMatrix,
                         const float* lightDirection,float* first,float* last,
                         ShadowProjectionResult&);
void PublishShadowProjection(SceneView&,const float* projection);
void PublishShadowTextureProjection(SceneView&,const ShadowProjectionResult&);
// The original box-corner traversal order is shared by both shadow owners.
float* AppendShadowBoundsCorners(float* output,const float* minimum,
                                 const float* maximum);
}
