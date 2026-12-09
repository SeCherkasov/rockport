#include "game/world/weather/rain_gpu.h"
#include "platform/render.h"
namespace nfs::world {
float* PlatformRainBatchServices::AllocateMatrix(){return runtime.owner.AllocateMatrix();}
std::span<RainVertex> PlatformRainBatchServices::Begin(unsigned view,void* texture,const float* matrix,unsigned quads) {
    render::FrameMatrixArguments arguments{matrix,static_cast<int>(view)};
    render::PublishFrameMatrices(runtime.matrices,arguments);
    runtime.owner.BindTexture(texture);
    auto& s=runtime.buffer;
    s.mark25=1;
    unsigned count=quads*4;
    if(count>s.vertexCapacity){if(s.discardCursor)s.mark25=1;count=s.vertexCapacity;}
    void* const buffer=s.vertices;
    s.mark34=1;s.vertexCount=count;s.startVertex=0;
    if(buffer){
        const unsigned bytes=s.vertexStride*count;s.mark25=0;s.discardCursor=0;
        void* mapped=nullptr;
        const long result=platform::render::MapBuffer(buffer,0,bytes,&mapped,platform::render::MapAccess::Write);
        if(result==0){
            const unsigned start=s.discardCursor;s.startVertex=start;s.discardCursor=start+count;
            s.locked=1;s.data=static_cast<RainVertex*>(mapped);s.current=s.data;
            s.end=s.data?s.data+count:nullptr;
        }
    }
    if(!s.data||!s.end)return {};
    return {s.data,static_cast<std::size_t>(s.end-s.data)};
}
void PlatformRainBatchServices::End(unsigned writtenVertices) {
    auto& s=runtime.buffer;
    if(s.data)s.data+=writtenVertices;
    if(s.locked&&s.vertices){platform::render::UnlockBuffer(s.vertices);s.locked=0;}
    using namespace platform::render;
    void* const device=runtime.device;
    SetStreamSource(device,0,s.vertices,0,24);SetIndices(device,s.indices);
    SetPipelineProperty(device,gpu::PipelineProperty::BlendEnabled,1);
    if(s.applyBlend)runtime.owner.Blend(true,gpu::BlendFactor::SourceAlpha,gpu::BlendFactor::One);
    SetPipelineProperty(runtime.device,gpu::PipelineProperty::ColourMask,7);
    const unsigned firstIndex=(s.startVertex>>2)*6;
    const unsigned primitives=s.vertexCount>>1;
    if(static_cast<int>(primitives)>0){
        BeginMaterialPass(runtime.material,0);CommitMaterial(runtime.material);
        SubmitIndexed(device,gpu::Primitive::Triangles,0,firstIndex,primitives*3,s.startVertex,s.vertexCount);
        EndMaterialPass(runtime.material);
    }
    s.vertexCount=0;
}
}
