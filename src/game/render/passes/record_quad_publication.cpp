#include "game/render/passes/record_quad_publication.h"
#include <cstring>
namespace nfs::render {
namespace {
unsigned Word(const void* source,unsigned offset){unsigned result;std::memcpy(&result,static_cast<const unsigned char*>(source)+offset,4);return result;}
struct Vertex {unsigned x,y,z,colour,u,v,unknown18,unknown1c;};
static_assert(sizeof(Vertex)==0x20);
}
void PublishRecordQuad(RecordQuadEnvironment& env,const void* record,void* texture,const void* transform) {
    if(!transform) transform=env.matrices.defaultWorld;
    Vertex vertices[4];
    for(unsigned corner=0;corner<4;++corner) {
        auto& vertex=vertices[corner];
        vertex.x=Word(record,corner*16);vertex.y=Word(record,corner*16+4);vertex.z=Word(record,corner*16+8);
        const unsigned colour=Word(record,0x80+corner*4);
        vertex.colour=(colour&0xff000000u)|((colour&0xffu)<<16)|(colour&0xff00u)|((colour>>16)&0xffu);
        vertex.u=Word(record,0x40+corner*8);vertex.v=Word(record,0x44+corner*8);
    }
    if(texture) env.gpu.BindTexture(texture);
    FrameMatrixArguments arguments{transform,env.viewIndex};
    PublishFrameMatrices(env.matrices,arguments);
    if(env.hasPendingTexture) env.gpu.BindPendingTexture();
    if(env.drawEnabled) {
        env.gpu.CommitMaterial();env.gpu.ForgetVertexBuffer();env.gpu.BeginPass();
        env.gpu.SubmitTriangleFan(vertices,4,0x20);env.gpu.EndPass();
    }
    env.gpu.IncrementCounter();
}
}
