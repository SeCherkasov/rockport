#pragma once
namespace nfs::platform::render {struct Material;}
namespace nfs::render {
// Required renderer services. Resolve a live target and pointer-width handle
// at the original call site; retain both across this one publication only.
struct LightingPublication {
    void* context;
    const volatile float* (*sky)(void*);
    void (*vector)(void*,platform::render::Material*,void* handle,const float*);
    void (*integer)(void*,platform::render::Material*,void* handle,unsigned);
};
} // namespace nfs::render
