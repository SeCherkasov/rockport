#pragma once

namespace nfs::array {
struct ModelRangeRegistry {
    virtual void** Begin() = 0;
    virtual void** End() = 0;
    virtual bool CanRemove(void*) = 0;
    virtual void Frame(void*, float (&frame)[16]) = 0;
    virtual void Deactivate(void*) = 0;
    virtual void Remove(void*) = 0;
};
void RemoveModelsWithinRange(const float* point, float radius, ModelRangeRegistry&);
}
