#include "game/frontend/garage/native_initial_car_database.h"
#include "game/nis/native_activity_scene_renderer.h"
#include "game/time/native_real_time.h"
#include "game/nis/native_activity_resources.h"
#include "game/frontend/engine/native_garage_renderer.h"
#include "game/render/resources/solid_archive.h"
#include "game/render/resources/texture_archive.h"
#include "game/world/roads/native_road_network.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/scalar/random.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/file/archives/resource_bundle.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/render/native_race_car_renderer.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/audio/nis/native_nis_start_stream.h"
#include "game/anim/world_scene/world_playback.h"
#include "game/anim/world_scene/world_configuration.h"
#include "game/anim/controllers/camera_moment_records.h"
#include "game/render/resources/native_track_archive.h"
#include "game/camera/views/frame_publication.h"
#include "game/render/scene/native_race_world.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/render/postprocess/native_pc_visual_treatment.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "platform/native_video_settings.h"
#include "game/render/postprocess/native_xbox_visual_treatment.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/transforms/transform.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/precision_arithmetic.h"
#include "game/world/collision/world_queries.h"
#include "game/sim/native_scheduler.h"
#include "game/sim/clock.h"
#include "game/string/string.h"
#include "platform/game_directory.h"
#include "platform/native_frontend_window.h"
#include "platform/render/native.h"
#include "core/config.h"
#include "core/hash.h"
#include "core/log.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <sstream>

