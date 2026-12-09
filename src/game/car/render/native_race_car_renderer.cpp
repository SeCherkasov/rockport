#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/render/lighting/vehicle_flare_trail.h"
#include "platform/game_directory.h"
#include "game/car/render/native_race_car_renderer.h"
#include "game/car/render/native_damage_part_visibility.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/car/render/native_vehicle_skin.h"
#include "game/car/render/native_vehicle_decals.h"
#include "game/car/render/native_vehicle_flares.h"
#include "game/attrib/images/native_attribute_image.h"
#include "game/file/archives/shared_immutable_resource.h"
#include "game/file/archives/resource_bundle.h"
#include "core/hash.h"
#include "platform/render.h"
#include "platform/native_frontend_window.h"
#include "platform/native_video_settings.h"
#include "game/frontend/engine/native_garage_renderer.h"
#include "game/render/resources/texture_archive.h"

#include "game/attrib/images/native_attribute_access.h"
#include "game/car/render/car_effect_marker_catalog.h"
#include <algorithm>
#include <cstring>
#include <bit>
#include <cmath>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace nfs::car {
// CPU-only source. Each renderer copies its records into a private archive
// before any image upload; the weak provider retains no session resources.
struct SharedVehicleTextures {render::TextureArchive archive;};
namespace {
unsigned Key(std::string_view text) {
    unsigned key=0xffffffffu;for(unsigned char c:text) key=key*33u+c;return key;
}
std::string Upper(std::string_view text) {
    std::string result(text);for(char& c:result) if(c>='a'&&c<='z') c+='A'-'a';return result;
}
std::filesystem::path Resource(const std::filesystem::path& root,std::string_view relative) {
    auto current=root;
    for(const auto& component:std::filesystem::path(relative)) {
        auto next=current/component;std::error_code ec;
        if(!std::filesystem::exists(next,ec)) {
            for(std::filesystem::directory_iterator it(current,ec),end;!ec&&it!=end;it.increment(ec))
                if(Upper(it->path().filename().string())==Upper(component.string())) {next=it->path();break;}
        }
        current=std::move(next);
    }
    return current;
}
const NativeVehicleMatrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
// Solid X-forward/Y-left/Z-up to driving X-right/Y-up/Z-forward.
const NativeVehicleMatrix modelToDriving{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
NativeVehicleMatrix Product(const NativeVehicleMatrix& a,const NativeVehicleMatrix& b) {
    NativeVehicleMatrix out;platform::render::MatrixMultiply(out.data(),a.data(),b.data());return out;
}
}
struct NativeRaceCarRenderer::State {
    // Retain immutable sources for the session's vehicle preparation. The
    // shared provider holds weak references; ride/GPU state stays per owner.
    std::shared_ptr<const attrib::NativeAttributeAccess> attributes;
    std::shared_ptr<const frontend::native::NativeCarPartResolver> parts;
    std::vector<std::shared_ptr<const SharedVehicleTextures>> sharedTextureSources;
    unsigned carLod=1;
    unsigned gaugeStyle=0,nitrousGroup=0;
    struct EffectAnchor {unsigned draw;NativeVehicleMatrix local;};
    std::vector<EffectAnchor> nitrousAnchors;
    render::SolidArchive geometry;
    render::TextureArchive textures;
    std::vector<unsigned> slots;
    std::vector<NativeDamagePartRole> damageRoles;
    std::vector<std::uint8_t> visible;
    unsigned zoneDamage=0;
    bool damagePrepared=false;
    std::vector<NativeVehicleMatrix> worlds, accessoryFrames;
    std::array<NativeVehicleMatrix,9> geometryFrames;
    std::array<std::array<float,3>,4> visualWheelCenters;
    frontend::native::NativeGarageRenderer renderer;
    std::vector<NativeVehicleWindowTexture> windowTextures;
    std::vector<std::pair<unsigned,unsigned>> windowAliases;
    std::vector<NativeVehicleLightTexture> lightTextures;
    std::vector<std::pair<unsigned,unsigned>> lightAliases;
    unsigned lightFlags=0,heldLightFlags=0;
    NativeVehicleFlares flares;
    NativeVehicleMatrix flareBody{};
};
NativeRaceCarRenderer::NativeRaceCarRenderer()=default;
NativeRaceCarRenderer::~NativeRaceCarRenderer()=default;
unsigned NativeRaceCarRenderer::GaugeStyle()const{return state_?state_->gaugeStyle:0;}


bool NativeRaceCarRenderer::Loaded()const{return bool(state_);}
bool NativeRaceCarRenderer::Load(platform::frontend::Window& window,
        const std::filesystem::path& root,std::string_view modelName,std::span<const std::int16_t> parts,
        const NativeVehicleLighting& lighting,std::string& error) {
    if(modelName.empty() || modelName.find_first_of("/\\:")!=std::string_view::npos || parts.size()!=139) {
        error="invalid native race ride";return false;
    }
    auto next=std::make_unique<State>();
    next->carLod=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarLod);
    const std::string model=Upper(modelName);
    const auto carRoot=Resource(root,"CARS/"+model);
    const auto geometry=Resource(carRoot,"GEOMETRY.BIN");
    const auto appendSharedTextures=[&](const std::filesystem::path& texture) {
        auto source=file::ShareImmutableResource<SharedVehicleTextures>(texture,
            [&](auto& value,std::string& why){return value.archive.Load(texture,why);},error);
        if(!source || !next->textures.AppendDecoded(source->archive,error))return false;
        next->sharedTextureSources.push_back(std::move(source));
        return true;
    };
    if(!next->geometry.Load(geometry,error) ||
       !appendSharedTextures(Resource(root,"CARS/TEXTURES.BIN")) ||
       !next->textures.Load(Resource(carRoot,"TEXTURES.BIN"),error)) return false;
    const auto attributePath=Resource(root,"GLOBAL/attributes.bin");
    next->attributes=file::ShareImmutableResource<attrib::NativeAttributeAccess>(attributePath,
        [&](auto& value,std::string& why){return value.image.Load(attributePath,"db",why);},error);
    if(!next->attributes)return false;
    const auto& attributes=next->attributes->image;
    std::string lower=model;
    for(char& c:lower) if(c>='A'&&c<='Z') c+='a'-'A';
    const auto* ecar=attributes.Find(0xa5b543b7u,::nfs::HashString(lower.c_str()));
    if(!ecar || !attributes.Range(ecar->base,0x120)) {error="missing race car wheel render layout";return false;}
    // Read the same inherited ecar CollectionRef as Get_60CEC115732AF0.
    const auto nitrous=next->attributes->Value(*ecar,0x60cec115u);
    if(attributes.Range(nitrous,12))next->nitrousGroup=attributes.Word(nitrous+4);
    const auto value=[&](unsigned offset) {return std::bit_cast<float>(attributes.Word(ecar->base+offset));};
    next->geometryFrames[0]=modelToDriving;
    next->parts=file::ShareImmutableResource<frontend::native::NativeCarPartResolver>(
        root/"GLOBAL/GLOBALB.BUN",
        [&](auto& value,std::string& why){return value.Load(root,why);},error);
    if(!next->parts)return false;
    const auto& resolver=*next->parts;
    //5910E0 loads profile parts through Fill56F2B0/SetPart756E90. The
    // body generates these read-only runtime slots; raw save words do not.
    std::array<std::int16_t,139> runtimeParts;
    std::copy(parts.begin(),parts.end(),runtimeParts.begin());
    if(!resolver.RebuildBodyDependentParts(model,runtimeParts,error))return false;
    parts=runtimeParts;
    next->gaugeStyle=resolver.TaggedValue(parts[132],Key("HUDINDEX"));
    if(!next->flares.Load(root,error,resolver.RenderKind(model),lighting.sharedTextures))return false;
    const auto paint=int(parts[76]);
    const auto paintKey=resolver.TaggedValue(paint,0x6ba02c05u);
    struct Selection {unsigned key,slot;NativeDamagePartRole role;};
    std::vector<Selection> selected;
    std::unordered_map<unsigned,std::size_t> bodyKeys;
    bool missing=false;
    NativeVehicleDecals decals;
    if(!BuildVehicleDecalTextures(resolver,parts,decals,error) ||
       !LoadVehicleDecalTextures(root,decals,next->textures,error))return false;
    for(unsigned slot=0;slot<76;++slot) {
        // CarViewRenderer 74EC4F draws the driver with the body in driving
        // state. Model 33h has a separate, initially clear driver mask.
        if(slot==43 && resolver.ModelIndex(model)==0x33) continue;
        // RideInfo739A70 selects capability-carLod, with the native PC
        // capability equal to one. Keep the high-detail fallback for parts
        // without a separately authored lower-detail solid.
        unsigned key=resolver.ModelKey(parts[slot],0,1-next->carLod);
        if(!key)key=resolver.ModelKey(parts[slot],0,0);
        if(!key) continue;
        NativeDamagePartRole role;role.Include(slot);
        if(slot<70 && slot!=66 && slot!=67 && slot!=24 && slot!=34){
            const auto [at,inserted]=bodyKeys.emplace(key,selected.size());
            if(!inserted){
                auto& prior=selected[at->second];
                // Preserve the original ordinary owner, including its accessory
                // transform and marker priority, when a DAMAGE0 key aliases it.
                if(!prior.role.ordinary&&role.ordinary)prior.slot=slot;
                prior.role.Include(slot);continue;
            }
        }
        selected.push_back({key,slot,role});
        missing=missing || !next->geometry.Find(key);
    }
    std::stable_sort(selected.begin(),selected.end(),[](const auto& a,const auto& b){return a.slot<b.slot;});
    std::vector<std::filesystem::path> materialPaths{Resource(root,"GLOBAL/GlobalB.lzc"),geometry};
    if(missing) {
        std::vector<std::uint32_t> sharedKeys;
        sharedKeys.reserve(selected.size()+3);
        for(const auto& part:selected)sharedKeys.push_back(part.key);
        // 74ED84 and 74D780 also read base-LOD accessory and wheel markers.
        for(unsigned slot:{0u,66u,67u})sharedKeys.push_back(resolver.ModelKey(parts[slot],0,0));
        std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/race-vehicle-bundles.txt"));
        if(!manifest){error="cannot open shared race vehicle bundles";return false;}
        std::string line;
        while(std::getline(manifest,line)) {
            std::istringstream row(line);std::string solidPath,texturePath;
            if(!(row>>solidPath)||solidPath.starts_with('#')) continue;
            if(!(row>>texturePath)){error="invalid shared race vehicle bundle";return false;}
            const auto shared=Resource(root,solidPath);
            {
                file::ResourceBundle solidBundle;
                if(!solidBundle.Read(shared,error) ||
                   !next->geometry.RegisterBundle(solidBundle.Bytes(),error,sharedKeys))return false;
            }
            const auto texture=Resource(root,texturePath);
            if(!appendSharedTextures(texture))return false;
            materialPaths.push_back(shared);
            bool complete=true;for(auto part:selected) complete=complete && next->geometry.Find(part.key);
            if(complete)break;
        }
    }
    // Rebuild755800 treats a missing optional solid as an empty slot.
    std::erase_if(selected,[&](auto part){return !next->geometry.Find(part.key);});
    for(const auto pair:{std::pair{66u,67u},std::pair{24u,34u}}) {
        const auto front=std::find_if(selected.begin(),selected.end(),[&](auto part){return part.slot==pair.first;});
        const bool rear=std::any_of(selected.begin(),selected.end(),[&](auto part){return part.slot==pair.second;});
        if(front!=selected.end() && !rear)selected.push_back({front->key,pair.second,front->role});
    }
    // Rebuild755800 obtains the dimensions from each selected tire solid.
    std::array<float,2> baseWidths{0.225f,0.225f},baseRadii{0.32f,0.32f},markers{};
    for(const auto& part:selected) {
        if(part.slot!=66 && part.slot!=67) continue;
        const auto* tire=next->geometry.Find(part.key);
        if(!tire) continue;
        const unsigned axle=part.slot-66;
        baseWidths[axle]=std::abs(tire->maximum[1]-tire->minimum[1]);
        baseRadii[axle]=0.5f*std::abs(tire->maximum[0]-tire->minimum[0]);
    }
    bool hasRearMarker=false;
    for(unsigned axle=0;axle<2;++axle) {
        const auto* tire=next->geometry.Find(resolver.ModelKey(parts[66+axle],0,0));
        if(!tire) continue;
        for(const auto& marker:tire->markers) {
            unsigned key;
            std::memcpy(&key,marker.data(),4);
            if(key!=(axle?0xb2e13a0du:0xa4ccd4acu)) continue;
            std::memcpy(&markers[axle],marker.data()+0x44,4);
            if(axle) hasRearMarker=true;
            break;
        }
    }
    if(!hasRearMarker) markers[1]=markers[0];
    const unsigned kit=resolver.TaggedValue(parts[23],0x796c0cb0u);
    const auto arrayCount=[&](unsigned offset) {return attributes.Word(ecar->base+offset)>>16;};
    for(unsigned i=0;i<4;++i) {
        const auto axle=i/2;
        const float measured=i<arrayCount(0xd4) && kit<arrayCount(0x50)
            ? value(0xdc+i*4)*value(0x58+kit*8+axle*4) : 0.f;
        const float trailing=value(0x1c+i*16);
        const float baseWidth=baseWidths[axle],baseRadius=baseRadii[axle];
        // UpdateWheelYRenderOffset 74D780 uses unit scale for an absent dimension.
        const float scale=measured>0 && baseWidth>0 ? measured/baseWidth : 1.f;
        const float width=scale*baseWidth;
        const float radius=trailing>0 && baseRadius>0 ? trailing/baseRadius : 1.f;
        const float camber=value(axle==0?0xf0:0xf8);
        const unsigned offsetArray=axle?0x100:0x10e;
        const float kitOffset=kit<arrayCount(offsetArray)
            ? (attributes.Word(ecar->base+offsetArray+8+kit)&255u)*0.001f : 0.f;
        const float corner=i<arrayCount(0)?value(0x14+i*16):0.f;
        const float edge=corner+(corner<0?-kitOffset:kitOffset);
        // PrepareWheelFrames 74EF4A: ecar corners are the outer tire faces;
        // the axle owns their lateral position, independently of contact anchors.
        next->visualWheelCenters[i]={-edge+(edge>0?width*.5f:-width*.5f),-camber*.03f,value(0x10+i*16)};
        if(!std::isfinite(measured) || !std::isfinite(trailing) || !std::isfinite(camber)) {
            error="invalid race car wheel render dimensions";return false;
        }
        auto pivot=identity,side=identity,tilt=identity;
        pivot[0]=pivot[10]=radius;pivot[5]=scale;pivot[13]=-width*0.5f;
        if(i==0 || i==3) side[0]=side[5]=-1;
        const float angle=camber*(i==1 || i==2?-1:1)*0.017453292519943295f;
        tilt[5]=tilt[10]=std::cos(angle);tilt[6]=std::sin(angle);tilt[9]=-tilt[6];
        next->geometryFrames[1+i]=Product(Product(Product(pivot,side),tilt),modelToDriving);
        pivot=identity;if(markers[axle]!=0) pivot[13]=markers[axle]*scale-width*0.5f;
        side[0]=1;
        next->geometryFrames[5+i]=Product(Product(Product(pivot,side),tilt),modelToDriving);
    }
    std::vector<NativeVehicleDraw> draws;
    // SubmitAccessories 74ED84 and Rebuild755800 use base-solid markers.
    const auto accessoryFrame=[&](unsigned slot) {
        NativeVehicleMatrix frame=identity;
        if(slot!=44 && slot!=62) return frame;
        const auto* base=next->geometry.Find(resolver.ModelKey(parts[0],0,0));
        if(!base || (slot==44 && !resolver.AttachmentLevel(parts[44]))) return frame;
        unsigned key=slot==44?0xc93b73fdu:0x90c81258u;
        if(slot==44 && resolver.TaggedValue(parts[44],0x09163fa0u))
            for(const auto& marker:base->markers) {
                unsigned hash;std::memcpy(&hash,marker.data(),4);
                if(hash==0xf0a9f3cfu)key=hash;
            }
        for(const auto& marker:base->markers) {
            unsigned hash;std::memcpy(&hash,marker.data(),4);
            if(hash==key)std::memcpy(frame.data(),marker.data()+0x10,64);
        }
        return frame;
    };
    // All archives have finished appending before pointers enter GPU owners.
    for(const auto& selection:selected) {
        const auto* solid=next->geometry.Find(selection.key);
        if(!solid){error="missing selected race vehicle model: "+std::to_string(selection.key);return false;}
        const auto add=[&](unsigned frame){
            // CollectMarkers7445C0 scans the selected part models, preserving
            // each full authored marker matrix; no guessed exhaust offsets.
            for(const auto& marker:solid->markers){
                unsigned key;std::memcpy(&key,marker.data(),4);
                const auto& wanted=kPrimaryCarEffectMarkers;
                if(std::find(wanted.hashes,wanted.hashes+wanted.count,key)==wanted.hashes+wanted.count)continue;
                State::EffectAnchor anchor{unsigned(draws.size()),{}};
                std::memcpy(anchor.local.data(),marker.data()+0x10,64);
                next->nitrousAnchors.push_back(anchor);
            }
            const auto local=Product(accessoryFrame(selection.slot),next->geometryFrames[frame]);
            next->flares.AddModel(*solid,selection.slot,unsigned(draws.size()),&local,true);
            draws.push_back({solid,identity,selection.slot>=70?std::span<const std::pair<unsigned,unsigned>>(decals[selection.slot-70]):std::span<const std::pair<unsigned,unsigned>>{},selection.slot<70});
            next->slots.push_back(frame);next->accessoryFrames.push_back(accessoryFrame(selection.slot));
            next->damageRoles.push_back(selection.role);
        };
        if(selection.slot==66){add(1);add(2);}
        else if(selection.slot==67){add(3);add(4);}
        else if(selection.slot==24){add(5);add(6);}
        else if(selection.slot==34){add(7);add(8);}
        else add(0);
    }
    NativeVehicleSkin skin;
    std::vector<unsigned> pixels;
    const std::array<int,4> swatches{parts[79],parts[80],parts[81],parts[82]};
    const render::TextureAsset* skinTarget=nullptr;
    if(!ResolveVehicleSkinTarget(resolver,model,parts[77],next->textures,nullptr,skinTarget,error))return false;
    if(!ComposeVehicleSkin(resolver,paint,parts[77],swatches,Resource(carRoot,"VINYLS.BIN"),model,
            skinTarget,skin,pixels,error))return false;
    const auto windowTintKey=resolver.TaggedValue(parts[131],0x6ba02c05u);
    const auto rimPaintKey=resolver.TaggedValue(parts[78],0x6ba02c05u);
    if(!BuildVehicleTextureBindings(resolver,model,parts,next->lightTextures,&next->windowTextures,error))return false;
    // CarTextureBinding can select either authored image after initialization.
    // Keep both states resident, independently of the initial off aliases.
    for(const auto& binding:next->lightTextures)for(unsigned key:{binding.off,binding.on})
        if(next->textures.Find(key) && !next->textures.EnsureImage(window.Device(),key,error))return false;
    SelectVehicleLightTextureAliases(next->lightTextures,0,0,next->lightAliases);
    for(const auto& variant:next->windowTextures)
        if(next->textures.Find(variant.damaged)&&!next->textures.EnsureImage(window.Device(),variant.damaged,error))return false;
    SelectVehicleWindowTextureAliases(next->windowTextures,0,next->windowAliases);
    auto initialAliases=next->lightAliases;
    initialAliases.insert(initialAliases.end(),next->windowAliases.begin(),next->windowAliases.end());
    if(!next->renderer.InitializeVehicle(window,next->textures,draws,materialPaths,lighting,paintKey,error,&skin,windowTintKey,initialAliases,rimPaintKey)) return false;
    if(!next->flares.PrepareGpu(window,error))return false;
    next->worlds.resize(next->slots.size());
    next->visible.reserve(next->damageRoles.size());
    for(const auto& role:next->damageRoles)next->visible.push_back(role.Visible(0));
    if(!next->renderer.SetVehicleModelVisibility(next->visible,error))return false;
    next->flares.SetModelVisibility(next->visible);next->damagePrepared=true;
    state_=std::move(next);return true;
}
bool NativeRaceCarRenderer::ApplyDamageVisibility(unsigned zones,std::string& error){
    if(state_->damagePrepared&&state_->zoneDamage==zones)return true;
    state_->visible.resize(state_->damageRoles.size());
    for(unsigned i=0;i<state_->visible.size();++i)state_->visible[i]=state_->damageRoles[i].Visible(zones);
    if(!state_->renderer.SetVehicleModelVisibility(state_->visible,error))return false;
    state_->flares.SetModelVisibility(state_->visible);
    SelectVehicleWindowTextureAliases(state_->windowTextures,zones,state_->windowAliases);
    state_->renderer.SetVehicleTextureAliases(state_->windowAliases);
    state_->zoneDamage=zones;state_->damagePrepared=true;return true;
}
bool NativeRaceCarRenderer::UpdatePose(std::span<const NativeVehicleMatrix,9> frames,
        std::span<const std::array<float,3>> anchors,std::span<const float> modelPivot,std::string& error,unsigned zoneDamage){
    if(!anchors.empty() && anchors.size()!=4) {error="invalid physical wheel anchor count";return false;}
    if(!modelPivot.empty() && modelPivot.size()!=3) {error="invalid model pivot size";return false;}
    if(!ApplyDamageVisibility(zoneDamage,error))return false;
    auto body=frames[0];
    // VehicleRenderConn::GetRenderMatrix 738B40 subtracts the rotated
    // collision-root pivot before publishing the authored model transform.
    if(!modelPivot.empty()) for(unsigned axis=0;axis<3;++axis)
        for(unsigned component=0;component<3;++component)
            body[12+axis]-=modelPivot[component]*frames[0][component*4+axis];
    state_->flareBody=body;
    for(unsigned i=0;i<state_->slots.size();++i) {
        const auto slot=state_->slots[i];
        state_->worlds[i]=Product(state_->accessoryFrames[i],Product(state_->geometryFrames[slot],slot?frames[slot]:body));
        if(slot && !anchors.empty()) {
            const unsigned wheel=(slot-1)%4;
            // Keep the actual suspension height and steering/spin. Only the
            // authored model's axle X/Z replace the physical contact anchors.
            const float delta[]{state_->visualWheelCenters[wheel][0]-anchors[wheel][0]-(modelPivot.empty()?0:modelPivot[0]),
                state_->visualWheelCenters[wheel][1],state_->visualWheelCenters[wheel][2]-anchors[wheel][2]-(modelPivot.empty()?0:modelPivot[2])};
            for(unsigned axis=0;axis<3;++axis)
                for(unsigned component=0;component<3;++component)
                    state_->worlds[i][12+axis]+=delta[component]*frames[0][component*4+axis];
        }
    }
    return true;
}
bool NativeRaceCarRenderer::RenderEnvironmentFlares(platform::frontend::Window& window,
        const NativeDrivingVehicle& vehicle,const float* view,const float* vp,const float* eye,
        int viewIndex,float projectionScale,unsigned lightFlags,float blinkOffset,std::string& error){
    const bool road=viewIndex==4,mirror=viewIndex==3;
    return RenderFlares(window,vehicle,view,vp,eye,error,projectionScale,lightFlags,
        blinkOffset,viewIndex,road,(road||mirror)?0:1,
        (road||mirror)?320:256,(road||mirror)?240:256);
}
bool NativeRaceCarRenderer::RenderDepth(platform::frontend::Window& window,const DrivingState& pose,
        const NativeVehicleMatrix& projection,std::string& error){
    return RenderDepth(window,pose,projection,error,0);
}
bool NativeRaceCarRenderer::RenderDepth(platform::frontend::Window& window,const DrivingState& pose,
        const NativeVehicleMatrix& projection,std::string& error,unsigned zoneDamage){
    if(!state_){error="vehicle shadow renderer is not loaded";return false;}
    std::array<NativeVehicleMatrix,9> frames;
    frames[0]=pose.body;
    std::copy(pose.wheels.begin(),pose.wheels.end(),frames.begin()+1);
    std::copy(pose.brakes.begin(),pose.brakes.end(),frames.begin()+5);
    return UpdatePose(frames,pose.wheelAnchors,pose.modelPivot,error,zoneDamage)&&
        state_->renderer.RenderVehicleDepth(window,state_->worlds,projection,error);
}
bool NativeRaceCarRenderer::Render(platform::frontend::Window& window,
        std::span<const NativeVehicleMatrix,9> frames,const float* view,const float* viewProjection,
        const float* eye,std::string& error,std::span<const std::array<float,3>> anchors,std::span<const float> modelPivot,
        unsigned lightFlags,unsigned heldLightFlags) {
    return Render(window,frames,view,viewProjection,eye,error,anchors,modelPivot,lightFlags,heldLightFlags,0);
}
bool NativeRaceCarRenderer::Render(platform::frontend::Window& window,
        std::span<const NativeVehicleMatrix,9> frames,const float* view,const float* viewProjection,
        const float* eye,std::string& error,std::span<const std::array<float,3>> anchors,std::span<const float> modelPivot,
        unsigned lightFlags,unsigned heldLightFlags,unsigned zoneDamage) {
    if(!state_) {error="native race car renderer is not loaded";return false;}
    if(state_->lightFlags!=lightFlags||state_->heldLightFlags!=heldLightFlags){
        SelectVehicleLightTextureAliases(state_->lightTextures,lightFlags,heldLightFlags,state_->lightAliases);
        state_->renderer.SetVehicleLightTextures(state_->lightAliases);
        state_->lightFlags=lightFlags;state_->heldLightFlags=heldLightFlags;
    }
    if(!UpdatePose(frames,anchors,modelPivot,error,zoneDamage))return false;
    if(!state_->renderer.RenderVehicle(window,state_->worlds,view,viewProjection,eye,error))return false;
    return true;
}
bool NativeRaceCarRenderer::CollectNitrousEmitters(const DrivingState& pose,
        std::vector<NativeVehicleEmitterFrame>& output,std::string& error){
    return CollectNitrousEmitters(pose,output,error,0);
}
bool NativeRaceCarRenderer::CollectNitrousEmitters(const DrivingState& pose,
        std::vector<NativeVehicleEmitterFrame>& output,std::string& error,unsigned zoneDamage){
    output.clear();if(!state_){error="vehicle effect owner is not loaded";return false;}
    if(!ApplyDamageVisibility(zoneDamage,error))return false;
    if(state_->nitrousAnchors.empty())return true;
    // DisableEmission needs only the attachment identity. Keep the existing
    // pose cache untouched while NOS is off or its resource key is empty.
    if(!pose.nitrousActive||!state_->nitrousGroup){
        for(unsigned n=0;n<state_->nitrousAnchors.size();++n)
            if(state_->visible[state_->nitrousAnchors[n].draw])output.push_back({n,state_->nitrousGroup,{}});
        return true;
    }
    std::array<NativeVehicleMatrix,9> frames;frames[0]=pose.body;
    std::copy(pose.wheels.begin(),pose.wheels.end(),frames.begin()+1);
    std::copy(pose.brakes.begin(),pose.brakes.end(),frames.begin()+5);
    if(!UpdatePose(frames,pose.wheelAnchors,pose.modelPivot,error,zoneDamage))return false;
    for(unsigned n=0;n<state_->nitrousAnchors.size();++n){
        const auto& anchor=state_->nitrousAnchors[n];
        if(!state_->visible[anchor.draw])continue;
        output.push_back({n,state_->nitrousGroup,Product(anchor.local,state_->worlds[anchor.draw])});
    }
    return true;
}
bool NativeRaceCarRenderer::RenderFlares(platform::frontend::Window& window,
        const NativeDrivingVehicle& vehicle,const float* view,const float* vp,const float* eye,
        std::string& error,float projectionScale,unsigned lightFlags,float blinkOffset,
        int viewIndex,bool quiet,int stage,unsigned width,unsigned height){
    if(!state_)return true;
    const auto& pose=vehicle.State();
    std::array<NativeVehicleMatrix,9> frames;frames[0]=pose.body;
    std::copy(pose.wheels.begin(),pose.wheels.end(),frames.begin()+1);
    std::copy(pose.brakes.begin(),pose.brakes.end(),frames.begin()+5);
    if(!UpdatePose(frames,pose.wheelAnchors,pose.modelPivot,error,vehicle.ZoneDamage()))return false;
    const unsigned wanted=pose.lightFlags|lightFlags;
    if(!state_->flares.Render(window,state_->worlds,view,vp,eye,wanted,0,error,
        projectionScale,blinkOffset,viewIndex,stage,width,height))return false;
    //744E20 updates the history after the ordinary draw, only for view1/2.
    // View4's quiet pass neither publishes a pose nor emits the NOS trail.
    auto& history=vehicle.FlareHistory();
    if(!render::PrepareVehicleFlareTrail(history,state_->flareBody.data(),pose.velocity.data(),
        pose.nitrousActive,viewIndex,quiet))return true;
    return state_->flares.RenderTrail(window,history,view,vp,eye,wanted,0,error,
        projectionScale,blinkOffset,viewIndex,width,height);
}
}
