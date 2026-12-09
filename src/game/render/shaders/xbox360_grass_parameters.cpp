#include "game/render/shaders/xbox360_grass_parameters.h"
#include "game/render/lighting/xbox360_environment.h"
#include "platform/render/materials.h"

#include <bit>

namespace nfs::render::xbox360 {
namespace {
// X360Stuff.asi 100385d2..10038609 binds class D32A743F, collection
// A79251B8 into grassMaterial (100610BC, matching PDB section3+57532).
// The AlternativeVLT grassmap values are supplied by the external XEP2 pack.

void Scalar(platform::render::Material* material,const char* name,float value,
            unsigned& issues) {
    auto* parameter=platform::render::FindMaterialParameter(material,name);
    if(!parameter) issues|=MissingGrassParameter;
    else if(platform::render::MaterialSetFloat(material,parameter,value)<0)
        issues|=GrassParameterWriteFailed;
}
}

bool ReadProvidedGrassMaterialParameters(GrassMaterialParameters& output) {
    const auto* values=xbox360_environment::GrassMaterialValues();
    if(!values) return false;
    const auto& v=*values;
    // CurlTightness is an immediate ASI10031d3a code constant, not a VLT field.
    output={{v[0],v[1],v[2],v[3]},v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],
            v[12],std::bit_cast<float>(0x3f866666u),v[13],v[14],v[15]};
    return true;
}

unsigned PublishGrassMaterialParameters(platform::render::Material* material,
                                        const GrassMaterialParameters& values) {
    if(!material) return MissingGrassParameter;
    unsigned issues=0;
    auto* colour=platform::render::FindMaterialParameter(material,"GRASSCOLOUR");
    if(!colour) issues|=MissingGrassParameter;
    else {
        std::array<unsigned,4> words;
        for(unsigned i=0;i<words.size();++i) words[i]=std::bit_cast<unsigned>(values.colour[i]);
        if(platform::render::MaterialSetVector(material,colour,words.data())<0)
            issues|=GrassParameterWriteFailed;
    }
    // ASI 10031b64..10031db5: the collection's inline fields are copied
    // without arithmetic; NoiseSpace is fetched by key3A417EAE at10031c50.
    // InitParams10037c89..10037daf proves each destination handle/name.
    Scalar(material,"MAXSHELLS",values.maxShells,issues);
    Scalar(material,"GRASSHEIGHT",values.height,issues);
    Scalar(material,"DIFFUSESPACE",values.diffuseSpace,issues);
    Scalar(material,"DIFFUSEMIPMAPBIAS",values.diffuseMipMapBias,issues);
    Scalar(material,"NOISESPACE",values.noiseSpace,issues);
    Scalar(material,"NOISEMIPMAPBIAS",values.noiseMipMapBias,issues);
    Scalar(material,"LOWNOISESPACE",values.lowNoiseSpace,issues);
    Scalar(material,"LOWNOISEINTENSITY",values.lowNoiseIntensity,issues);
    Scalar(material,"SCRUFF",values.scruff,issues);
    // Unlike the other fields, ASI10031d3a writes an immediate float.
    Scalar(material,"CURLTIGHTNESS",values.curlTightness,issues);
    Scalar(material,"LODSTART",values.lodStart,issues);
    Scalar(material,"LODRAMP",values.lodRamp,issues);
    Scalar(material,"GRASSGAMMA",values.gamma,issues);
    return issues;
}
} // namespace nfs::render::xbox360
