#include "game/render/postprocess/xbox360_rain.h"
#include <xmmintrin.h>

namespace nfs::render::xbox360 {
namespace {
__attribute__((target("sse2"))) inline float Add(float a,float b) { return _mm_cvtss_f32(_mm_add_ss(_mm_set_ss(a),_mm_set_ss(b))); }
__attribute__((target("sse2"))) inline float Sub(float a,float b) { return _mm_cvtss_f32(_mm_sub_ss(_mm_set_ss(a),_mm_set_ss(b))); }
__attribute__((target("sse2"))) inline float Mul(float a,float b) { return _mm_cvtss_f32(_mm_mul_ss(_mm_set_ss(a),_mm_set_ss(b))); }
__attribute__((target("sse2"))) inline float Div(float a,float b) { return _mm_cvtss_f32(_mm_div_ss(_mm_set_ss(a),_mm_set_ss(b))); }
__attribute__((target("sse2"))) inline float SignedFloat(int value) { return _mm_cvtss_f32(_mm_cvtsi32_ss(_mm_setzero_ps(),value)); }
}

__attribute__((target("sse2"))) bool BuildRainDrawRecord(RainDrawRecord& out,const RainRecordInput& in) {
    if (!in.renderHeight || in.viewWidth<=0 || in.viewHeight<=0) return false;
    // ASI constants: 1004c9f0=3, 1004c79c=0.1, 1004c7b4=0.25,
    // 1004c7d8=0.5, 1004ca8c=-0.5. The simulation owns seed/time/atlas.
    const float size=Mul(in.size,0.1f);
    const float half=Mul(size,0.5f);
    const float left=Sub(Add(in.x,in.x),1.0f);
    const float viewHeight=SignedFloat(in.viewHeight);
    const float projectionY=Mul(Div(viewHeight,static_cast<float>(in.renderHeight)),in.y);
    const float top=Sub(Add(Sub(1.0f,projectionY),Sub(1.0f,projectionY)),1.0f);
    const float right=Add(Div(Mul(size,viewHeight),SignedFloat(in.viewWidth)),left);
    const float bottom=Add(top,size);
    // The source globals start zeroed. Write every vertex/UBO component here,
    // including z/colour and the two unused alpha components, before submission.
    out={{{left,top,0,0,0,1},{right,top,0,0,1,1},
          {left,bottom,0,0,0,0},{right,bottom,0,0,1,0}},
         {Sub(in.x,half),Add(half,in.y),half,Mul(size,-0.5f)},
         {Mul(Div(in.remaining,in.lifetime),3.0f),Mul(SignedFloat(in.atlas),0.25f),0,0}};
    return true;
}
} // namespace nfs::render::xbox360
