#include "game/frontend/flow/native_frontend_background.h"
#include "game/frontend/garage/native_player_car_catalog.h"

#include "core/hash.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/attrib/images/native_attribute_image.h"
#include "game/camera/controllers/camera_transition_state.h"
#include "game/camera/movers/damped_pose_camera_mover.h"

#include <algorithm>
#include <bit>
#include <fstream>
#include <limits>
#include <unordered_map>

namespace nfs::frontend::native {
namespace {

using AttributeImage = ::nfs::attrib::NativeAttributeImage;

std::uint32_t LowerKey(std::string text) {
    for (char& c:text) if (c>='A' && c<='Z') c+= 'a'-'A';
    return ::nfs::HashString(text.c_str());
}

// Windows resource names are case insensitive; Linux resources retain the
// installed spelling. Resolve each requested component without a car list.
std::filesystem::path ResourcePath(const std::filesystem::path& root,
                                   std::string_view relative) {
    std::filesystem::path path=root;
    std::string component;
    auto append=[&] {
        if (component.empty()) return;
        auto exact=path/component;
        std::error_code ec;
        if (!std::filesystem::exists(exact,ec)) {
            const auto key=NativePackageRegistry::NameHash(component);
            for (std::filesystem::directory_iterator it(path,ec),end; !ec && it!=end; it.increment(ec)) {
                if (NativePackageRegistry::NameHash(it->path().filename().string())==key) {
                    exact=it->path(); break;
                }
            }
        }
        path=std::move(exact); component.clear();
    };
    for (char c:relative) { if (c=='/' || c=='\\') append(); else component+=c; }
    append(); return path;
}
} // namespace

struct NativeFrontendBackground::Attributes {
    AttributeImage frontend, vehicles;
};

std::uint32_t NativeGarageCamera::WordAt(std::size_t offset) const {
    if (offset>record.size()-4) return 0;
    return std::uint32_t(record[offset]) | (std::uint32_t(record[offset+1])<<8) |
        (std::uint32_t(record[offset+2])<<16) | (std::uint32_t(record[offset+3])<<24);
}
float NativeGarageCamera::FloatAt(std::size_t offset) const {
    return std::bit_cast<float>(WordAt(offset));
}

void NativeGarageCamera::Store(camera::DampedPoseCameraMover& mover) const {
    // Store_46B920 publishes the entry pose without changing the transition.
    mover.pose.unk_00=WordAt(0x3c); mover.pose.heading=WordAt(0x54);
    mover.pose.rigValue=WordAt(0x50); mover.pose.roll=WordAt(0x44);
    mover.pose.lensAngle=WordAt(0x24);
    mover.eye.x=WordAt(0x2c); mover.eye.y=WordAt(0x30); mover.eye.z=WordAt(0x34);
}

void NativeGarageCamera::Seed(camera::DampedPoseCameraMover& mover) const {
    // The i686 mover embeds CameraTransitionState at these same offsets:
    // current90/fromC0/toF0, mode80, damping12C/oscillations130,
    // elapsed134/duration138. Native owners have pointers/references in
    // their prefix, so copy the proven state instead of aliasing layouts.
    camera::CameraTransitionState state{};
    state.current.primary[0]=mover.pose.unk_00;
    state.current.primary[1]=mover.pose.heading;
    state.current.primary[2]=mover.pose.rigValue;
    state.current.primary[3]=mover.pose.roll;
    state.current.primary[4]=mover.pose.lensAngle;
    state.current.auxiliary[0]=mover.eye.x;
    state.current.auxiliary[1]=mover.eye.y;
    state.current.auxiliary[2]=mover.eye.z;
    const float place[]{FloatAt(0x3c),FloatAt(0x54),FloatAt(0x50)};
    const float auxiliary[]{FloatAt(0x2c),FloatAt(0x30),FloatAt(0x34)};
    camera::SeedCameraTransitionState(&state,place,WordAt(0x44),WordAt(0x24),auxiliary,
                                     WordAt(0x20),WordAt(0x1c),WordAt(0x48));
    auto endpoint=[](camera::DampedCameraEndpoint& to,
                     const camera::CameraTransitionState::Snapshot& from) {
        to.pose.unk_00=from.primary[0]; to.pose.heading=from.primary[1];
        to.pose.rigValue=from.primary[2]; to.pose.roll=from.primary[3];
        to.pose.lensAngle=from.primary[4];
        to.eye.x=from.auxiliary[0]; to.eye.y=from.auxiliary[1];
        to.eye.z=from.auxiliary[2];
    };
    endpoint(mover.from,state.previous); endpoint(mover.to,state.target);
    mover.mode=static_cast<camera::DampedPoseCameraMover::Mode>(unsigned(state.phase));
    mover.damping=std::bit_cast<float>(unsigned(state.unk_12c));
    mover.oscillations=std::bit_cast<int>(unsigned(state.unk_130));
    mover.elapsed=std::bit_cast<float>(unsigned(state.transitionReset));
    mover.duration=std::bit_cast<float>(unsigned(state.completionParameter));
}
NativeFrontendBackground::NativeFrontendBackground():attributes_(std::make_unique<Attributes>()) {}
NativeFrontendBackground::~NativeFrontendBackground()=default;

bool NativeFrontendBackground::SelectCar(const NativePlayerCarRide& ride,std::string& error) {
    const auto* collection=attributes_->vehicles.Find(0x4a97ec8fu,ride.physicsKey);
    if(!collection || !attributes_->vehicles.Range(collection->base,0x20)) {
        error="missing selected frontend vehicle collection";return false;
    }
    const auto name=attributes_->vehicles.String(attributes_->vehicles.Pointer(collection->base+0x1c));
    if(name.empty() || name!=ride.modelName || name.find_first_of("/\\:")!=std::string::npos) {
        error="invalid selected frontend vehicle resource name";return false;
    }
    if(carName_!=name) {
        auto geometry=ResourcePath(root_,"CARS/"+name+"/GEOMETRY.BIN");
        render::SolidArchive car;
        if(!car.Load(geometry,error)) return false;
        car_=std::move(car);carGeometryPath_=std::move(geometry);
        carTexturePath_=ResourcePath(root_,"CARS/"+name+"/TEXTURES.BIN");
        carName_=name;
    }
    carCollectionKey_=ride.physicsKey;error.clear();return true;
}

bool NativeFrontendBackground::Load(const std::filesystem::path& root,
                                   NativePackageRegistry& packages,std::string& error) {
    root_=root;
    auto attributes=std::make_unique<Attributes>();
    if (!attributes->frontend.Load(ResourcePath(root,"GLOBAL/FE_ATTRIB.bin"),"frontend",error) ||
        !attributes->vehicles.Load(ResourcePath(root,"GLOBAL/attributes.bin"),"db",error)) return false;
    // FEPlayerCarDB::DefaultCarKey 57FB50 reads DEFAULT.frontend+0xc.
    const auto& fe=attributes->frontend;
    const auto* defaults=fe.Find(0x85885722u,0xeec2271au);
    if (!defaults || !fe.Range(defaults->base,0x18)) {
        error="missing DEFAULT frontend vehicle reference"; return false;
    }
    const auto owner=fe.Word(defaults->base+0xc), key=fe.Word(defaults->base+0x10);
    const auto& vehicle=attributes->vehicles;
    const auto* selected=vehicle.Find(owner,key);
    if (!selected || !vehicle.Range(selected->base,0x20)) {
        error="missing default frontend vehicle collection"; return false;
    }
    const auto name=vehicle.String(vehicle.Pointer(selected->base+0x1c));
    if (name.empty() || name.find_first_of("/\\:")!=std::string::npos) {
        error="missing default frontend vehicle resource name"; return false;
    }
    auto geometry=ResourcePath(root,"CARS/"+name+"/GEOMETRY.BIN");
    render::SolidArchive car;
    if (!car.Load(geometry,error)) return false;
    overlay_=packages.Materialize("GarageMain.fng",error);
    if (!overlay_) return false; // CarViewer::ShowCarScreen 7A2960, priority100.
    attributes_=std::move(attributes);
    carCollectionKey_=key; carName_=name; car_=std::move(car);
    carGeometryPath_=std::move(geometry);
    carTexturePath_=ResourcePath(root,"CARS/"+name+"/TEXTURES.BIN");
    return SetGarageType(1,error) && SelectScreen("MainMenu.fng",error);
}

bool NativeFrontendBackground::SetGarageType(unsigned type,std::string& error,unsigned modeFlags) {
    // FEManager::PlatformFile 516E10. Zero and unknown types have no file.
    const char* relative="";
    switch(type) {
    case 1:relative="FRONTEND/PLATFORMS/PLATFORMCRIB.BIN";break;
    case 2:relative="FRONTEND/PLATFORMS/CAREER_SAFEHOUSE.BIN";break;
    case 3:relative="FRONTEND/PLATFORMS/CUSTOMIZATION_SHOP.BIN";break;
    case 4:relative="FRONTEND/PLATFORMS/CUSTOMIZATION_SHOP_BACKROOM.BIN";break;
    case 5:relative="FRONTEND/PLATFORMS/CAR_LOT.BIN";break;
    default:break;
    }
    render::SolidArchive platform;
    std::filesystem::path path;
    if (*relative) {
        path=ResourcePath(root_,relative);
        if (!platform.Load(path,error)) return false;
    }
    // Platform reload completion 7A9620 applies fresh entry/final poses.
    // 7A8F20 appends the current PackageName_7A1E70 to each angle prefix.
    const char* suffix=(modeFlags&0x100u) ? "career_manager" : "main_fe";
    switch(type) {
    case 2:suffix="career_safehouse";break;
    case 3:suffix="customization_shop";break;
    case 4:suffix="backroom";break;
    case 5:suffix="car_lot";break;
    default:break;
    }
    const auto& fe=attributes_->frontend;
    const auto angle=[&](const char* prefix,NativeGarageCamera& output) {
        auto key=LowerKey(std::string(prefix)+suffix);
        auto* collection=fe.Find(0x85885722u,key);
        if(!collection) { key=0xf907e767u;collection=fe.Find(0x85885722u,key); }
        if(!collection || !fe.Range(collection->base,output.record.size())) return false;
        output.selectedKey=output.baseKey=key;
        std::copy_n(fe.bytes.begin()+collection->base,output.record.size(),output.record.begin());
        return true;
    };
    NativeGarageCamera entry,final;
    if(!angle("angle_entry_",entry) || !angle("angle_final_",final)) {
        error="missing garage angle pose";return false;
    }
    entryCamera_=std::move(entry);finalCamera_=std::move(final);
    if(garageType_ && garageType_!=type) {
        ++cameraActivation_;
        posesPending_=false; // ApplyAnglePoses(apply=1), not Activate_7A9D60.
    }
    platform_=std::move(platform); platformPath_=std::move(path); garageType_=type;
    return true;
}

bool NativeFrontendBackground::SelectScreen(std::string_view package,std::string& error,unsigned modeFlags) {
    const auto& fe=attributes_->frontend;
    std::string stem(package);
    if(stem.size()>=4) stem.resize(stem.size()-4); else stem.clear();
    // FrontendScreenCollectionKey 7A8C70, with no customization variant.
    if(modeFlags&0x20u)stem="customize_"+stem;
    else if(modeFlags&0x8000u)stem="carlot_"+stem;
    else if(modeFlags&1u)stem="career_"+stem;
    else if(modeFlags&4u)stem=(modeFlags&0x400u?"quickrace_":"quickracemain_")+stem;
    else if(modeFlags&0x48u)stem="online_"+stem;
    else if(modeFlags&0x10u)stem="options_"+stem;
    else if(modeFlags&0x100u)stem="career_manager";
    const auto owner=0x85885722u;
    auto key=LowerKey(stem);
    const auto* selected=fe.Find(owner,key);
    if (!selected) { key=0x3b5aea62u; selected=fe.Find(owner,key); }
    if (!selected || !fe.Range(selected->base,12)) { error="missing frontend screen collection";return false; }
    const auto baseKey=fe.Word(selected->base+4);
    const auto* base=fe.Find(fe.Word(selected->base),baseKey);
    if (!base || !fe.Range(base->base,camera_.record.size())) {
        error="missing frontend base camera collection";return false;
    }
    camera_.selectedKey=key; camera_.baseKey=baseKey;
    std::copy_n(fe.bytes.begin()+base->base,camera_.record.size(),camera_.record.begin());
    return true;
}

void NativeFrontendBackground::Notify(std::uint32_t message) {
    if(message==0x18883f75u) {
        // GarageMain Notify -> Activate_7A9D60: apply both angle poses,
        // publish Update(0), then block the ordinary screen collection.
        ++cameraActivation_; posesPending_=true;
    } else if(message==0x1265ece9u && posesPending_) {
        // MainMenu's CancelCurrentSession -> ApplyAnglePoses(apply=0).
        ++cameraActivation_; posesPending_=false;
    }
}

bool NativeFrontendBackground::VisibleFor(std::string_view package) const {
    if (!overlay_ || !garageType_) return false;
    static const std::uint32_t garageScreens[]{
        NativePackageRegistry::NameHash("WS_MW_LS_Splash.fng"),
        NativePackageRegistry::NameHash("MC_Main.fng"),
        NativePackageRegistry::NameHash("MainMenu.fng"),
        NativePackageRegistry::NameHash("MainMenu_Sub.fng"),
        NativePackageRegistry::NameHash("MC_ProfileManager.fng"),
        NativePackageRegistry::NameHash("MyCarsManager.fng"),
        NativePackageRegistry::NameHash("ChallengeSeries.fng"),
        NativePackageRegistry::NameHash("CustomizeMain.fng"),
        NativePackageRegistry::NameHash("CustomizeCategory.fng"),
        NativePackageRegistry::NameHash("Options.fng"),
        NativePackageRegistry::NameHash("OptionsPCDisplay.fng"),
        NativePackageRegistry::NameHash("Options_PC_Controller.fng"),
        NativePackageRegistry::NameHash("Credits.fng"),
        NativePackageRegistry::NameHash("EA_Trax_Jukebox.fng"),
        NativePackageRegistry::NameHash("Showcase.fng"),
        NativePackageRegistry::NameHash("SafeHouseReputationOverview.fng"),
        NativePackageRegistry::NameHash("SafeHouseRaceSheet.fng"),
        NativePackageRegistry::NameHash("SafeHouseRivalChallenge.fng"),
        NativePackageRegistry::NameHash("SafeHouseRivalBio.fng"),
        NativePackageRegistry::NameHash("SafeHouseMarkers.fng"),
        NativePackageRegistry::NameHash("SafeHouseMilestones.fng"),
        NativePackageRegistry::NameHash("SafeHouseBounty.fng"),
        NativePackageRegistry::NameHash("Track_Select.fng"),
        NativePackageRegistry::NameHash("Track_Options.fng"),
        NativePackageRegistry::NameHash("Quick_Race_Brief.fng"),
        NativePackageRegistry::NameHash("Car_Select.fng"),
    };
    return std::find(std::begin(garageScreens),std::end(garageScreens),
                     NativePackageRegistry::NameHash(package)) != std::end(garageScreens);
}
} // namespace nfs::frontend::native
