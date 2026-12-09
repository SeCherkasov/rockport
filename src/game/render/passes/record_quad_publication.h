#pragma once
#include "game/render/scene/frame_matrix_publication.h"
namespace nfs::render {
struct SceneView;
struct RecordQuadGpu {
    virtual void BindTexture(void* texture)=0;
    virtual void BindPendingTexture()=0;
    virtual void CommitMaterial()=0;
    virtual void ForgetVertexBuffer()=0;
    virtual void BeginPass()=0;
    virtual void SubmitTriangleFan(const void* vertices,unsigned count,unsigned stride)=0;
    virtual void EndPass()=0;
    virtual void IncrementCounter()=0;
    virtual ~RecordQuadGpu()=default;
};
struct RecordQuadEnvironment {
    FrameMatrixEnvironment& matrices;
    const volatile int& viewIndex;
    const volatile bool& hasPendingTexture;
    const volatile unsigned char& drawEnabled;
    RecordQuadGpu& gpu;
};
void PublishRecordQuad(RecordQuadEnvironment&,const void* record,void* texture,const void* transform);
}
