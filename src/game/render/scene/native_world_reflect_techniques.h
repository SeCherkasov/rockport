#pragma once

#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_transform.h"
#include "platform/render/material_assets.h"
#include "platform/render/materials.h"
#include <algorithm>
#include <array>
#include <span>

namespace nfs::render {

// ShaderTechniques::BuildBorrowed6D5C10: these are PC effect indices, not
// indices in the private Xbox material. The device validates the PC owner.
struct NativeWorldReflectTechniques {
    struct Policy {
        unsigned vendor=0,device=0;
        bool advancedMaterials=true,nvidiaQuirk=true;
        int qualityCap=-1,shadowMode=0;
    };
    std::array<int,4> indices{-1,-1,-1,-1},levels{-1,-1,-1,-1};
    int maximumDetailLevel=0;

    template<class Valid>
    void Build(std::span<const platform::render::assets::TechniqueDesc> techniques,
               const Policy& policy,Valid&& valid) {
        indices.fill(-1);levels.fill(-1);maximumDetailLevel=0;
        for(unsigned i=0;i<techniques.size();++i) {
            const auto& t=techniques[i];
            if(policy.qualityCap!=-1 && policy.qualityCap<t.quality)continue;
            if(policy.vendor==0x10de && !policy.advancedMaterials &&
               !(policy.device>=0x330 && policy.device<=0x334) &&
               policy.nvidiaQuirk && t.quality>1)continue;
            if(policy.vendor==0x8086 && (policy.device==0x2772 || policy.device==0x2582) && t.quality>0)continue;
            if((policy.vendor==0x1039 || (policy.vendor==0x8086 && policy.device==0x2572)) && i<3)continue;
            if(!valid(i))continue;
            int lane=t.shadowQuality;
            if(!lane) {
                if(levels[0]>=t.quality)continue;
            } else if(policy.shadowMode==1) {
                if(lane>=4)continue;
            } else if(policy.shadowMode==2) {
                if(lane>=4)lane-=3;
                else if(lane>0)continue;
            } else if(lane>0)continue;
            // The authored table has four lanes. Do not index foreign data.
            if(lane<0 || lane>=int(indices.size()))continue;
            if(levels[lane]<t.quality) {
                levels[lane]=t.quality;indices[lane]=int(i);
            }
            maximumDetailLevel=std::max(maximumDetailLevel,lane);
        }
    }
    // SelectAll6D7500 starts at the clamped global cap and walks down holes.
    int Initial() const {
        for(int lane=std::min(maximumDetailLevel,2);lane>=0;--lane)
            if(indices[lane]>=0)return indices[lane];
        return -1;
    }
    unsigned Lane(bool primary,unsigned shadowDetail,bool sorted,float effectLevel,float depth) const {
        // ChooseLevel6DFB60/6E0AB0, with AppendIndexedFromTextures' sort bypass.
        if(!primary || !shadowDetail || sorted || effectLevel<=.1f || depth>400.f)return 0;
        // RenderSettingsPolicy caps the maximum across shader families at2.
        // Since that maximum includes this family, reducing it to this
        // family's maximum gives identical min/max lane results here.
        const int cap=std::min(maximumDetailLevel,2);
        if(depth>100.f) {
            if(depth<200.f)return unsigned(std::max(1,std::min(maximumDetailLevel,cap-1)));
            return unsigned(std::max(1,std::min(maximumDetailLevel,cap-2)));
        }
        if(depth<=100.f)return unsigned(std::min(maximumDetailLevel,cap));
        return 0; // Unordered depth skips both original comparisons.
    }
};

// DrawPending6E0200 resets the previous shader/lane per flush, but the shader
// retains its selected technique across primary, rear and reflection views.
struct NativeWorldReflectSequence {
    int selected=-1;
    unsigned previousShader=~0u,previousLane=0;
    void BeginPass() {previousShader=~0u;previousLane=0;}
    int Observe(const NativeWorldReflectTechniques& table,unsigned shader,unsigned lane,bool primary) {
        const bool changed=shader!=previousShader;
        if(shader==1 && ((changed&&primary) || (!changed&&lane!=previousLane))) {
            // TechniqueAt(~0) returns null; SelectTechnique fails without
            // altering the material. A missing lane is not an implicit fallback.
            if(lane<table.indices.size() && table.indices[lane]>=0)selected=table.indices[lane];
        }
        previousShader=shader;previousLane=lane;
        return selected;
    }
};

inline float NativeWorldReflectEffectLevel(float sunZ,float skyOpacity) {
    // PublishRunBlend6C83D0: original F32 stores and PC24 arithmetic.
    return math::WithPrecision([&]<class Real> {
        const auto r=[](math::Calculation v){return math::RoundCalculation<Real>(v);};
        float value=math::StoreCalculation32(r(math::Calculation(sunZ)-.14f));
        const float span=math::StoreCalculation32(r(math::Calculation(.677f)-.14f));
        if(value<0)value=0;
        if(value>span)value=span;
        const float blend=math::StoreCalculation32(r(r(math::Calculation(value)/span)*r(math::Calculation(1)-skyOpacity)));
        return math::StoreCalculation32(r(r(r(math::Calculation(.9f)-.1f)*blend)+.1f));
    });
}
inline float NativeWorldReflectDepth(const float frame[16],const std::array<float,3>& minimum,
        const std::array<float,3>& maximum,const float primaryViewProjection[16]) {
    auto low=minimum,high=maximum;
    math::TransformBoundsInPlaceBody(frame,low.data(),high.data());
    float middle[3],placed[4];
    math::WithPrecision([&]<class Real> {
        for(unsigned i=0;i<3;++i)middle[i]=math::StoreCalculation32(math::RoundCalculation<Real>(
            math::RoundCalculation<Real>(math::Calculation(high[i])+low[i])*.5f));
    });
    math::eMulVector3(placed,primaryViewProjection,middle);
    return placed[2];
}

// Keep the authored PC -> Xbox mapping (including world_fixed -> dryroad).
// Never treat a PC index as an index in the private Xbox technique array.
inline platform::render::MaterialTechnique* NativeWorldReflectTechnique(
        platform::render::Material* material,
        std::span<const platform::render::assets::TechniqueDesc> pc,int index,bool xbox) {
    namespace graphics=platform::render;
    if(index<0 || unsigned(index)>=pc.size())return nullptr;
    const auto* descriptor=&pc[index];
    if(xbox) {
        descriptor=graphics::assets::PreparedXboxTechnique(descriptor);
        if(!descriptor)return nullptr;
        for(unsigned i=0;i<graphics::TechniqueCount(material);++i) {
            auto* t=graphics::TechniqueAt(material,i);
            const char* name=t?graphics::TechniqueName(t):nullptr;
            if(name && descriptor->name==name)return t;
        }
        return nullptr;
    }
    auto* t=graphics::TechniqueAt(material,unsigned(index));
    const char* name=t?graphics::TechniqueName(t):nullptr;
    return name && descriptor->name==name && graphics::TechniqueQuality(t)==descriptor->quality &&
        graphics::TechniqueShadowQuality(t)==descriptor->shadowQuality?t:nullptr;
}

} // namespace nfs::render
