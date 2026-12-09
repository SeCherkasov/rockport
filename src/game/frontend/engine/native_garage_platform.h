#pragma once

#include "game/render/resources/solid_archive.h"
#include "game/render/lighting/native_sky_phase.h"
#include "game/attrib/render/environment_numeric.h"
#include <string>

namespace nfs::platform::render { struct Material; }
namespace nfs::render { struct TextureAsset; }
namespace nfs::frontend::native {

std::array<float, 16> NativeGaragePlatformTransform(unsigned garageType);
std::array<float, 16> NativeGarageReflectedBody(const std::array<float, 16>& body,
                                              float reach);
// Returns the authored translucent-pass classification.
bool PublishNativeGaragePlatformSurface(platform::render::Material*, const render::TextureAsset&);

}

namespace nfs::attrib { class NativeAttributeImage; }
namespace nfs::frontend::native {
// Frontend sky preset (BlendSkyStates_768ee0) and moving sun
// (AdvanceSkyPhase_769360), independent of the car's three-light rig.
class NativeGaragePlatformLighting {
public:
    bool Load(const attrib::NativeAttributeImage&, unsigned owner, unsigned key, std::string& error);
    render::NativeSkyPhase SkyPhase() const {return {phase_,travel_};}
    void SetSkyPhase(render::NativeSkyPhase value) {phase_=value.phase;travel_=value.travel;Advance(0);}
    void Advance(float seconds);
    void Publish(platform::render::Material*, const float* world) const;
    float CarSpecularScale() const {return carSpecularScale_;}
    std::array<float,4> ambient{}, diffuse{}, specular{}, direction{};
    unsigned collectionKey=0;
private:
    attrib::FogConstants fog_{};
    float carSpecularScale_=1;
    float phase_=0.45f;
    int travel_=-1;
};
}