namespace nfs::nis {
namespace {
bool Fail(std::string& e,const char* m){e=m;return false;}
std::array<float,3> Physics(const float* p){return {-p[1],p[2],p[0]};}
car::DrivingMatrix ActorMatrix(const NativeActivityActorFrame& pose){
    alignas(16)math::Matrix4 matrix;std::copy_n(pose.worldTransform.data(),16,&matrix.rows[0][0]);
    matrix.ChangeSceneBasis(matrix);
    car::DrivingMatrix result;std::copy_n(&matrix.rows[0][0],16,result.begin());return result;
}

// NISActivity::Start6F51F0 -> ClosestPlaybackMarker4491E0 replaces the
// race-grid origin before cars and ICE are transformed into the scene.
bool SelectStartupMarker(std::span<const unsigned char> directory,std::string_view scene,
    const render::NativeTrackArchive& archive,volatile unsigned* position,
    volatile unsigned short& heading,std::string& error){
    using Bytes=std::span<const unsigned char>;
    const auto word=[](Bytes bytes,std::size_t offset){unsigned value=0;
        if(offset<=bytes.size()&&bytes.size()-offset>=4)std::memcpy(&value,bytes.data()+offset,4);
        return value;};
    const auto chunks=[&](Bytes bytes,auto&& visit){
        for(std::size_t p=0;p<bytes.size();){
            if(bytes.size()-p<8||word(bytes,p+4)>bytes.size()-p-8)
                return Fail(error,"invalid startup NIS candidate chunk");
            const unsigned size=word(bytes,p+4);
            if(!visit(word(bytes,p),bytes.subspan(p+8,size)))return false;
            p+=size+8;
        }
        return true;
    };
    Bytes candidates;
    if(!chunks(directory,[&](unsigned kind,Bytes payload){
        if(kind!=0x80037050u)return true;
        return chunks(payload,[&](unsigned child,Bytes bytes){
            if(child==0x37070u)candidates=bytes;
            return true;
        });
    }))return false;
    if(candidates.size()<0xc9c)return true;
    const unsigned count=word(candidates,0x14);
    if(count>(candidates.size()-0xc9c)/8)return Fail(error,"truncated startup NIS candidate keys");
    const unsigned sceneKey=str::Hash(std::string(scene).c_str());
    int nameIndex=-1;
    for(unsigned i=0;i<count;++i)if(word(candidates,0xc9c+i*8)==sceneKey){
        nameIndex=std::bit_cast<int>(word(candidates,0xca0+i*8));break;
    }
    const auto* record=anim::FindCameraMomentRecord(nameIndex);
    if(!record||!record->name[0])return true;
    const unsigned hash=str::Hash(record->name);
    anim::PlaybackMarker head{};
    std::vector<anim::PlaybackMarker> markers;
    for(const auto& marker:archive.MomentMarkers())if(marker.hash==hash){
        anim::PlaybackMarker row{};row.hash=hash;row.heading=marker.heading;
        std::copy(marker.position.begin(),marker.position.end(),row.position);
        markers.push_back(row);
    }
    head.next=markers.empty()?&head:markers.data();
    for(unsigned i=0;i<markers.size();++i)markers[i].next=i+1<markers.size()?&markers[i+1]:&head;
    const volatile int keyCount=1;
    const anim::PlaybackCandidateKey key{sceneKey,nameIndex};
    const volatile float headingPenalty=25.f; // 8EC210.
    anim::PlaybackCandidates source{keyCount,&key,head,nullptr,
        [](void*,int index)->const char*{const auto* record=anim::FindCameraMomentRecord(index);return record?record->name:nullptr;},
        str::Hash,[](void*,unsigned){},headingPenalty};
    const float origin[]{std::bit_cast<float>(unsigned(position[0])),
        std::bit_cast<float>(unsigned(position[1])),std::bit_cast<float>(unsigned(position[2]))};
    int matched=-1;float score=75.f;
    const auto* selected=anim::ClosestPlaybackMarker(source,sceneKey,origin,&matched,&score,heading);
    if(!selected)return true;
    for(unsigned axis=0;axis<3;++axis)position[axis]=std::bit_cast<unsigned>(selected->position[axis]);
    heading=selected->heading;
    LogInfo("Native startup NIS marker: scene=%.*s name=%s match=%d score=%.3f heading=%u",
        int(scene.size()),scene.data(),record->name,matched,score,unsigned(heading));
    return true;
}

}
struct NativeActivitySceneRenderer::State {
    struct Actor {
        std::string name;
        frontend::native::NativePlayerCarRide ride;
        car::NativeRaceCarRenderer renderer;
        car::NativeDrivingVehicle vehicle;
        car::NativeDrivingVehicle* borrowedVehicle{};
        car::NativeRaceCarRenderer* borrowedRenderer{};
        car::NativeDrivingVehicle& Vehicle(){return borrowedVehicle?*borrowedVehicle:vehicle;}
        car::NativeRaceCarRenderer& Renderer(){return borrowedRenderer?*borrowedRenderer:renderer;}
    };
    struct Character {
        unsigned model{};
        frontend::native::NativeGarageRenderer renderer;
    };
    render::SolidArchive characterGeometry;
    render::TextureArchive characterTextures;
    std::vector<std::unique_ptr<Character>> characters;
    std::vector<std::filesystem::path> characterMaterials;
    std::filesystem::path root;
    NativeActivityScene scene;
    time::NativeNisFrameTimeLimit frameTimeLimit;
    bool audioStarted{};
    std::vector<std::unique_ptr<Actor>> actors;
    camera::CameraFrame camera{};
    unsigned zero{},published{},lastCut=~0u;
    camera::FramePublicationEnvironment publication{zero,zero,zero,published,nullptr};
    render::NativePcVisualTreatment pc;
    render::NativeXboxVisualTreatment xbox;
    bool loaded{};
    NativeActivitySceneFrame presentedFrame;
    bool hasPresented{};
    sim::Scheduler scheduler{};
    audio::NativeNisCountdownAudio audio;
    bool startup{};
    int userSkipKind=-1;
    bool arrest{};
    bool charactersPrepared{};
    void InitializeCamera(){
        camera.focusDistance=10;scheduler.step=std::bit_cast<float>(0x3c888889u);camera.projectionCC=1;
        for(unsigned i=0;i<4;++i){camera.parameters70[i]=0x3f800000u;camera.parameters90[i]=0x3f800000u;}
    }
};
bool ReadNativeArrestScene(const std::filesystem::path& root, float heat,
                          std::string& scene, std::string& error) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/arrest-scenes.txt"));
    if (!manifest) return Fail(error, "cannot open arrest-scenes.txt");
    std::array<std::array<std::string, 8>, 2> groups;
    std::array<bool, 2> found{};
    std::string line;
    while (std::getline(manifest, line)) {
        std::istringstream row(line);
        std::string group, extra;
        if (!(row >> group) || group.starts_with('#')) continue;
        const unsigned index = group == "early" ? 0 : group == "late" ? 1 : 2;
        if (index == 2 || found[index]) return Fail(error, "invalid arrest selection group");
        for (auto& name : groups[index]) {
            if (!(row >> name)) return Fail(error, "incomplete arrest selection group");
        }
        if (row >> extra) return Fail(error, "extra arrest selection field");
        found[index] = true;
    }
    if (!found[0] || !found[1]) return Fail(error, "missing arrest selection group");
    // CopyArrestLine44D770 truncates heat and RandomScaled(.99)*8. Levels
    // 2/3 deliberately fall through the intermediate groups into the last.
    const int level = math::IntegerConversion::ToInt32FromFloat(heat);
    const int roll = math::WithPrecision([&]<class Real> {
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(math::RandomScaled(.99f) * Real(8)));
    });
    scene = groups[unsigned(level) <= 1 ? 0 : 1][std::min(unsigned(roll), 7u)];
    std::ifstream resources(platform::BundledAssetPath("manifests/activity-resources.txt"));
    std::string directory;
    while (std::getline(resources, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream row(line);
        std::string kind;
        if (!(row >> kind >> directory) || kind != "directory")
            return Fail(error, "invalid activity resource manifest");
    }
    if (directory.empty()) return Fail(error, "activity resource manifest has no directory");
    file::ResourceBundle bundle;
    NativeActivityResources selected;
    return bundle.Read(root / directory, error) && selected.Load(root, bundle.Bytes(), scene, error);
}
NativeActivitySceneRenderer::NativeActivitySceneRenderer()=default;
NativeActivitySceneRenderer::~NativeActivitySceneRenderer()=default;
bool NativeActivitySceneRenderer::Load(const std::filesystem::path& root,
    const race::native::NativeQuickRaceEvent& event,const frontend::native::NativePlayerCarCatalog& catalog,
    std::string_view name,std::string& error){
    auto next=std::make_unique<State>();next->root=root;
    std::ifstream manifest(platform::BundledAssetPath("manifests/activity-resources.txt"));
    std::string line,directory;
    while(std::getline(manifest,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);std::string key;
        if(!(row>>key>>directory)||key!="directory")return Fail(error,"invalid activity resource manifest");}
    if(directory.empty())return Fail(error,"activity resource manifest has no directory");
    file::ResourceBundle bundle;if(!bundle.Read(root/directory,error)||!next->scene.Load(root,bundle.Bytes(),name,error))return false;
    attrib::NativeAttributeAccess attributes;
    if(!attributes.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    if(event.binVault!="gpcore"&&!event.binVault.empty()){
        attrib::NativeAttributeImage extra;if(!extra.Load(root/"GLOBAL/gameplay.bin",event.binVault,error))return false;
        attributes.Append(std::move(extra));
    }
    const auto* activity=attributes.image.Find(0x5cea9d46u,event.collectionKey);
    if(!activity)return Fail(error,"NIS activity is absent from gameplay resources");
    const auto player=attributes.Text(*activity,0xc0eeb909u);
    const unsigned preset=str::HashUpperUnsigned(player.c_str());
    const auto selected=std::find_if(catalog.Cars().begin(),catalog.Cars().end(),[&](const auto& c){return c.recordKey==preset;});
    if(selected==catalog.Cars().end())return Fail(error,"NIS player preset has no frontend car record");
    auto add=[&](unsigned index,const frontend::native::NativePlayerCarRide& ride){auto actor=std::make_unique<State::Actor>();
        actor->name="ZPM_Car"+std::to_string(index);actor->ride=ride;next->actors.push_back(std::move(actor));};
    add(1,*selected);
    unsigned count=0;attributes.Value(*activity,0x5839fa1au,0,&count);
    for(unsigned i=0;i<count;++i){
        const auto key=attributes.Number(*activity,0x5839fa1au,i);
        const auto* character=attributes.image.Find(0x5cea9d46u,key);
        if(!character)return Fail(error,"NIS opponent character is absent from gameplay resources");
        const auto characterPreset=attributes.Text(*character,0x416a8409u);
        const auto vehicle=attributes.Text(*character,0xf833c06fu);
        const unsigned presetKey=str::HashUpperUnsigned(characterPreset.c_str()),physics=nfs::HashString(vehicle.c_str());
        const auto ride=std::find_if(catalog.Cars().begin(),catalog.Cars().end(),[&](const auto& c){
            return characterPreset.empty()?(!vehicle.empty()&&c.physicsKey==physics):c.recordKey==presetKey;
        });
        if(ride==catalog.Cars().end()){
            frontend::native::NativePlayerCarRide presetRide;
            if(characterPreset.empty()||!frontend::native::ReadNativePresetCarRide(root,characterPreset,presetRide,error))return false;
            add(i+2,presetRide);
        } else add(i+2,*ride);
    }
    // SelectNISCars (44AEE0) binds only existing actors. Cop tracks in the
    // bank do not create police cars when this event requests none.
    if(attributes.Number(*activity,0x3918e889u)!=0)return Fail(error,"NIS event requires a live police actor binding");
    // CameraFrame::ResetProjection/FrameParameters (479640). History is
    // initialized by the first real ICE view publication, not a dummy frame.
    next->InitializeCamera();
    state_=std::move(next);return true;
}
bool NativeActivitySceneRenderer::LoadStartup(const std::filesystem::path& root,std::string_view name,
    std::span<const NativeActivityCarBinding> bindings,render::NativeRaceWorld& world,std::string& error,
    const race::native::NativeRacePose* marker){
    if(!LoadPlaced(root, name, bindings, world, error, false, marker, true))return false;
    state_->userSkipKind=0;return true;
}
bool NativeActivitySceneRenderer::LoadArrest(const std::filesystem::path& root, std::string_view name,
    std::span<const NativeActivityCarBinding> bindings, render::NativeRaceWorld& world, std::string& error) {
    return LoadPlaced(root, name, bindings, world, error, true);
}
bool NativeActivitySceneRenderer::LoadEnding(const std::filesystem::path& root,std::string_view name,
    const race::native::NativeRacePose& marker,std::span<const NativeActivityCarBinding> bindings,
    render::NativeRaceWorld& world,std::string& error){
    return LoadPlaced(root,name,bindings,world,error,false,&marker);
}
bool NativeActivitySceneRenderer::LoadPlaced(const std::filesystem::path& root, std::string_view name,
    std::span<const NativeActivityCarBinding> bindings, render::NativeRaceWorld& world, std::string& error, bool arrest,
    const race::native::NativeRacePose* marker,bool resolveStartupCandidate) {
    if(bindings.empty()||!bindings.front().vehicle)return Fail(error,"startup NIS requires the live player car");
    auto next=std::make_unique<State>();next->root=root;next->startup=true;next->arrest=arrest;
    std::ifstream manifest(platform::BundledAssetPath("manifests/activity-resources.txt"));
    std::string line,directory;
    while(std::getline(manifest,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);std::string key;
        if(!(row>>key>>directory)||key!="directory")return Fail(error,"invalid activity resource manifest");}
    file::ResourceBundle bundle;if(directory.empty()||!bundle.Read(root/directory,error))return false;
    const auto& body=bindings.front().vehicle->State().body;
    NativeActivityScenePlacement placement;placement.collision=world.Scene();
    math::PermuteMatrixAxes(placement.followedCar.data(),body.data());
    placement.followedCar[12]=body[14];placement.followedCar[13]=-body[12];placement.followedCar[14]=body[13];
    volatile unsigned position[]{std::bit_cast<unsigned>(body[14]),std::bit_cast<unsigned>(-body[12]),std::bit_cast<unsigned>(body[13])};
    volatile unsigned short heading=static_cast<unsigned short>(math::TableAngle(body[10],-body[8]));
    if (arrest) {
        // ChooseArrestLocation44DA10 seats policy0 with the body's first row,
        // and uses the midpoint of the navigator's two lane-edge positions.
        world::NativeRoadNetwork roads;
        if (!roads.LoadFromRoot(root, error)) return false;
        auto movement = roads.Navigation();
        world::InlineCookieTrail trail{};
        trail.ring.count = 0; trail.ring.lastIndex = -1; trail.ring.capacity = 32;
        world::WRoadNav navigation{};
        navigation.cookieTrail = &trail.ring;
        navigation.trailEnabled = 1;
        navigation.movementBindings = &movement;
        navigation.navigationMode = 2;
        navigation.field_54 = 1;
        navigation.field_2da = 0xffff;
        world::WRoadNav::SetPathPolicy(&navigation, 0);
        world::WRoadNav::InitializeAtPoint(&navigation, body.data() + 12, body.data(), 1, 0);
        if (!navigation.field_50) return Fail(error, "arrest NIS has no road placement");
        float middle[3];
        for (unsigned axis = 0; axis < 3; ++axis) {
            middle[axis] = math::WithPrecision([&]<class Real> {
                const auto sum = math::RoundCalculation<Real>(math::Calculation(navigation.firstLaneEdge[axis]) + navigation.secondLaneEdge[axis]);
                return math::StoreCalculation32(math::RoundCalculation<Real>(sum * .5f));
            });
        }
        position[0] = std::bit_cast<unsigned>(middle[2]);
        position[1] = std::bit_cast<unsigned>(-middle[0]);
        position[2] = std::bit_cast<unsigned>(middle[1]);
        heading = math::WithPrecision([&]<class Real> {
            const auto angle = math::TableAngleScrubbed(body[0], body[2]);
            const auto turn = math::RoundCalculation<Real>(math::RoundCalculation<Real>(Real(1) - angle) + Real(.25f));
            return static_cast<unsigned short>(math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(turn * 65536.f)));
        });
    }
    if(marker){
        // EPlayRaceNIS::SetStartAndMovies takes the authored trigger before
        // player placement; its position must not be read back from the body.
        position[0]=std::bit_cast<unsigned>(marker->position[2]);
        position[1]=std::bit_cast<unsigned>(-marker->position[0]);
        position[2]=std::bit_cast<unsigned>(marker->position[1]);
        heading=static_cast<unsigned short>(math::TableAngle(marker->forward[2],-marker->forward[0]));
    }
    // Start6F51F0 may select a candidate after receiving the event marker.
    // An explicit Ending marker retains its existing priority.
    if(!arrest&&(!marker||resolveStartupCandidate)){
        const auto* archive=world.Archive();
        if(!archive)return Fail(error,"startup NIS requires resident streamed markers");
        if(!SelectStartupMarker(bundle.Bytes(),name,*archive,position,heading,error))return false;
    }
    anim::PlaybackOrigin origin{position,heading};alignas(16)float spin[16],shift[16];volatile unsigned active=1;
    if(!world.Scene())return Fail(error,"startup NIS requires the resident collision scene");
    anim::BuildPlaybackOriginMatrices(origin,*world.Scene(),spin,shift,active);
    math::MultiplyMatricesBuffered(spin,shift,placement.origin.data());
    if(!next->scene.Load(root,bundle.Bytes(),name,error,&placement))return false;
    for(const auto& binding:bindings){
        if(!binding.vehicle||!binding.renderer)return Fail(error,"startup NIS has an incomplete live car binding");
        auto actor=std::make_unique<State::Actor>();actor->name=binding.name;
        actor->borrowedVehicle=binding.vehicle;actor->borrowedRenderer=binding.renderer;
        next->actors.push_back(std::move(actor));
    }
    if(arrest&&(next->scene.Mode()!=2||next->scene.Characters().empty()))
        return Fail(error,"arrest requires an authored character NIS");
    if(next->scene.Mode()==2&&!next->scene.Characters().empty()) {
        NativeActivityResources resources;
        if (!resources.Load(root, bundle.Bytes(), name, error)) return false;
        next->characterMaterials.push_back(root / "GLOBAL/GlobalB.lzc");
        for (const auto& resource : resources.Files()) {
            if (!next->characterGeometry.Load(root / resource, error) ||
                !next->characterTextures.Load(root / resource, error)) return false;
            next->characterMaterials.push_back(root / resource);
        }
        for (const auto& character : next->scene.Characters()) {
            if (!next->characterGeometry.Find(character.modelKey)) return Fail(error, "NIS character solid is absent");
            auto actor = std::make_unique<State::Character>();
            actor->model = character.modelKey;
            next->characters.push_back(std::move(actor));
        }
    }
    if(!arrest&&!next->audio.Load(root,name,next->scene.CameraTrackChoice(),error,1))return false;
    LogInfo("Native startup NIS bindings: scene=%.*s track=%u liveCars=%zu mode=%d",
        int(name.size()),name.data(),next->scene.CameraTrackChoice(),bindings.size(),next->scene.Mode());
    next->InitializeCamera();state_=std::move(next);return true;
}
bool NativeActivitySceneRenderer::Render(platform::frontend::Window& window,render::NativeRaceWorld& world,
    render::TextureArchive& textures,unsigned milliseconds,std::string& error,
    const std::function<bool(unsigned)>& overlay,const NativeActivitySceneFade* fade,
    const std::function<void(float)>& scriptedTasks,const NativeActivitySceneTaskEvents* events){
    if(!state_)return Fail(error,"NIS renderer has not been loaded");
    auto& s=*state_;
    world.SetSharedTextures(textures);
    const float dt=milliseconds/1000.f;
    const bool first=!s.loaded;
    const unsigned steps=first?0:s.scheduler.OfflineFrameSteps(dt);
    const auto lighting=world.VehicleLighting(&textures);
    bool taskAnimating=true;
    // Initial placement and Skip/ReleaseSceneCars snap once. Ordinary cars
    // consume every task's own pose, never the final GPU-frame pose repeated.
    const auto placeActors=[&](std::span<const NativeActivityActorFrame> actors,
            float poseStep,bool snap,bool simulate,bool publishPose)->bool {
        std::vector<car::DrivingMatrix> actorMatrices;
        std::vector<std::array<float,3>> actorPositions;
        std::vector<bool> animated;
        for(const auto& actor:s.actors){
            const auto pose=std::find_if(actors.begin(),actors.end(),[&](const auto& a){return a.name==actor->name;});
            if(pose==actors.end()){
                if(!actor->borrowedVehicle)return Fail(error,"NIS actor has no animation channels");
                // CreateCarAnimationControllers leaves this live car's controller
                // null when the bank has no channels for its numbered actor.
                actorMatrices.push_back(actor->Vehicle().State().body);animated.push_back(false);
            }else{actorMatrices.push_back(ActorMatrix(*pose));animated.push_back(true);}
            const auto& matrix=actorMatrices.back();actorPositions.push_back({matrix[12],matrix[13],matrix[14]});
        }
        if(!world.UpdateCollisionPositions(actorPositions,error))return false;
        const car::DrivingWorld driving{world.Scene(),world.Collision()};
        for(unsigned i=0;i<s.actors.size();++i){
            auto& actor=*s.actors[i];auto& matrix=actorMatrices[i];
            if(!animated[i])continue;
            // PlaceCar44B040 supplies height+5 to NisCarControl691110, whose
            // ground placement and suspension produce the final render height.
            float height=0;
            if(world::WorldHeightAtPoint(*driving.scene,matrix.data()+12,&height,nullptr))
                matrix[13]=math::StoreCalculation32(math::Calculation(height)+5.f);
            if(first&&!actor.borrowedVehicle){
                car::DrivingPose spawn;spawn.transform=matrix;
                if(!actor.vehicle.Initialize(s.root,actor.ride.physicsKey,spawn,error,actor.ride.modelName,
                    actor.ride.hasUpgradePackage?std::span<const unsigned>(actor.ride.upgrades):std::span<const unsigned>{}))return false;
                actor.vehicle.SetHumanDriver(false);actor.vehicle.SetDriveGear(1);
                if(!actor.renderer.Load(window,s.root,actor.ride.modelName,actor.ride.parts,lighting,error))return false;
            }
            if(simulate){
                if(taskAnimating)actor.Vehicle().StepScripted(s.scheduler.step,driving);
                else actor.Vehicle().StepUnanimated(s.scheduler.step,driving);
            }
            if(publishPose&&!actor.Vehicle().SetScriptedPose(matrix,snap,poseStep,driving,error))return false;
        }
        return true;
    };
    float worldSeconds=0;
    const NativeActivitySceneTasks tasks{
        [&](float step){
            if(events&&events->collect)events->collect();
            sim::SimulationClock::AdvanceStep(std::bit_cast<unsigned>(step));
        },
        [&](std::span<const NativeActivityActorFrame> actors,float poseStep,bool publish){
            if(!placeActors(actors,poseStep,false,true,publish))return false;
            if(scriptedTasks)scriptedTasks(s.scheduler.step);
            if(events&&events->drain&&!events->drain())return false;
            worldSeconds+=s.scheduler.step;
            return true;
        },
        [&](bool value){taskAnimating=value;}};
    if(!s.scene.Advance(s.scheduler.step,error,fade&&fade->screenIsUp,steps,tasks))return false;
    const auto* frame=s.scene.Frame();if(!frame)return Fail(error,"NIS scene has no frame to present");
    if(frame->playbackStarted)s.frameTimeLimit.Begin();
    if(frame->fadeScreenScript&&fade&&fade->command&&!fade->command(*frame->fadeScreenScript))return false;
    if (!s.charactersPrepared && !s.characters.empty()) {
        if (!s.characterTextures.Upload(window.Device(), error)) return false;
        for (auto& character : s.characters) {
            car::NativeVehicleDraw draw;
            draw.model = s.characterGeometry.Find(character->model);
            for (unsigned axis = 0; axis < 16; ++axis) draw.world[axis] = axis % 5 == 0 ? 1.f : 0.f;
            draw.castsShadow = false;
            if (!character->renderer.InitializeVehicle(window, s.characterTextures, std::span(&draw, 1),
                s.characterMaterials, lighting, 0, error)) return false;
        }
        s.charactersPrepared = true;
    }
    if(first||frame->resetActorPlacement)
        if(!placeActors(frame->actors,0.f,true,false,true))return false;
    if(s.startup){
        const auto& body=s.actors.front()->Vehicle().State().body;float followed[16];
        math::PermuteMatrixAxes(followed,body.data());followed[12]=body[14];followed[13]=-body[12];followed[14]=body[13];
        if(!s.scene.RefreshFollowedCar(followed,error))return false;
        if (!s.arrest && frame->playbackStarted) {
            if(!s.audioStarted){if(!s.audio.Start(error))return false;s.audioStarted=true;}
            if(!s.audio.Pump(false,error))return false;
        }
    }
    auto eye=Physics(frame->camera.eye);const auto look=Physics(frame->camera.look);
    const float up[]{0,0,1};float authoredView[16],cameraMatrix[16];
    if(frame->camera.hasAuthoredView)std::copy_n(frame->camera.authoredView.data(),16,authoredView);
    else{
        // ICE BuildViewFrame46D800 uses authored coordinates and negative-Z up.
        math::BuildLookAtMatrix(authoredView,frame->camera.eye,frame->camera.look,up);
        const auto roll=math::WithPrecision([&]<class R>{return math::IntegerConversion::ToInt32(
            math::RoundCalculation<R>(math::Calculation(frame->camera.roll)*65536.0f));});
        math::eRotateZ(authoredView,authoredView,unsigned(roll));
    }
    constexpr float physicsToCamera[]{0,-1,0,0, 0,0,1,0, 1,0,0,0, 0,0,0,1};
    math::MultiplyMatricesBuffered(physicsToCamera,authoredView,cameraMatrix);
    s.camera.focusDistance=math::StoreCalculation32(math::Distance3(frame->camera.eye,frame->camera.look));
    s.camera.projectionCC=frame->camera.timeScale;
    s.camera.projectionAngle=frame->camera.fieldOfView;s.camera.projectionBC=.5f;s.camera.projectionC0=10000;
    if(frame->camera.accumulationReset)render::AccumulationBuffer::RequestFlush();
    if(s.lastCut!=frame->camera.cut)s.camera.resetHistory=1;
    s.lastCut=frame->camera.cut;
    const unsigned step=std::bit_cast<unsigned>(math::StoreCalculation32(math::Calculation(dt)*frame->camera.stepScale));
    camera::PublishCameraFrame(s.camera,cameraMatrix,step,s.publication);
    if(frame->camera.hasAuthoredView)std::memcpy(eye.data(),s.camera.unknown00+0x40,12);
    render::SceneView view{};view.index=1;view.camera=&s.camera;
    render::ViewProjectionPrefix projection{};render::ProjectionConfiguration config;config.extractFrustum=false;config.farOverride=10000;
    const int width=int(window.Width()),height=int(window.Height());
    render::ViewProjection::Configure(projection,view,config,
        {ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,width,height,width,height,width,height});
    // NISActivity enters fixed visual treatment 1 for scene kind 2.
    const bool cinematicLook=frame->playbackStarted&&s.scene.Mode()==2;
    if(!s.xbox.Prepare(window,s.root,textures,error,world.TakeFirstViewAfterLoad(),cinematicLook)||!world.PrepareView(window,eye.data(),error))return false;
    s.loaded=true;
    if(!window.ApplyPendingVideoSettings() || !window.Begin())return Fail(error,"cannot begin NIS frame");
    std::vector<render::DrivingShadowCaster> shadowCars;
    for(auto& actor:s.actors)shadowCars.push_back({&actor->Renderer(),&actor->Vehicle()});
    if(!world.UpdateVehicleEmitters(shadowCars,eye.data(),true,reinterpret_cast<const float*>(&projection.view),error))return false;
    // Sky time belongs to the presented frame, independently of NIS playback dt.
    world.AdvanceEnvironment(time::NativeFrameElapsedSeconds(),0);
    bool ok=world.RenderEnvironment(window,s.camera,look.data(),shadowCars,error);
    if(ok&&platform::render::Clear(window.Device(),0,nullptr,2,0,1,0)<0){ok=false;error="cannot clear NIS depth";}
    if(ok)ok=world.Render(window,reinterpret_cast<const float*>(&projection.view),reinterpret_cast<const float*>(&projection.viewProjection),eye.data(),view.projectionScale,error);
    for(auto& actor:s.actors){
        if(!ok)break;
        const auto& physical=actor->Vehicle().State();
        std::array<car::NativeVehicleMatrix,9> frames;
        frames[0]=physical.body;
        std::copy(physical.wheels.begin(),physical.wheels.end(),frames.begin()+1);
        std::copy(physical.brakes.begin(),physical.brakes.end(),frames.begin()+5);
        ok=actor->Renderer().Render(window,frames,reinterpret_cast<const float*>(&projection.view),reinterpret_cast<const float*>(&projection.viewProjection),eye.data(),error,physical.wheelAnchors,physical.modelPivot,physical.lightFlags);
    }
    constexpr car::NativeVehicleMatrix modelToDriving{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
    for (unsigned index = 0; index < s.characters.size() && ok; ++index) {
        const auto& character = frame->characters[index];
        NativeActivityActorFrame pose;
        pose.worldTransform = character.worldTransform;
        const auto driving = ActorMatrix(pose);
        car::NativeVehicleMatrix placement;
        math::MultiplyMatricesBuffered(modelToDriving.data(), driving.data(), placement.data());
        ok = s.characters[index]->renderer.RenderVehicle(window, std::span(&placement, 1),
            reinterpret_cast<const float*>(&projection.view), reinterpret_cast<const float*>(&projection.viewProjection),
            eye.data(), error, character.matrices, frame->camera.overlay);
    }
    if(ok)ok=s.pc.RenderMotion(window,s.root,s.camera,s.scene.MotionBlurAllowed(),
        platform::ReadNativeDepthOfFieldDetail(),error);
    for(auto& actor:s.actors){
        if(!ok)break;
        ok=actor->Renderer().RenderFlares(window,actor->Vehicle(),reinterpret_cast<const float*>(&projection.view),
            reinterpret_cast<const float*>(&projection.viewProjection),eye.data(),error,view.projectionScale);
    }
    if(ok){
        // Actual ICE camera, not the resident player's last gameplay POV.
        // NISCameraMover4846C0 constructs mover kind14.
        const render::NativeXboxMotionView motion{s.camera,s.scene.MotionBlurAllowed(),14,false};
        if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360)ok=s.xbox.Render(window,false,error,motion,true);
        else ok=s.pc.Render(window,s.root,textures,false,error,cinematicLook);
    }
    if (ok && overlay) ok = overlay(frame->camera.overlay);
    const bool presented=window.End();
    if(presented) {
        // A presented NIS frame owns one publication of its actual substeps.
        sim::WorldClock::PublishAnimation(worldSeconds);
        sim::WorldClock::Advance();
    }
    if(!ok||!presented){if(error.empty())error="cannot present NIS frame";return false;}
    if(!s.scene.Presented(frame->serial,error))return false;
    if(s.scene.Finished())s.frameTimeLimit.Finish();
    s.presentedFrame=*frame;
    s.hasPresented=true;
    return true;
}
bool NativeActivitySceneRenderer::Finished() const{return state_&&state_->scene.Finished();}
const NativeActivitySceneFrame* NativeActivitySceneRenderer::PresentedFrame() const {
    return state_&&state_->hasPresented?&state_->presentedFrame:nullptr;
}
unsigned NativeActivitySceneRenderer::CameraTrackChoice()const{return state_?state_->scene.CameraTrackChoice():0;}
bool NativeActivitySceneRenderer::SkipStartup(unsigned retailSkipMovies){
    if(!state_||state_->userSkipKind!=0||!state_->hasPresented)return false;
    // ScriptRaceStartup's ordinary intro requests NISActivity kind0. Arrest
    // and named ICE activities have different admission and completion owners.
    return state_->scene.Skip(state_->userSkipKind,retailSkipMovies,[&]{state_->audio.Stop();});
}
void NativeActivitySceneRenderer::SetVolume(float gain){if(state_)state_->audio.SetVolume(gain);}
}
