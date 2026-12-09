#pragma once
namespace nfs::ai {
// Native owners resolve serialized attributes and the actual world contact.
struct OffroadNativeServices {
    void* context;
    const void* (*attribute)(void*,void* instance,unsigned);
    bool (*segment)(void*,const float*,float* point,float* normal);
    bool racing=false;
};
}
