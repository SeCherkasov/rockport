#include "game/render/passes/xbox360_treatment.h"
#include <utility>
#include <algorithm>
#include <bit>
#include <vector>

namespace nfs::platform::render::assets {
std::span<const std::uint32_t> XboxExposureCode(unsigned);
}
namespace nfs::render::xbox360 {
namespace {
constexpr float PeFloat(std::uint32_t bits) { return std::bit_cast<float>(bits); }
// Only the authored signed int32 SpecId 0 with its generic -1 default is
// eligible. Old or unrelated shader modules keep the generic path.
bool BuildHdrOperationCode(std::span<const std::uint32_t> code,unsigned operation,
                           std::vector<std::uint32_t>& specialized,bool paired=false) {
    if(operation>static_cast<unsigned>(HdrOperation::Masked) || code.size()<5 ||
       code[0]!=0x07230203u) return false;
    unsigned constant=0,type=0,pairedConstant=0,pairedType=0;
    std::size_t literal=0,pairedLiteral=0;
    for(std::size_t pos=5;pos<code.size();) {
        const unsigned words=code[pos]>>16,op=code[pos]&0xffffu;
        if(!words || words>code.size()-pos) return false;
        if(op==71 && words==4 && code[pos+2]==1 && code[pos+3]==0) {
            if(constant || !code[pos+1] || code[pos+1]>=code[3]) return false;
            constant=code[pos+1];
        }
        if(paired && op==71 && words==4 && code[pos+2]==1 && code[pos+3]==1) {
            if(pairedConstant || !code[pos+1] || code[pos+1]>=code[3]) return false;
            pairedConstant=code[pos+1];
        }
        pos+=words;
    }
    if(paired && (!pairedConstant || pairedConstant==constant)) return false;
    if(!constant) return false;
    for(std::size_t pos=5;pos<code.size();pos+=code[pos]>>16) {
        if((code[pos]&0xffffu)==50 && code[pos]>>16==4 && code[pos+2]==constant) {
            if(literal || code[pos+3]!=0xffffffffu) return false;
            type=code[pos+1];literal=pos+3;
        }
        if(paired && (code[pos]&0xffffu)==50 && code[pos]>>16==4 && code[pos+2]==pairedConstant) {
            if(pairedLiteral || code[pos+3]!=0) return false;
            pairedType=code[pos+1];pairedLiteral=pos+3;
        }
    }
    if(!literal) return false;
    bool signed32=false;
    for(std::size_t pos=5;pos<code.size();pos+=code[pos]>>16)
        if((code[pos]&0xffffu)==21 && code[pos]>>16==4 &&
           code[pos+1]==type && code[pos+2]==32 && code[pos+3]==1) signed32=true;
    if(!signed32 || (paired && (!pairedLiteral || pairedType!=type))) return false;
    specialized.assign(code.begin(),code.end());
    specialized[literal]=operation;
    if(paired) specialized[pairedLiteral]=1;
    return true;
}
unsigned HdrOperationIndex(const float& value) {
    const auto bits=std::bit_cast<std::uint32_t>(value);
    // Bit comparison leaves NaNs and the caller's FP environment untouched.
    constexpr std::array<std::uint32_t,12> operations{
        0x00000000u,0x3f800000u,0x40000000u,0x40400000u,
        0x40800000u,0x40a00000u,0x40c00000u,0x40e00000u,
        0x41000000u,0x41100000u,0x41200000u,0x41300000u};
    for(unsigned i=0;i<operations.size();++i) if(bits==operations[i]) return i;
    return operations.size();
}
}
std::array<Vector,4> CalculateCurveCoeffs(const std::array<Vector,4>& channels) {
    // ASI RVA3d380: transposed cubic Bezier to the shader's Horner basis.
    std::array<Vector,4> result{};
    for(unsigned channel=0;channel<4;++channel) {
        const auto p=channels[channel];
        const float coefficients[]{p.x,3.0f*p.y-3.0f*p.x,
            (3.0f*p.z-6.0f*p.y)+3.0f*p.x,
            (3.0f*p.y-(3.0f*p.z-p.w))-p.x};
        for(unsigned i=0;i<4;++i) {
            switch(channel) {
                case 0: result[i].x=coefficients[i]; break;
                case 1: result[i].y=coefficients[i]; break;
                case 2: result[i].z=coefficients[i]; break;
                case 3: result[i].w=coefficients[i]; break;
            }
        }
    }
    return result;
}

void AdaptLuminance(AdaptationState& state, float current, float delta, float overrideLum) {
    // ASI RVA36890. The first-frame path returns before coefficient uploads.
    const float divisor=std::max(PeFloat(0x3d08850au)/delta,1.0f);
    float adapted=overrideLum;
    if(overrideLum<=0.0f) {
        if(state.firstFrame) {
            state.luminance=current;
            state.firstFrame=false;
            return;
        }
        // ASI100368e4 loads 0x3d75c28f into the result register before
        // 100368f7 skips interpolation for adaptation below that threshold.
        adapted=PeFloat(0x3d75c28fu);
        if(state.luminance>=PeFloat(0x3d75c28fu)) {
            const float alpha=(current-state.luminance<=0.0f ? PeFloat(0x3c75c28fu) : PeFloat(0x3ca3d70au))/divisor;
            adapted=(1.0f-alpha)*state.luminance+alpha*current;
        }
    }
    state.luminance=adapted;
}

float AdaptiveLuminanceCoefficient(float middleGray, float adaptedLuminance) {
    // ASI RVA3ce51..3ce77, constants at RVA4c9d8 and RVA4c764.
    return (middleGray*2.0f)/(adaptedLuminance+PeFloat(0x3a83126fu));
}

float CalculateLuminance(std::span<const std::uint32_t,4096> pixels, unsigned flowState) {
    // ASI RVA367a6..36870: states1/4/5 suppress luminance. The SSE mask at
    // RVA4cb50 is 0xff, so the subsequent eight-bit shift contributes zero.
    if(flowState==1 || flowState==4 || flowState==5) return 0.0f;
    float even[4]{}, odd[4]{};
    for(unsigned i=0;i<4096;i+=8) for(unsigned lane=0;lane<4;++lane) {
        even[lane]+=static_cast<float>(pixels[i+lane]&0xffu)*(1.0f/255.0f);
        odd[lane]+=static_cast<float>(pixels[i+4+lane]&0xffu)*(1.0f/255.0f);
    }
    for(unsigned lane=0;lane<4;++lane) odd[lane]+=even[lane];
    return ((odd[2]+odd[0])+(odd[3]+odd[1]))*(1.0f/4096.0f);
}

void SetHdrParameters(TreatmentParameters& visual, HdrParameters& hdr,
                      float middleGray, float adaptedLum, float threshold, float bloomScale) {
    // ASI RVA3ce40 uploads exposure, bloom scale and HDR enabled. The separate
    // bright-pass producer consumes its threshold through the HDR tone block.
    visual.hdr.y=AdaptiveLuminanceCoefficient(middleGray,adaptedLum);
    visual.hdr.z=bloomScale;
    visual.blur.z=1.0f;
    hdr.tone.x=middleGray;
    hdr.tone.y=adaptedLum;
    hdr.tone.z=threshold;
    hdr.tone.w=bloomScale;
}

void SetVisualLookParameters(TreatmentParameters& output, const VisualLookInputs& input) {
    // ASI RVA3da70 calls RVA3d050 before uploading coefficients and scalars.
    // The third Bezier channel is calculated by the ASI, but the coefficient
    // update consumes only its monochrome/colour channels for this shader.
    std::array<Vector,4> channels{input.monochromeCurve,
        input.useColourBloomCurve ? input.colourCurve : input.monochromeCurve,
        input.useColourBloomCurve ? input.bloomCurve : Vector{},Vector{}};
    auto coefficients=CalculateCurveCoeffs(channels);
    const float mono=input.activeTreatment ? input.monochromeAmount : 0.0f;
    const float colour=input.activeTreatment ? input.colourAmount : 0.0f;
    const float brightness=input.activeTreatment ? input.brightnessPulse : 0.0f;
    const float adapted=input.activeTreatment ? input.adaptedLuminance :
        input.middleGray*2.0f-PeFloat(0x3a83126fu);
    if(!input.activeTreatment) coefficients={};
    const Vector tint{colour*input.colourTint.x,colour*input.colourTint.y,
        colour*input.colourTint.z,0};
    for(unsigned i=0;i<4;++i) {
        const auto c=coefficients[i];
        output.curveCoeffs[i]={mono*c.x,c.y*tint.x,c.y*tint.y,c.y*tint.z};
    }
    output.curveCoeffs[0].x+=1.0f-mono;
    output.visual.z=input.activeTreatment ? input.desaturation : 1.0f;
    output.visual.w=AdaptiveLuminanceCoefficient(input.middleGray,adapted)*(brightness+1.0f);
    if(input.updatePulseParameters) {
        output.visual.x=brightness+1.0f;
        output.visual.y=input.vignettePulse;
    }
}

void SetDepthOfFieldParameters(TreatmentParameters& output, float cameraB4, float cameraB8) {
    // ASI RVA3cf20: focal=2*b4, width=3*b8, scale=width!=0?1/width:0.
    // Enable only when either scaled value exceeds the PE epsilon at4c75c.
    const float focal=cameraB4+cameraB4;
    const float width=cameraB8*3.0f;
    const float epsilon=PeFloat(0x38d1b717u);
    output.depthOfField={focal,width,width!=0.0f ? 1.0f/width : 0.0f,
        focal>epsilon || width>epsilon ? 1.0f : 0.0f};
}

bool UseBranchingTreatment(bool depthOfFieldEnabled, const std::array<float,4>& rawCameraFields) {
    // ASI1003dfc6..1003e032 (also DepthOfFieldIsActive100372e0):
    // COMISS epsilon,raw followed by JB includes unordered values.
    if(!depthOfFieldEnabled) return false;
    const float epsilon=PeFloat(0x38d1b717u);
    for(float value:rawCameraFields) if(!(value<=epsilon)) return true;
    return false;
}

HdrParameters Gaussian13Kernel(unsigned width, unsigned height) {
    // ASI RVA33ed0, tables RVA5fda0/RVA4c130. Preserve the actual table,
    // including its asymmetric weights, rather than replacing it with exp().
    constexpr float offsets[13][2]{{PeFloat(0xbbcccccdu),PeFloat(0x00000000u)},
        {PeFloat(0xbb4ccccdu),PeFloat(0xbbb60b6au)},
        {PeFloat(0xbb4ccccdu),PeFloat(0x00000000u)},
        {PeFloat(0xbb4ccccdu),PeFloat(0x3bb60b6au)},
        {PeFloat(0x00000000u),PeFloat(0xbc360b55u)},
        {PeFloat(0x00000000u),PeFloat(0xbbb60b6au)},
        {PeFloat(0x00000000u),PeFloat(0x00000000u)},
        {PeFloat(0x00000000u),PeFloat(0x3bb60b6au)},
        {PeFloat(0x00000000u),PeFloat(0x3c360b55u)},
        {PeFloat(0x3b4ccccdu),PeFloat(0xbbb60b6au)},
        {PeFloat(0x3b4ccccdu),PeFloat(0x00000000u)},
        {PeFloat(0x3b4ccccdu),PeFloat(0x3bb60b6au)},
        {PeFloat(0x3bcccccdu),PeFloat(0x00000000u)}};
    constexpr float weights[]{PeFloat(0x3ccbd662u),
        PeFloat(0x3d8a8595u),
        PeFloat(0x3de461fau),
        PeFloat(0x3d8a8595u),
        PeFloat(0x3ccbd662u),
        PeFloat(0x3de461fau),
        PeFloat(0x3e3c4546u),
        PeFloat(0x3de461fau),
        PeFloat(0x3ccbd662u),
        PeFloat(0x3d9c6b05u),
        PeFloat(0x3de461fau),
        PeFloat(0x3d8a8595u),
        PeFloat(0x3ccbd662u)};
    HdrParameters result{};
    const float inverseHeight=1.0f/static_cast<float>(height);
    const float scale= inverseHeight*PeFloat(0x43340000u);
    const float aspect=1.0f/(static_cast<float>(width)*inverseHeight);
    for(unsigned i=0;i<13;++i) {
        result.sampleOffsets[i]={(offsets[i][0]*PeFloat(0x3fe38e39u))*(scale*aspect),offsets[i][1]*scale,0,0};
        result.sampleWeights[i]={weights[i],weights[i],weights[i],weights[i]};
    }
    return result;
}

void Bloom16Kernels(float renderWidth, HdrParameters& horizontal, HdrParameters& vertical) {
    // ASI RVA32c8f..32dc0. These are the shipped table values, not a
    // normalized Gaussian; the sixteenth RGB weight is zero and alpha is one.
    constexpr float x[]{PeFloat(0x00000000u),
        PeFloat(0x3bcccccdu),
        PeFloat(0x3c4ccccdu),
        PeFloat(0x3c99999au),
        PeFloat(0x3ccccccdu),
        PeFloat(0x3d000000u),
        PeFloat(0x3d19999au),
        PeFloat(0x3d333333u),
        PeFloat(0xbbcccccdu),
        PeFloat(0xbc4ccccdu),
        PeFloat(0xbc99999au),
        PeFloat(0xbccccccdu),
        PeFloat(0xbd000000u),
        PeFloat(0xbd19999au),
        PeFloat(0xbd333333u),
        PeFloat(0x3b99999au)};
    constexpr float y[]{PeFloat(0x00000000u),
        PeFloat(0x3c360b55u),
        PeFloat(0x3cb60b55u),
        PeFloat(0x3d088880u),
        PeFloat(0x3d360b55u),
        PeFloat(0x3d638e45u),
        PeFloat(0x3d88888du),
        PeFloat(0x3d9f49f8u),
        PeFloat(0xbc360b55u),
        PeFloat(0xbcb60b55u),
        PeFloat(0xbd088880u),
        PeFloat(0xbd360b55u),
        PeFloat(0xbd638e45u),
        PeFloat(0xbd88888du),
        PeFloat(0xbd9f49f8u),
        PeFloat(0x3c088885u)};
    constexpr float weights[]{PeFloat(0x3e882c0au),
        PeFloat(0x3e80d046u),
        PeFloat(0x3e5a137fu),
        PeFloat(0x3e252f7fu),
        PeFloat(0x3ddfeda6u),
        PeFloat(0x3d87d1c9u),
        PeFloat(0x3d136e72u),
        PeFloat(0x3c8f34f1u),
        PeFloat(0x3e80d046u),
        PeFloat(0x3e5a137fu),
        PeFloat(0x3e252f7fu),
        PeFloat(0x3ddfeda6u),
        PeFloat(0x3d87d1c9u),
        PeFloat(0x3d136e72u),
        PeFloat(0x3c8eb0d3u),
        PeFloat(0x00000000u)};
    horizontal={};
    vertical={};
    const float inverseWidth=1.0f/renderWidth;
    for(unsigned i=0;i<16;++i) {
        const float dx=(x[i]*PeFloat(0x3fe38e39u))*inverseWidth;
        horizontal.sampleOffsets[i]={dx,i==15 ? y[15] : 0.0f,0,0};
        vertical.sampleOffsets[i]={i==15 ? dx : 0.0f,y[i],0,0};
        horizontal.sampleWeights[i]=vertical.sampleWeights[i]={weights[i],weights[i],weights[i],1};
    }
}

platform::render::gpu::Extent HdrBaseExtent(platform::render::gpu::Extent size) {
    // ASI10036df4..10036e20 caps the working height and aligns both axes.
    const unsigned height=std::min(size.height,720u);
    const float aspect=static_cast<float>(size.width)/static_cast<float>(size.height);
    return {static_cast<unsigned>(static_cast<float>(height)*aspect)&~7u,height&~7u};
}

namespace {
using Image = platform::render::gpu::Image;
bool Valid(const Targets& t) {
    const Image* resources[]{t.scene,t.depth,t.vignette,t.scaledColour,t.scaledHdr,
        t.defocus,t.bloomScratch[0],t.bloomScratch[1],t.bloom,t.output,t.hdrPrefilter};
    for (const Image* image : resources)
        if (image == nullptr || image->desc.size.width == 0 || image->desc.size.height == 0)
            return false;
    // A pass must never sample its active render attachment.
    if(t.scene->desc.size.height>720 && (!t.hdrResize || !t.hdrResize->desc.size.width ||
       !t.hdrResize->desc.size.height)) return false;
    const Image* outputs[]{t.scaledColour,t.scaledHdr,t.defocus,
        t.bloomScratch[0],t.bloomScratch[1],t.bloom,t.output,t.hdrPrefilter,t.hdrResize};
    for (unsigned i=0;i<std::size(outputs);++i) {
        if(!outputs[i]) continue;
        if(outputs[i]==t.scene || outputs[i]==t.depth || outputs[i]==t.vignette) return false;
        for(unsigned j=0;j<i;++j) if(outputs[i]==outputs[j]) return false;
    }
    return t.scaledColour->desc.size.width==t.scaledHdr->desc.size.width &&
           t.scaledColour->desc.size.height==t.scaledHdr->desc.size.height;
}
Pass Hdr(HdrOperation operation, Image* source, Image* destination,
         const HdrParameters& parameters) {
    Pass pass{};
    pass.target=destination;
    pass.textures[0]=source;
    pass.hdr=parameters;
    pass.hdr.control.x=static_cast<float>(operation);
    return pass;
}
}

static bool PrepareHdrSources(const Targets& t, Submit submit, void* context,bool paired=false) {
    // NicerBlackBloom=1: ASI1003331b..1003335f. The optional720-line
    // resize and half-size blur precede both HDR MRT outputs, not final scene.
    Image* source=t.scene;
    if(source->desc.size.height>720) {
        const auto size=t.hdrResize->desc.size;
        auto resize=Hdr(HdrOperation::Gaussian13,source,t.hdrResize,
            Gaussian13Kernel(size.width*4,size.height*5)); //100336c9..100336da
        if(!submit(context,resize)) return false;
        source=t.hdrResize;
    }
    const auto half=t.hdrPrefilter->desc.size;
    auto prefilter=Hdr(HdrOperation::Gaussian13,source,t.hdrPrefilter,
        Gaussian13Kernel(half.width,half.height)); //10033dd9..10033ddf
    if(!submit(context,prefilter)) return false;
    HdrParameters downscale{};
    // ASI100334b8..10033556 scales the shipped sixteen offsets by the
    // output description. Keep its binary32 constants and operation order.
    const float inverseHeight=1.0f/static_cast<float>(t.scaledColour->desc.size.height);
    const float step=PeFloat(0x3ab60b61u)/inverseHeight;
    const float aspect=1.0f/(static_cast<float>(t.scaledColour->desc.size.width)*inverseHeight);
    constexpr float offsets[]{PeFloat(0xbd088889u),PeFloat(0xbc360b61u),
        PeFloat(0x3c360b61u),PeFloat(0x3d088889u)};
    for(unsigned y=0;y<4;++y) for(unsigned x=0;x<4;++x)
        downscale.sampleOffsets[y*4+x]={
            (aspect*offsets[x])*step,step*offsets[y],0,0};
    Pass pass=Hdr(HdrOperation::Downscale4Mrt,t.hdrPrefilter,t.scaledColour,downscale);
    if(paired) {
        pass.auxiliaryTarget=t.scaledHdr;
        return submit(context,pass);
    }
    if(!submit(context,pass)) return false;
    pass.target=t.scaledHdr;
    pass.hdr.control.y=1.0f;
    if(!submit(context,pass)) return false;
    return true;
}

static bool RenderChain(const Targets& t, const TreatmentParameters& visual, const Kernels& kernels,
            const Vector& tone, Submit submit, void* context, bool sourcesPrepared,bool paired=false,
            bool defocusPrepared=false) {
    if(submit==nullptr || !Valid(t)) return false;
    if(!sourcesPrepared && !PrepareHdrSources(t,submit,context,paired)) return false;
    // xbox360_visualtreatment.frag samples defocus only inside both uniform
    // guards. Test their uploaded binary32 words without changing FP flags;
    // retain the producer for every nonzero value, including NaNs/subnormals.
    const bool needsDefocus=(std::bit_cast<std::uint32_t>(visual.hdr.w)&0x7fffffffu)!=0 &&
        (std::bit_cast<std::uint32_t>(visual.depthOfField.w)&0x7fffffffu)!=0;
    if(needsDefocus && !defocusPrepared && !submit(context,
       Hdr(HdrOperation::Gaussian13,t.scaledColour,t.defocus,kernels.defocus))) return false;
    HdrParameters bright{};
    bright.tone=tone;
    auto pass=Hdr(HdrOperation::BrightPass,t.scaledHdr,t.bloomScratch[0],bright);
    if(!submit(context,pass)) return false;
    pass=Hdr(HdrOperation::Bloom16,t.bloomScratch[0],t.bloomScratch[1],kernels.bloomHorizontal);
    if(!submit(context,pass)) return false;
    pass=Hdr(HdrOperation::Bloom16,t.bloomScratch[1],t.bloom,kernels.bloomVertical);
    if(!submit(context,pass)) return false;
    pass={};
    pass.treatment=true;
    pass.target=t.output;
    // Bind an initialized compatible image even when the uniform guards make
    // this slot unreachable; never expose unwritten/stale defocus contents.
    pass.textures={t.scene,t.scaledColour,t.vignette,t.bloom,
        needsDefocus?t.defocus:t.scaledColour,t.depth};
    pass.visual=visual;
    return submit(context,pass);
}

bool Render(const Targets& t, const TreatmentParameters& visual, const Kernels& kernels,
            const Vector& tone, Submit submit, void* context) {
    return RenderChain(t,visual,kernels,tone,submit,context,false);
}

void ProfileTreatment::Reset() {
    for(auto& image:exposureImages_) image.reset();
    for(auto& shader:exposureShaders_) shader.reset();
    exposureTried_=exposureHistory_=exposurePending_=exposureFrame_=false;
    exposureIndex_=0;
    vertices_.reset();
    for(auto& image:images_) image.reset();
    for(auto& shader:shaders_) shader.reset();
    for(auto& shader:hdrOperations_) shader.reset();
    hdrPaired_.reset();
    device_=nullptr;
    size_={};
    preparedScene_=nullptr;
    preparedDefocus_=false;
}

bool ProfileTreatment::Prepare(platform::render::gpu::Device& device,
        platform::render::gpu::Extent size, const ShaderCode& code) {
    using namespace platform::render::gpu;
    if(size.width==0 || size.height==0 || code.hdrVertex.empty() || code.hdrFragment.empty() ||
       code.treatmentVertex.empty() || code.treatmentFragment.empty()) return false;
    // Preparation is explicit on profile/device/size changes, never per draw.
    ProfileTreatment pending;
    pending.device_=&device;
    pending.size_=size;
    const Extent base=HdrBaseExtent(size);
    if(!base.width || !base.height) return false;
    const Extent reduced{base.width/4,base.height/4};
    for(unsigned i=0;i<pending.images_.size();++i) {
        if(i==9 && size.height<=720) continue;
        // Supplied ASI CreateHdrRenderTargets10036df0..1003706c uses
        // D3DFMT_A8R8G8B8 (0x15), including reduced colour/bloom targets.
        // The original clamps and quantizes between passes through UNORM.
        ImageDesc description{i==9?base:i==8?Extent{base.width/2,base.height/2}:
            i==7 ? Extent{64,64} : i==6?size:reduced,
            Format::BGRA8};
        description.target=true;
        pending.images_[i]=device.CreateImage(description);
        if(!pending.images_[i]) return false;
    }
    pending.shaders_[0]=device.CreateShader({Stage::Vertex,code.hdrVertex,0});
    pending.shaders_[1]=device.CreateShader({Stage::Fragment,code.hdrFragment,sizeof(HdrParameters)});
    pending.shaders_[2]=device.CreateShader({Stage::Vertex,code.treatmentVertex,0});
    pending.shaders_[3]=device.CreateShader({Stage::Fragment,code.treatmentFragment,sizeof(TreatmentParameters)});
    for(const auto& shader:pending.shaders_) if(!shader) return false;
    std::vector<std::uint32_t> specialized;
    for(unsigned operation=0;operation<pending.hdrOperations_.size();++operation) {
        if(!BuildHdrOperationCode(code.hdrFragment,operation,specialized)) break;
        auto shader=device.CreateShader({Stage::Fragment,specialized,sizeof(HdrParameters)});
        // Failure is an optimization miss; the generic shader remains valid.
        if(!shader) break;
        pending.hdrOperations_[operation]=std::move(shader);
    }
    // Optional paired producer: older shader modules/backends retain both
    // original draws. Prepare the variant before any per-frame GPU work.
    if(device.SupportsAuxiliaryColourTarget() &&
       BuildHdrOperationCode(code.hdrFragment,static_cast<unsigned>(HdrOperation::Downscale4Mrt),specialized,true))
        pending.hdrPaired_=device.CreateShader({Stage::Fragment,specialized,sizeof(HdrParameters)});
    pending.vertices_=device.CreateBuffer(sizeof(FullscreenVertex)*4);
    if(!pending.vertices_) return false;
    Reset();
    device_=pending.device_;
    size_=pending.size_;
    images_=std::move(pending.images_);
    shaders_=std::move(pending.shaders_);
    hdrOperations_=std::move(pending.hdrOperations_);
    hdrPaired_=std::move(pending.hdrPaired_);
    vertices_=std::move(pending.vertices_);
    return true;
}

bool ProfileTreatment::ReadLuminance(platform::render::gpu::Image& scene,
                                   std::span<std::uint32_t,4096> pixels,bool measure,
                                   const DefocusPreparation* defocus,const GpuExposureInputs* exposure) {
    exposureFrame_=false;
    preparedScene_=nullptr;
    preparedDefocus_=false;
    if(!device_ || !images_[7] || scene.desc.samples!=1 || scene.desc.depth!=1 ||
       scene.desc.size.width!=size_.width || scene.desc.size.height!=size_.height)
        return false;
    // Internal targets are overwritten during this chain and cannot also be
    // its source. Reject aliases before recording or reading any GPU work.
    for(const auto& image:images_)
        if(image.get()==&scene) return false;
    if(defocus && defocus->input.scene!=&scene) return false;
    const bool copyDepth=defocus && defocus->depthSource.image;
    if(copyDepth) {
        const auto source=defocus->depthSource,destination=defocus->depthDestination;
        if(!destination.image || destination.image!=defocus->input.depth || source.image==destination.image ||
           source.image==&scene || destination.image==&scene)return false;
        for(const auto& image:images_)
            if(image.get()==source.image || image.get()==destination.image)return false;
    }
    std::array<FullscreenVertex,4> vertices{};
    for(unsigned i=0;i<4;++i) {
        const float u=(i&1u) ? 1.0f : 0.0f;
        const float v=(i&2u) ? 1.0f : 0.0f;
        vertices[i].position={u*2.0f-1.0f,1.0f-v*2.0f,0,1};
        vertices[i].coordinates[0]={u,v,0,0};
    }
    if(!device_->Upload(*vertices_,0,std::as_bytes(std::span(vertices)))) return false;
    // ASI100302c7 prepares the HDR colour bank before10030340 measures it;
    // CalculateLuminance100366b7 samples that same scaledColour10061148.
    Targets sources{};
    sources.scene=&scene;
    sources.scaledColour=images_[0].get(); sources.scaledHdr=images_[1].get();
    sources.hdrPrefilter=images_[8].get(); sources.hdrResize=images_[9].get();
    if(!PrepareHdrSources(sources,&SubmitPass,this,hdrPaired_!=nullptr)) return false;
    if(measure) {
        HdrParameters luminance{};
        // CalculateLuminance ASI RVA365e9..36666 uploads this fixed 3x3 kernel.
        const float step=PeFloat(0x3baaaaa4u);
        for(unsigned x=0;x<3;++x) for(unsigned y=0;y<3;++y)
            luminance.sampleOffsets[x*3+y]={(static_cast<float>(x)-1.0f)*step,
                (static_cast<float>(y)-1.0f)*step,0,0};
        auto pass=Hdr(HdrOperation::SampleLuminance9,images_[0].get(),images_[7].get(),luminance);
        if(!SubmitPass(this,pass)) return false;
    }
    const bool needsEarly=defocus && defocus->prepareDefocus && (std::bit_cast<std::uint32_t>(defocus->visual.hdr.w)&0x7fffffffu)!=0 &&
       (std::bit_cast<std::uint32_t>(defocus->visual.depthOfField.w)&0x7fffffffu)!=0;
    const bool ticket=!exposure && measure && (needsEarly || copyDepth);
    if(ticket && !device_->BeginReadback({images_[7].get()},pixels.data(),64*4))return false;
    struct FinishTicket {
        platform::render::gpu::Device* device;
        ~FinishTicket() { if(device)device->FinishReadback(); }
    } finish{ticket?device_:nullptr};
    // Luminance only samples colour. Resolve the same native depth surface in
    // the following queue submission before the final treatment samples it.
    if(copyDepth && !device_->Copy(defocus->depthSource,nullptr,defocus->depthDestination,nullptr,false))return false;
    if(needsEarly) {
        // Use the final native quad, not the independent luminance quad.
        if(!device_->Upload(*vertices_,0,std::as_bytes(std::span(defocus->input.vertices)))) return false;
        if(!SubmitPass(this,Hdr(HdrOperation::Gaussian13,images_[0].get(),images_[2].get(),
            defocus->kernels.defocus))) return false;
        preparedDefocus_=true;
    }
    if(ticket) {
        finish.device=nullptr;
        if(!device_->FinishReadback())return false;
    } else if(!exposure && measure && !device_->Readback({images_[7].get()},pixels.data(),64*4))return false;
    if(exposure) {
        if(needsEarly && !device_->Upload(*vertices_,0,std::as_bytes(std::span(vertices)))) return false;
        if(!AdvanceExposure(*exposure,measure)) return false;
    }
    preparedScene_=&scene;
    return true;
}

bool ProfileTreatment::PrepareGpuExposure() {
    using namespace platform::render::gpu;
    if(exposureTried_) return exposureShaders_[5]!=nullptr;
    exposureTried_=true;
    if(!device_ || !vertices_) return false;
    std::array<std::unique_ptr<Image>,4> images;
    std::array<std::unique_ptr<Shader>,6> shaders;
    for(unsigned i=0;i<4;++i) {
        ImageDesc desc{i==0?Extent{8,1}:Extent{1,1},i<2?Format::R32F:Format::RGBA32F};
        desc.target=true;
        images[i]=device_->CreateImage(desc);
        if(!images[i]) return false;
    }
    const std::array<float,8> zero{};
    for(unsigned i=0;i<2;++i)
        if(!device_->Upload(*images[i],0,0,zero.data(),i==0?32:4)) return false;
    const std::array<float,4> initial{0.13f,0.0f,0.0f,1.0f};
    for(unsigned i=2;i<4;++i)
        if(!device_->Upload(*images[i],0,0,initial.data(),16)) return false;
    for(unsigned i=0;i<5;++i) {
        const auto code=platform::render::assets::XboxExposureCode(i);
        if(code.empty()) return false;
        shaders[i]=device_->CreateShader({Stage::Fragment,code,i==2?48u:i==3?sizeof(HdrParameters):i==4?sizeof(TreatmentParameters):0u});
        if(!shaders[i]) return false;
    }
    std::vector<std::uint32_t> specialized;
    if(!BuildHdrOperationCode(platform::render::assets::XboxExposureCode(3),7,specialized)) return false;
    shaders[5]=device_->CreateShader({Stage::Fragment,specialized,sizeof(HdrParameters)});
    if(!shaders[5]) return false;
    exposureImages_=std::move(images);
    exposureShaders_=std::move(shaders);
    return true;
}

bool ProfileTreatment::SubmitExposure(unsigned shader,platform::render::gpu::Image& target,
        platform::render::gpu::Image* input,platform::render::gpu::Image* previous,
        std::span<const std::byte> uniforms) {
    using namespace platform::render::gpu;
    if(!device_ || shader>=3 || !exposureShaders_[shader] || &target==input || &target==previous) return false;
    for(unsigned i=0;i<32;++i) device_->SetTexture(i,nullptr);
    device_->SetTarget({&target},{});
    device_->SetViewport({0,0,target.desc.size.width,target.desc.size.height,0,1});
    PipelineState state{};
    state.raster.cull=CullMode::None;
    state.depth.test=false;state.depth.write=false;
    state.blend.enabled=false;state.blend.colourMask=15;
    device_->SetPipelineState(state);
    SamplerDesc sampler{};
    sampler.addressU=sampler.addressV=sampler.addressW=AddressMode::Clamp;
    device_->SetTexture(16,input);device_->SetSampler(16,sampler);
    device_->SetTexture(17,previous);device_->SetSampler(17,sampler);
    const std::array<VertexAttribute,2> attributes{{{0,0,0,4,VertexAttribute::Type::Float,false,false},
        {0,16,1,4,VertexAttribute::Type::Float,false,false}}};
    device_->SetVertexLayout(attributes);
    device_->SetVertexStream(0,vertices_.get(),0,sizeof(FullscreenVertex));
    device_->SetIndexBuffer(nullptr,false);
    device_->SetShaders(shaders_[0].get(),exposureShaders_[shader].get());
    if(!uniforms.empty()) device_->SetUniforms(Stage::Fragment,uniforms);
    return device_->Draw(Primitive::TriangleStrip,0,4);
}

bool ProfileTreatment::AdvanceExposure(const GpuExposureInputs& input,bool measure) {
    if(!exposureShaders_[5]) return false;
    if(measure && (!SubmitExposure(0,*exposureImages_[0],images_[7].get(),nullptr) ||
       !SubmitExposure(1,*exposureImages_[1],exposureImages_[0].get(),nullptr))) return false;
    struct alignas(16) Inputs {Vector state,options,control;};
    const Inputs uniforms{{input.previous.luminance,0,input.delta,input.overrideLuminance},
        {input.middleGray,input.previous.firstFrame?1.0f:0.0f,exposureHistory_?1.0f:0.0f,measure?1.0f:0.0f},
        {input.visualMultiplier,input.inactiveVisual,input.activeTreatment?1.0f:0.0f,0}};
    const unsigned next=exposureIndex_^1u;
    if(!SubmitExposure(2,*exposureImages_[2+next],exposureImages_[1].get(),
        exposureImages_[2+exposureIndex_].get(),std::as_bytes(std::span(&uniforms,1)))) return false;
    exposureIndex_=next;
    exposureHistory_=exposurePending_=exposureFrame_=true;
    // An unsupported/busy owned ticket retains the ordinary exact mirror fallback.
    device_->BeginReadback({exposureImages_[2+exposureIndex_].get()},nullptr,16);
    return true;
}

bool ProfileTreatment::SynchronizeExposure(AdaptationState& state) {
    if(!exposurePending_) return true;
    if(!device_ || !exposureHistory_ || !exposureImages_[2+exposureIndex_]) return false;
    std::array<float,4> words{};
    if(!device_->Readback({exposureImages_[2+exposureIndex_].get()},words.data(),16)) return false;
    const auto luminance=std::bit_cast<std::uint32_t>(words[0]);
    const auto first=std::bit_cast<std::uint32_t>(words[3]);
    // Never publish a stale mirror after an unsupported arithmetic result.
    if(luminance>std::bit_cast<std::uint32_t>(16.0f) || (first!=0 && first!=0x3f800000u)) return false;
    state.luminance=words[0];state.firstFrame=first!=0;
    exposurePending_=false;
    return true;
}

bool ProfileTreatment::Present(platform::render::gpu::Image& scene,
                               platform::render::gpu::Surface destination) {
    if(!device_ || !vertices_ || !destination.image || destination.level!=0 || destination.layer!=0 ||
       &scene==destination.image || scene.desc.samples!=1 || scene.desc.depth!=1 ||
       scene.desc.size.width!=size_.width || scene.desc.size.height!=size_.height ||
       destination.image->desc.size.width!=size_.width || destination.image->desc.size.height!=size_.height)
        return false;
    std::array<FullscreenVertex,4> vertices{};
    for(unsigned i=0;i<4;++i) {
        const float u=(i&1u)?1.0f:0.0f;
        const float v=(i&2u)?1.0f:0.0f;
        vertices[i].position={u*2.0f-1.0f,1.0f-v*2.0f,0,1};
        vertices[i].coordinates[0]={u,v,0,0};
    }
    if(!device_->Upload(*vertices_,0,std::as_bytes(std::span(vertices)))) return false;
    return SubmitPass(this,Hdr(HdrOperation::Copy,&scene,destination.image,{}));
}

bool ProfileTreatment::SubmitPass(void* context, const Pass& pass) {
    using namespace platform::render::gpu;
    auto& owner=*static_cast<ProfileTreatment*>(context);
    Device& device=*owner.device_;
    // Clear prior textures before replacing an attachment; no feedback from the
    // previous pass is allowed even in texture slots unused by the next shader.
    for(unsigned i=0;i<32;++i) device.SetTexture(i,nullptr);
    device.SetTarget({pass.target},{});
    const Extent extent=pass.target->desc.size;
    device.SetViewport({0,0,extent.width,extent.height,0.0f,1.0f});
    PipelineState state{};
    state.raster.cull=CullMode::None;
    state.raster.multisample=pass.target->desc.samples>1;
    state.depth.test=false;
    state.depth.write=false;
    state.blend.enabled=false;
    state.blend.colourMask=15;
    device.SetPipelineState(state);
    SamplerDesc sampler{};
    sampler.addressU=AddressMode::Clamp;
    sampler.addressV=AddressMode::Clamp;
    sampler.addressW=AddressMode::Clamp;
    for(unsigned i=0;i<6;++i) {
        device.SetTexture(16+i,pass.textures[i]);
        sampler.addressV=pass.treatment && i==2?AddressMode::Repeat:AddressMode::Clamp;
        device.SetSampler(16+i,sampler);
    }
    std::array<VertexAttribute,9> attributes{};
    const unsigned count=pass.treatment?9:2;
    for(unsigned i=0;i<count;++i) attributes[i]={0,i*16,i,4,VertexAttribute::Type::Float,false,false};
    device.SetVertexLayout(std::span<const VertexAttribute>(attributes.data(),count));
    device.SetVertexStream(0,owner.vertices_.get(),0,sizeof(FullscreenVertex));
    device.SetIndexBuffer(nullptr,false);
    const unsigned offset=pass.treatment?2:0;
    auto* fragment=owner.shaders_[offset+1].get();
    if(pass.auxiliaryTarget) {
        if(pass.treatment || !owner.hdrPaired_) return false;
        fragment=owner.hdrPaired_.get();
    } else if(!pass.treatment) {
        const unsigned operation=HdrOperationIndex(pass.hdr.control.x);
        if(operation<owner.hdrOperations_.size() && owner.hdrOperations_[operation])
            fragment=owner.hdrOperations_[operation].get();
    }
    const unsigned operation=pass.treatment?0:HdrOperationIndex(pass.hdr.control.x);
    if(owner.exposureFrame_ && (pass.treatment || operation==7 || operation==9)) {
        fragment=owner.exposureShaders_[pass.treatment?4:operation==7?5:3].get();
        device.SetTexture(22,owner.exposureImages_[2+owner.exposureIndex_].get());
        device.SetSampler(22,sampler);
    }
    device.SetShaders(owner.shaders_[offset].get(),fragment);
    if(pass.treatment) device.SetUniforms(Stage::Fragment,
        std::as_bytes(std::span<const TreatmentParameters>(&pass.visual,1)));
    else device.SetUniforms(Stage::Fragment,
        std::as_bytes(std::span<const HdrParameters>(&pass.hdr,1)));
    return pass.auxiliaryTarget ? device.DrawWithAuxiliaryColourTarget(
        {pass.auxiliaryTarget},Primitive::TriangleStrip,0,4) : device.Draw(Primitive::TriangleStrip,0,4);
}

bool ProfileTreatment::Render(const FrameInputs& input, const TreatmentParameters& parameters,
        const Kernels& kernels, const Vector& tone) {
    const bool sourcesPrepared=preparedScene_ && preparedScene_==input.scene;
    const bool defocusPrepared=sourcesPrepared && preparedDefocus_;
    exposureFrame_=exposureFrame_ && sourcesPrepared;
    struct EndExposure { bool& flag; ~EndExposure() { flag=false; } } endExposure{exposureFrame_};
    preparedScene_=nullptr;
    if(device_==nullptr || !vertices_ || input.scene==nullptr || input.depth==nullptr ||
       input.vignette==nullptr || input.scene->desc.size.width!=size_.width ||
       input.scene->desc.size.height!=size_.height) return false;
    if(!device_->Upload(*vertices_,0,std::as_bytes(std::span(input.vertices)))) return false;
    Targets targets{input.scene,input.depth,input.vignette,images_[0].get(),images_[1].get(),
        images_[2].get(),{images_[3].get(),images_[4].get()},images_[5].get(),images_[6].get(),
        images_[8].get(),images_[9].get()};
    return RenderChain(targets,parameters,kernels,tone,&SubmitPass,this,sourcesPrepared,hdrPaired_!=nullptr,defocusPrepared);
}
} // namespace nfs::render::xbox360
