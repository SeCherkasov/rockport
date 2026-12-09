#pragma once
#include "game/math/calculation.h"
#include "game/world/collision/world_queries.h"
#include <span>
#include <bit>

namespace nfs::render {
struct CarShadowPoint { float x, y, z; unsigned untouched; };
static_assert(sizeof(CarShadowPoint) == 16);
struct CarShadowSlab {
    const volatile float* origin;
    const volatile float* normal;
    const volatile float& halfThickness;
};
struct CarShadowHullState {
    CarShadowPoint preceding{std::bit_cast<float>(0x42a3d1ecu), 0, 0, 0};
    CarShadowPoint projected[16]{};
    CarShadowPoint smoothed[48]{};
    CarShadowPoint* pointers[17]{};
};
struct CarShadowPiece {
    std::span<const world::CollisionTriangleGroup> triangleGroups;
};
struct CarShadowGround {
    virtual ~CarShadowGround() = default;
    virtual void Probe(const CarShadowPiece* piece, const float* point, bool keep) = 0;
    virtual bool Found() = 0;
    virtual math::Calculation Height(const float* point) = 0;
};
// A collider-backed piece selects the supplied triangle groups; null selects
// the instance query, exactly as 789C90. The scene and WWorldPos remain live.
struct WorldCarShadowGround final : CarShadowGround {
    world::WWorldPos& position;
    const world::WorldQueryScene& scene;
    WorldCarShadowGround(world::WWorldPos& p, const world::WorldQueryScene& s) : position(p), scene(s) {}
    void Probe(const CarShadowPiece*, const float*, bool) override;
    bool Found() override;
    math::Calculation Height(const float*) override;
};
struct CarShadowRecord {
    CarShadowGround& ground;
    const CarShadowPiece* volatile piece = nullptr;
    volatile unsigned clearanceBits = 0;
    void* volatile stripOwner = nullptr;
    volatile int viewIndex = 0;
    explicit CarShadowRecord(CarShadowGround& g) : ground(g) {}
};
struct CarShadowHullInput {
    CarShadowPoint* points;
    const CarShadowPiece* volatile piece;
    volatile int& count;
    volatile unsigned heightBits;
    int wholeRun;
};
void BuildCarShadowHull(CarShadowHullState&, CarShadowRecord&, CarShadowHullInput&,
                        const CarShadowSlab&);
int SmoothCarShadowHull(CarShadowHullState&, const volatile int& count,
                        const volatile float& stepScale);
struct CarShadowVertex { float position[3]; unsigned colour; float uv[2]; };
static_assert(sizeof(CarShadowVertex) == 24);
struct CarShadowStrips {
    virtual ~CarShadowStrips() = default;
    virtual bool Begin(void* owner, unsigned count, const float* transform, bool fringe) = 0;
    virtual void Publish(void* view, std::span<const CarShadowVertex>, bool fringe) = 0;
};
// Resource/material binding belongs to the render owner. The concrete sink
// below publishes the actual 24-byte position/colour/UV stream to the backend.
struct CarShadowMaterial {
    virtual ~CarShadowMaterial() = default;
    virtual void Bind(void* owner, const float* transform, bool fringe) = 0;
};
struct PlatformCarShadowStrips final : CarShadowStrips {
    void* device;
    CarShadowMaterial& material;
    void* currentOwner = nullptr;
    float currentTransform[16]{};
    PlatformCarShadowStrips(void* d, CarShadowMaterial& m) : device(d), material(m) {}
    bool Begin(void*, unsigned, const float*, bool) override;
    void Publish(void*, std::span<const CarShadowVertex>, bool) override;
};
struct CarShadowSettings {
    std::span<const CarShadowPoint, 16> corners;
    const volatile float& cornerScaleX;
    const volatile float& cornerScaleY;
    const volatile float& projectionScale;
    const volatile float& directionX;
    const volatile float& directionY;
    const volatile float& fade;
    const volatile float& extrusionFactor;
    const volatile float& extrusionBase;
    const volatile float& alphaScale;
    const volatile float& stepScale;
    const volatile int& enabled;
    const volatile int& flow;
    volatile float& publishedExtrusion;
    CarShadowSlab slab;
};
struct CarShadowDrawInput {
    void* volatile view;
    const float* volatile position;
    const float* volatile matrix;
    const float* volatile stripTransform;
    volatile int index;
};
struct CarShadowLight {
    const float* const volatile& reference;
    const float* fallback;
    volatile float* direction;
    volatile float& projectionScale;
};
void SetupCarShadowLight(CarShadowLight&, const float* position);
struct CarShadowContext {
    CarShadowHullState& hull;
    CarShadowStrips& strips;
    CarShadowSettings& settings;
    CarShadowLight& light;
    CarShadowContext(CarShadowHullState& h, CarShadowStrips& s, CarShadowSettings& p,
                     CarShadowLight& l) : hull(h), strips(s), settings(p), light(l) {}
    CarShadowPoint corners[16]{};
};
void DrawCarProjectedShadow(CarShadowContext&, CarShadowRecord&, CarShadowDrawInput&);
} // namespace nfs::render
