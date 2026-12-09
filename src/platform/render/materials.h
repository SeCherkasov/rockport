#pragma once

#include "core/config.h"

namespace nfs::platform::render {

struct Material;
struct MaterialParameter;
struct MaterialTechnique;
struct SharedMaterialParameters;

// Materials own a selected quality technique and named, typed parameter values.
// Shared values outlive individual materials and are keyed by their semantic name.
long CreateMaterial(void* device, const char* name, SharedMaterialParameters* shared,
                    Material** out);
// Explicit owner-specific Xbox catalog. Requires the registered profile
// lifecycle owner, which must release the material before device destruction.
// Preparation precedes profile commit; drawing requires the matching profile.
long CreateProfileMaterial(void* device, GraphicsProfile profile, const char* name,
                           SharedMaterialParameters* shared, Material** out);
// Native scene owner using one explicit Xbox catalog while full-profile
// readiness remains pending. Retains its device like an ordinary material;
// draw authorization follows the requested Xbox selection only.
long CreateNativeXboxMaterial(void* device, const char* name, Material** out);
// Streamed scenes retain parameters and technique metadata while preparing
// CPU draw plans only when used. Other material/profile owners remain eager.
long CreateNativeSceneMaterial(void* device, GraphicsProfile profile, const char* name, Material** out);
// Initial native-owner publication only: copy exactly matching named schemas,
// retaining texture references. Profile-only fields keep their authored defaults.
long CopyCompatibleMaterialParameters(Material* source, Material* destination);
long CreateSharedMaterialParameters(SharedMaterialParameters** out);
void ReleaseMaterial(Material* material);
void ReleaseSharedMaterialParameters(SharedMaterialParameters* shared);

// Baseline ParameterAt/ParameterCount enumerate the stable PC handle table.
// Named lookup addresses the active profile bank; exclusive profile materials
// always address their restricted bank, including before profile activation.
// A setter forwards a handle from another bank only through an exact compatible
// name or unique semantic (kind/scalar/rows/columns/elements must all match).

unsigned ParameterCount(Material* material);
MaterialParameter* ParameterAt(Material* material, unsigned index);
MaterialParameter* FindMaterialParameter(Material* material, const char* name);
// Exact AmbientColour name in the current bank, prepared with that bank.
MaterialParameter* MaterialDrawAmbientParameter(Material* material);
// Exact draw parameter names, owned by the current bank. Missing names stay null;
// values remain live and must still be read/written through the normal API.
struct MaterialDrawParameters {
    MaterialParameter* shadowColour = nullptr;
    MaterialParameter* metallicScale = nullptr;
    MaterialParameter* specularHotSpot = nullptr;
    MaterialParameter* colorWriteMode = nullptr;
    MaterialParameter* baseAddressU = nullptr;
    MaterialParameter* baseAddressV = nullptr;
    MaterialParameter* isParallexMapped = nullptr;
    MaterialParameter* grassParallexMapped = nullptr;
    // ShadowColour only when its immutable semantic is CARSHADOWCOLOUR.
    MaterialParameter* carShadowColour = nullptr;
    // Current-bank LocalEyePos can have a profile-specific vector shape.
    MaterialParameter* localEyePosition = nullptr;
};
const MaterialDrawParameters* MaterialDrawParameterHandles(Material* material);
struct MaterialFrontendParameters {
    MaterialParameter* diffuseColour = nullptr;
    MaterialParameter* maskMap = nullptr;
    MaterialParameter* brightness = nullptr;
};
// Current-bank first-name matches; values and registry owners remain live.
const MaterialFrontendParameters* MaterialFrontendParameterHandles(Material* material);
// Exact shadow publisher names in the current bank. Resolve the bundle again
// at each original lookup point; parameter values remain live through setters.
struct MaterialShadowParameters {
    MaterialParameter* bias = nullptr;
    MaterialParameter* enabled = nullptr;
    MaterialParameter* scaleX = nullptr;
    MaterialParameter* scaleY = nullptr;
    MaterialParameter* shadowMap = nullptr;
    MaterialParameter* grassShadowTexture = nullptr;
    MaterialParameter* alphaEnabled = nullptr;
    MaterialParameter* alphaMin = nullptr;
    MaterialParameter* diffuseWidth = nullptr;
    MaterialParameter* diffuseHeight = nullptr;
    MaterialParameter* diffuseMap = nullptr;
    MaterialParameter* grassDiffuseTexture = nullptr;
};
const MaterialShadowParameters* MaterialShadowParameterHandles(Material* material);
const char* ParameterName(MaterialParameter* parameter);
const char* ParameterSemantic(MaterialParameter* parameter);
unsigned TechniqueCount(Material* material);
MaterialTechnique* TechniqueAt(Material* material, unsigned index);
const char* TechniqueName(MaterialTechnique* technique);
// Exclusive-owner queries use the restricted profile even during preflight;
// ordinary queries use the active profile. This does not authorize rendering.
unsigned TechniquePassCount(MaterialTechnique* technique);
int TechniqueQuality(MaterialTechnique* technique);
int TechniqueShadowQuality(MaterialTechnique* technique);
long ValidateMaterialTechnique(Material* material, MaterialTechnique* technique);
long SelectTechnique(Material* material, MaterialTechnique* technique);
// Exact authored phase override, prepared before profile commit. A null name
// restores ordinary selection; no PC technique handles or indices are changed.
long SelectPreparedProfileTechnique(Material* material, const char* name);
// Selects only the catalogued source depth phase; false restores ordinary selection.
long SelectPreparedProfileDepthTechnique(Material* material, bool depth);

long MaterialSetInt(Material*, MaterialParameter*, unsigned value);
long MaterialSetIntArray(Material*, MaterialParameter*, const void* values, unsigned count);
long MaterialSetFloat(Material*, MaterialParameter*, float value);
long MaterialSetFloatWords(Material*, MaterialParameter*, unsigned value);
long MaterialSetVector(Material*, MaterialParameter*, const void* vector);
long MaterialSetVectorArray(Material*, MaterialParameter*, const void* vectors, unsigned count);
long MaterialSetMatrix(Material*, MaterialParameter*, const void* matrix);
long MaterialSetMatrixArray(Material*, MaterialParameter*, const void* matrices, unsigned count);
long MaterialSetTexture(Material*, MaterialParameter*, void* texture);

// Bit 0 leaves pass state installed. Otherwise only the technique's owned
// pipeline properties are restored, preserving unrelated caller changes.
long BeginMaterial(Material*, unsigned* passes, unsigned flags);
long BeginMaterialPass(Material*, unsigned pass);
long CommitMaterial(Material*);
long EndMaterialPass(Material*);
long EndMaterial(Material*);
void InvalidateMaterial(Material*);

}  // namespace nfs::platform::render
