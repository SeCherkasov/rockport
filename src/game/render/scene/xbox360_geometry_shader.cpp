#include "game/render/scene/xbox360_geometry_shader.h"
#include "game/render/lighting/xbox360_environment.h"

namespace nfs::render::xbox360 {
GeometryShaderSelection SelectXbox360GeometryShaderState(const GeometryShaderInputs& input) {
    const unsigned baseline=input.baselineFormat;
    GeometryShaderSelection result{baseline,false,input.meshShaderIndex,false,false};
    if (input.profile!=GraphicsProfile::Xbox360) return result;
    const auto assign=[&](unsigned owner,bool index,bool glass=false) {
        result.ownerFormat=owner;
        result.writesMaterial=true;
        result.writesMeshShaderIndex=index;
        if (index) result.meshShaderIndex=owner;
        result.glassAssignment=glass;
        return result;
    };
    //1002f983..999 and1002fceb..fd31: compare actual texture slots,
    // then reject the original missing/default normal record. Reflection4
    // jumps over the +30=26 write and changes only the material pointer.
    if (baseline==4 || baseline==26 || baseline==23) {
        if (input.normalSlot!=input.diffuseSlot && input.normalRecord!=input.defaultRecord)
            return assign(input.viewMode==4 ? 23u : 26u,input.viewMode!=4);
        return result;
    }
    // The specialised tree/blend branch has texture metadata side effects,
    // but no shader-index or material-pointer assignment.
    if (input.diffuseEffectKey==0xe128d5cfu || input.diffuseEffectKey==0x91d0d1dcu ||
        input.diffuseEffectKey==0xee024fc6u) return result;
    //1002f9c5..de: water changes the pointer independently of the mesh index.
    if (baseline==0 && input.diffuseKey==0x636c197du) return assign(24,false);
    //1002f9e6 and1002fb67..fbf5: only this exact branch changes the
    // glass metadata on all five records. An existing glass owner does not.
    if (input.meshShaderIndex!=5 && input.diffuseKey==0x4f384a54u)
        for (unsigned key:xbox360_environment::GlassModelKeys())
            if (key==input.solidKey) return assign(5,true,true);
    if (!input.grassEnabled || input.solidState==2 ||
        (baseline!=0 && baseline!=1 && baseline!=3)) return result;
    for (unsigned key:xbox360_environment::GrassTextureKeys())
        if (key==input.diffuseKey) {
            //1002fc61..6e writes flat-grass index28 only when the diffuse
            // record aliases the record selected by mesh byte1b. Pointer always changes.
            return baseline==0 ? assign(28,input.diffuseRecord==input.grassComparisonRecord)
                               : assign(25,true);
        }
    return result;
}
unsigned SelectXbox360GeometryShader(const GeometryShaderInputs& input) {
    return SelectXbox360GeometryShaderState(input).ownerFormat;
}
} // namespace nfs::render::xbox360
