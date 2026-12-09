#pragma once

#include "core/config.h"
#include "game/render/lighting/xbox360_environment_format.h"
#include <vector>

namespace nfs::attrib {
struct CollectionHandle;
}

namespace nfs::render::xbox360_environment {

// Validated external authored values, prepared before the profile can commit.
bool PrepareEnvironmentResources(const char* path);
bool EnvironmentResourcesReady();
const std::vector<AmbientScale>& AmbientScales();
unsigned AmbientScaleWord(unsigned solidKey, unsigned diffuseKey);
const std::vector<unsigned>& EnvironmentBloomTextures();
const std::vector<unsigned>& ParallaxNormalMaps();
const std::vector<unsigned>& GrassTextureKeys();
const std::vector<unsigned>& GlassModelKeys();
const std::array<float,16>* GrassMaterialValues();
const std::array<unsigned,4>* TreeMaterialWords();
const std::array<unsigned,4>* CarShadowColourWords();
const std::array<unsigned,3>* XenonParticleResourceKeys();

// Private copies of inline flare/particle records, including embedded arrays.
// Existing database records and cached PC pointers are never overwritten.
// The pointer is stable for the current database lifetime; read it again when
// selecting a profile. Reference cache words in the copy must not be mutated.
const unsigned char* ReadProfileAttributeBase(const attrib::CollectionHandle& record);
const unsigned char* ReadProfileAttributeBase(const attrib::CollectionHandle& record,
                                             GraphicsProfile profile);
// Commit prepares the cached flare rows for the incoming profile atomically.
void RefreshProfileLightFlareParameters(GraphicsProfile profile);

// Read the renderer's committed profile, not the pending config/UI request.
GraphicsProfile ActiveGraphicsProfile();

struct Xbox360PostprocessSettings {
    bool useColourBloomCurve;
    float middleGrayValue;
    float forcedLuminance;
};

// Values verified against X360Stuff.ini shipped with Xbox 360 Stuff Pack 4.2.
Xbox360PostprocessSettings ReadXbox360PostprocessSettings();

enum Xbox360EnvironmentIssue : unsigned {
    MissingTimeOfDayClass = 1u, MissingTimeOfDayField = 2u,
    MissingTimeOfDayRecord = 4u, MissingVisualLookClass = 8u,
    MissingVisualLookField = 16u, MissingVisualLookRecord = 32u,
    MissingVisualEffectClass = 64u, MissingVisualEffectField = 128u,
    MissingVisualEffectRecord = 256u,
    MissingVisualTransitionProducer = 512u, MissingVisualRgbProducer = 1024u,
    MissingEnvironmentResource = 2048u,
};

// Immutable supplied preset values, only for the committed Xbox360 profile.
// Exact schema keys/sizes are checked on every read; no attribute data is changed.
const float* TryGetTimeOfDayOverride(const attrib::CollectionHandle& record,
                                    unsigned fieldKey);
const float* TryGetTimeOfDayOverrideAtOffset(const attrib::CollectionHandle& record,
                                            unsigned offset);
const float* TryGetVisualLookOverrideAtOffset(const attrib::CollectionHandle& record,
                                             unsigned offset);
const float* TryGetVisualEffectOverride(const attrib::CollectionHandle& record,
                                       unsigned fieldKey);
// Unlike the Try APIs this always returns a field: immutable override or the
// original block. The caller supplies an existing valid effect handle/offset.
const float* ReadVisualEffectFieldAtOffset(const attrib::CollectionHandle& record,
                                          unsigned offset);
// Precommit check, independent of the currently committed profile. Missing
// classes, fields or records keep the profile closed; no database pointers cached.
unsigned Xbox360EnvironmentReadiness();

}  // namespace nfs::render::xbox360_environment
