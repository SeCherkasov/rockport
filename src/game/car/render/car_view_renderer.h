#pragma once
#include "core/original.h"

namespace nfs::render { struct SceneView; }
namespace nfs::car {
struct CarRenderInfoConstruction;
struct CarViewArguments;
struct CarViewFrame;

// One borrowed render record submitted into one scene view. The connection
// owns the record; frame-arena matrices and light contexts outlive this call.
class CarViewRenderer final {
public:
    explicit CarViewRenderer(CarRenderInfoConstruction& record) : record_(record) {}
    bool Render(volatile CarViewArguments& incoming);
    static int SetDriverModelMask(int mask);
private:
    enum class Preparation { Culled, Suppressed, Ready };
    Preparation PrepareView(CarViewFrame&);
    void SubmitBodyModels(CarViewFrame&);
    void SubmitAccessories(CarViewFrame&);
    void PrepareWheelFrames(CarViewFrame&);
    void SubmitTires(CarViewFrame&);
    void SubmitBrakes(CarViewFrame&);
    CarRenderInfoConstruction& record_;
};

// Original thiscall entry; twelve physical words, including four unused words.
bool NFS_THISCALL RenderCarView(CarRenderInfoConstruction*, render::SceneView*,
    const void* position, const void* bodyMatrix, void* tireMatrices, void* brakeMatrices,
    unsigned unused18, unsigned extraFlags, unsigned unused20, int mirrored,
    unsigned shadowScale, unsigned unused2c, unsigned unused30);
} // namespace nfs::car
