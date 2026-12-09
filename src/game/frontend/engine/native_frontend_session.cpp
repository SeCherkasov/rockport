#include "game/race/session/native_career_milestones.h"
#include "game/race/session/native_career_rival.h"
#include "game/race/session/native_career_intro.h"
#include "game/race/session/native_career_bin.h"
#include "game/race/session/native_pursuit_challenge.h"
#include <cstdio>
#include "game/nis/native_activity_scene_renderer.h"
#include "platform/game_directory.h"
#include "game/frontend/engine/native_frontend_session.h"
#include "game/frontend/garage/native_gauge_art.h"
#include "game/frontend/screens/native_post_pursuit_screen.h"

#include "core/config.h"
#include "core/log.h"
#include "core/paths.h"
#include "game/audio/music/native_menu_music.h"
#include "game/audio/effects/native_frontend_sound.h"
#include "game/audio/speech/native_police_dispatch.h"
#include "game/file/archives/resource_bundle.h"
#include "game/frontend/engine/native_frontend_events.h"
#include "game/frontend/engine/native_frontend_frame.h"
#include "game/frontend/engine/native_garage_renderer.h"
#include "game/render/postprocess/native_pc_visual_treatment.h"
#include "platform/native_video_settings.h"
#include "game/render/postprocess/native_xbox_visual_treatment.h"
#include "game/time/native_real_time.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/frontend/engine/native_global_layers.h"
#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/flow/native_frontend_background.h"
#include "game/frontend/flow/native_startup_flow.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/text/native_movie_captions.h"
#include "game/race/session/native_career_final_pursuit.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/screens/native_loading_screen.h"
#include "game/frontend/screens/native_quick_race_screen.h"
#include "game/frontend/screens/native_career_pages.h"
#include "game/frontend/screens/native_rap_sheet.h"
#include "game/race/session/native_race_session.h"
#include "game/frontend/screens/native_quick_race_track_screen.h"
#include "game/frontend/screens/native_quick_race_briefing.h"
#include "game/frontend/screens/native_quick_race_options_screen.h"
#include "game/frontend/screens/native_car_select_screen.h"
#include "game/frontend/screens/native_settings_screen.h"
#include "game/frontend/screens/native_my_cars_screen.h"
#include "game/frontend/screens/native_menu_paint.h"
#include "game/frontend/screens/native_menu_parts.h"
#include "game/frontend/screens/native_menu_gauge_colours.h"
#include "game/frontend/screens/native_menu_numbers.h"
#include "game/frontend/screens/native_menu_decals.h"
#include "game/frontend/screens/native_challenge_series_screen.h"
#include "game/render/resources/texture_archive.h"
#include "game/video/playback/native_movie_player.h"
#include "game/video/streams/native_ea_movie_stream.h"
#include "platform/native_frontend_window.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace nfs::frontend::native {
namespace {
constexpr std::uint32_t kInitialize = 0x35f8620bu;
constexpr std::uint32_t kStart = 0x406415e3u;
constexpr std::uint32_t kMovieFinished = 0xc3960eb9u;

std::uint32_t Word(const std::uint8_t* bytes) {
    std::uint32_t value;
    std::memcpy(&value, bytes, sizeof value);
    return value;
}

class Resources {
public:
    NativePackageRegistry packages;
    NativeTextResources text;
    render::TextureArchive textures;
    NativeTrackMapFrame mapFrame;

    bool Load(const std::filesystem::path& path, std::string& error) {
        file::ResourceBundle bundle;
        if (!bundle.Read(path, error) || !Register(bundle.Bytes(), error)) {
            error = path.string() + ": " + error;
            return false;
        }
        LogInfo("Frontend resource %s", path.string().c_str());
        return true;
    }

    bool LoadManifest(bool widescreen, std::string& error) {
        std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/boot-bundles.txt"));
        if (!manifest) { error = "cannot open boot-bundles.txt"; return false; }
        std::string line;
        unsigned count = 0;
        while (std::getline(manifest, line)) {
            const auto first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos || line[first] == '#') continue;
            line = line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
            for (std::size_t at = 0; (at = line.find("{SCREEN}", at)) != std::string::npos;)
                line.replace(at, 8, widescreen ? "WIDESCREEN" : "THINSCREEN");
            std::replace(line.begin(), line.end(), '\\', '/');
            if (!Load(line, error)) return false;
            ++count;
        }
        if (!manifest.eof() || count == 0) {
            error = "invalid or empty boot-bundles.txt";
            return false;
        }
        return true;
    }

private:
    bool Register(std::span<const std::uint8_t> rest, std::string& error) {
        while (!rest.empty()) {
            if (rest.size() < 8) { error = "truncated resource chunk header"; return false; }
            const auto kind = Word(rest.data()), length = Word(rest.data() + 4);
            rest = rest.subspan(8);
            if (length > rest.size()) { error = "truncated resource chunk payload"; return false; }
            const auto payload = rest.first(length);
            if (kind == NativePackageRegistry::RawChunk || kind == NativePackageRegistry::CompressedChunk) {
                if (!packages.Register(kind, payload, error)) return false;
            } else if (kind == NativeTextResources::LanguageChunk || kind == NativeTextResources::FontChunk) {
                if (!text.RegisterChunk(kind, payload, error)) return false;
            } else if (kind == 0xb3300000u) {
                if (!textures.RegisterPack(payload, error)) return false;
            } else if (kind == 0x34201u) {
                if (!mapFrame.Register(payload, error)) return false;
            } else if ((kind & 0x80000000u) != 0 && !Register(payload, error)) return false;
            rest = rest.subspan(length);
        }
        return true;
    }
};

bool LocalizedMoviePath(std::string base,const NativeLanguageSelection& language,
        std::filesystem::path& path,std::string& error) {
    std::transform(base.begin(),base.end(),base.begin(),[](unsigned char c){return std::tolower(c);});
    std::string name = language.file.stem().string();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
    // BuildMoviePath (0x00516130): base, canonical language, region and VP6
    // suffix. Native startup retains the uninitialized build's region zero
    // (America); StateIsOneOfSix therefore chooses NTSC, independently of UI.
    path = std::filesystem::path("MOVIES") / (base + "_" + name + "_ntsc.vp6");
    std::error_code filesystemError;
    if (!std::filesystem::is_regular_file(path, filesystemError)) {
        error = "installed movie is unavailable: " + path.string();
        return false;
    }
    return true;
}

bool MoviePath(std::string_view package, const NativeLanguageSelection& language,
               std::filesystem::path& path, std::string& base, std::string& error) {
    std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/startup-movies.txt"));
    if (!manifest) { error = "cannot open startup-movies.txt"; return false; }
    std::string line;
    base.clear();
    while (std::getline(manifest, line)) {
        std::istringstream row(line);
        std::string name, movie;
        if (!(row >> name >> movie) || name.starts_with('#')) continue;
        if (NativePackageRegistry::NameHash(name) == NativePackageRegistry::NameHash(package)) {
            base = std::move(movie);
            break;
        }
    }
    if (base.empty()) { error = "startup movie has no external manifest entry"; return false; }
    return LocalizedMoviePath(base,language,path,error);
}

MainMenuEvent InputMessage(platform::frontend::Key key, bool boot) {
    using platform::frontend::Key;
    switch (key) {
    case Key::Left: return {0x9120409eu};
    case Key::Right: return {0xb5971bf1u};
    case Key::Up: return {0x911c0a4bu};
    case Key::Down: return {0x72619778u};
    case Key::Accept: return {boot ? kStart : 0x0c407210u};
    case Key::Back: case Key::Erase: return {0x911ab364u};
    case Key::Statistics: return {0xc519bfc4u};
    // FE_ACTION_B4 uses scan code 03; PackagePadEvents 5C2556 emits button 4.
    case Key::Showcase: return {0xc519bfbfu};
    case Key::Button4: return {0xc519bfc3u};
    case Key::ViewCart: return {0xb5af2461u};
    case Key::LeftShoulder: return {0x5073ef13u};
    case Key::RightShoulder: return {0xd9feec59u};
    case Key::Quit: return {0x62799a4cu};
    default: return {};
    }
}

class Session {
public:
    int Run() {
        std::string error;
        settingsScreen_.SetNavigationSound(&frontendSounds_);
        storage_.SetNavigationSound(&frontendSounds_);
        if (!window_.Open("Need for Speed Most Wanted", 1280, 720)) return 1;
        const bool wide = std::uint64_t(window_.Width()) * 3 > std::uint64_t(window_.Height()) * 4;
        language_ = SelectInstalledLanguage();
        if (language_.file.empty()) return Fail("no installed language package");
        if (!resources_.textures.Load(platform::BundledAssetPath("ROCKPORT_GAMEPAD.TPK"),error))
            LogWarn("Gamepad icon textures unavailable: %s",error.c_str());
        error.clear();
        if (!resources_.LoadManifest(wide, error) || !resources_.Load(language_.file, error) ||
            !background_.Load(std::filesystem::current_path(), resources_.packages, error) ||
            !resources_.Load(background_.PlatformPath(), error) ||
            !resources_.Load("CARS/TEXTURES.BIN", error) ||
            !resources_.Load(background_.CarTexturePath(), error) ||
            !globals_.Initialize(resources_.packages, resources_.text, resources_.textures, error) ||
            !music_.Load(std::filesystem::current_path(), error) ||
            !frontendSounds_.Load(std::filesystem::current_path(), error) ||
            !resources_.textures.Upload(window_.Device(), error) ||
            !garage_.Initialize(window_, background_, resources_.textures, error)) return Fail(error);
        dispatchSpeech_.EnterFrontend();
        LogInfo("Frontend registered %u packages, %u textures and %u fonts; language %s",
                static_cast<unsigned>(resources_.packages.Packages().size()),
                static_cast<unsigned>(resources_.textures.Textures().size()),
                static_cast<unsigned>(resources_.text.Fonts().size()), language_.file.string().c_str());
        char executablePath[32768];
        PathNextToModule("", executablePath, sizeof executablePath);
        executableDirectory_ = executablePath;
        startup_.Begin(wide);
        if (!Activate(startup_.CurrentPackage(), error)) return Fail(error);

        auto previous = std::chrono::steady_clock::now();
        time::AnchorNativePresentedFrames(previous);
        auto elapsedRemainder = std::chrono::steady_clock::duration::zero();
        for (;;) {
            if(!raceSession_)dispatchSpeech_.EnterFrontend();
            if(!frontendSounds_.Pump(settingsScreen_.FrontendEffectsGain(),error))return Fail(error);
            const auto now = std::chrono::steady_clock::now();
            const float frontendSeconds=std::chrono::duration<float>(now-previous).count();
            // GameFrame::YieldWhenAhead (663DCD) only sleeps on sub-ms frames.
            if (now - previous < std::chrono::milliseconds(1))
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            elapsedRemainder += now - previous;
            previous = now;
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(elapsedRemainder);
            elapsedRemainder -= elapsed;
            const auto milliseconds = static_cast<unsigned>(std::min<std::int64_t>(elapsed.count(), 1000));
            platform::frontend::Event input;
            while (window_.Poll(input)) {
                if (input.type == platform::frontend::EventType::Quit) return 0;
                if(arrest_.Active()) {
                    MainMenuEvent message{};
                    if(input.type==platform::frontend::EventType::KeyPress)message=InputMessage(input.key,false);
                    else if(input.type==platform::frontend::EventType::PointerMove || input.type==platform::frontend::EventType::PointerPress) {
                        const auto hit=arrest_.Dialog()?quitFrame_.HitTest(input.x,input.y):frame_.HitTest(input.x,input.y);
                        if(hit) {
                            if(!arrest_.Input({0xc98356bau,hit},error))return Fail(error);
                            if(input.type==platform::frontend::EventType::PointerPress)message={0x0c407210u,hit};
                        }
                    }
                    if(message.message&&!arrest_.Input(message,error))return Fail(error);
                    continue;
                }
                if (garageFade_) continue;
                if(settingsActive_ && input.type==platform::frontend::EventType::KeyPress) {
                    if(auto* controls=settingsScreen_.Controls();controls && controls->Capturing()){
                        if(input.bindingPress)controls->Capture(input.binding);
                        if(!settingsScreen_.WriteProfile(profile_.bytes,error))return Fail(error);
                        continue;
                    }
                }
                if(!outroMovie_.empty()) {
                    // FEAnyTutorial consumes Accept/Start immediately; its
                    // Back message has no completion arm. FEAnyMovie (559880)
                    // and InGameAnyMovie (57E400) gate prologue skips for 5s.
                    const auto message=input.type==platform::frontend::EventType::KeyPress
                        ? InputMessage(input.key,true).message
                        : input.type==platform::frontend::EventType::PointerPress?0xb5af2461u:0u;
                    const bool introduced=profile_.bytes.size()>0x4014 && profile_.bytes[0x4014]<=15;
                    if(video::IsMovieSkipInput(message,TutorialMovieActive() || introduced ||
                        now-outroStarted_>std::chrono::seconds(5)))movie_.Skip();
                    continue;
                }
                if (raceSession_) {
                    if(introScene_)continue;
                    if(auto* controls=raceSession_->Controls();controls&&controls->Capturing()&&input.type==platform::frontend::EventType::KeyPress){
                        if(input.bindingPress)controls->Capture(input.binding);
                        continue;
                    }
                    if (input.type == platform::frontend::EventType::KeyPress) raceSession_->Input(InputMessage(input.key, false));
                    else if (input.type == platform::frontend::EventType::PointerMove || input.type == platform::frontend::EventType::PointerPress)
                        raceSession_->Pointer(input.x,input.y,input.type == platform::frontend::EventType::PointerPress);
                    continue;
                }
                if (input.type == platform::frontend::EventType::TextInput) {
                    if (storage_.EditingName()) storage_.Text(input.text);
                    else if(boot_&&!storage_.Active()) {
                        const unsigned accepted=startup_.Text(input.text);
                        for(unsigned i=0;i<accepted;++i)frontendSounds_.Play(4);
                        if(accepted&&!startup_.ApplyProfileCodes(profile_.bytes,error))return Fail(error);
                        if(!quit_.Active())if(auto prompt=startup_.TakeNotice())
                            if(!quit_.OpenNotice(resources_.packages,resources_.text,*prompt,error))return Fail(error);
                        DrainOwnerMessages();
                    }
                    continue;
                }
                // The alias keyboard owns text and editing keys while the parent dialog disables its buttons.
                if(storage_.EditingName() && storage_.Active() && input.type==platform::frontend::EventType::KeyPress) {
                    using platform::frontend::Key;
                    if(input.key==Key::Erase)storage_.Text("\b");
                    else PhysicalInput(InputMessage(input.key,false));
                    continue;
                }
                // CreditsScreen receives the physical exit action while its rolling
                // presentation keeps the package widgets disabled.
                const bool creditsExit = settingsActive_ && settingsScreen_.CreditsActive() &&
                    input.type == platform::frontend::EventType::KeyPress &&
                    (input.key == platform::frontend::Key::Back || input.key == platform::frontend::Key::Accept);
                if (!quit_.Active() && !events_.InputEnabled() && !creditsExit) continue;
                MainMenuEvent message;
                if (input.type == platform::frontend::EventType::KeyPress)
                    message = InputMessage(input.key, boot_ && !storage_.Active() && !quit_.Active());
                else if (input.type == platform::frontend::EventType::PointerMove ||
                         input.type == platform::frontend::EventType::PointerPress) {
                    const auto guid = PointerHit(input.x, input.y);
                    if (guid == 0 && mainMenu_ && !quit_.Active()) PhysicalInput({0xc98356bau});
                    if (guid != 0 && (!boot_ || storage_.Active() || quit_.Active())) {
                        PhysicalInput({0xc98356bau, guid});
                        if (input.type == platform::frontend::EventType::PointerPress)
                            message = {0x0c407210u, guid};
                    } else if (input.type == platform::frontend::EventType::PointerPress && boot_)
                        message = {0xb5af2461u};
                }
                if (message.message != 0) {
                    if (boot_ && startup_.IsMovie() && video::IsMovieSkipInput(message.message, movieSkippable_))
                        movie_.Skip();
                    PhysicalInput(message);
                }
            }
            if(arrest_.Active()) {
                if(!arrest_.Advance(frontendSeconds,error))return Fail(error);
                if(arrest_.Complete()) {
                    const auto result=arrest_.Profile();
                    std::vector<std::uint8_t> updated(result.begin(),result.end());
                    if(!SaveCareer(updated,error))return Fail(error);
                    selectionFlags_=arrest_.SelectionFlags();arrest_.Close();
                    if(!Activate("Car_Select.fng",error))return Fail(error);
                    continue;
                }
                backgroundEvents_.AdvanceSeconds(*background_.Overlay(),frontendSeconds);
                for(const auto event:backgroundEvents_.TakeNotifications())background_.Notify(event.message);
                PrepareFrontendMusicOwner();
                if(!music_.PumpLicensed(false,settingsScreen_.MusicProfile(profile_.bytes),settingsScreen_.MenuMusicGain(),error) ||
                   !window_.ApplyPendingVideoSettings() ||
                   !xboxTreatment_.Prepare(window_,std::filesystem::current_path(),resources_.textures,error) ||
                   !garage_.PrepareProfileResources(window_,error) || !window_.Begin())return Fail(error);
                bool drawn=garage_.Render(window_,background_,frontendSeconds,error);
                if(drawn)drawn=treatment_.RenderMotion(window_,std::filesystem::current_path(),garage_.TreatmentCameraFrame(),true,
                    platform::ReadNativeDepthOfFieldDetail(),error);
                if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360) {
                    // NISActivity::Finish restores ICE permission before returning to
                    // the garage. DampedPoseCameraMover476870 has kind9.
                    const render::NativeXboxMotionView motion{garage_.TreatmentCameraFrame(),true,9,false};
                    drawn=drawn&&xboxTreatment_.Render(window_,true,error,motion);
                } else drawn=drawn&&treatment_.Render(window_,std::filesystem::current_path(),resources_.textures,true,error);
                drawn=drawn&&backgroundFrame_.Render(window_,*background_.Overlay(),resources_.textures,resources_.text);
                drawn=drawn&&frame_.Render(window_,arrest_.Package(),resources_.textures,resources_.text);
                if(auto*dialog=arrest_.Dialog())drawn=drawn&&quitFrame_.Render(window_,*dialog,resources_.textures,resources_.text);
                if(auto*trax=globals_.TraxPackage())drawn=drawn&&traxFrame_.Render(window_,*trax,resources_.textures,resources_.text);
                constexpr unsigned pointerKey=0x6b6a294fu;
                if(const auto* pointer=resources_.textures.Find(pointerKey))
                    drawn=drawn&&window_.DrawMenuPointer(resources_.textures.Image(pointerKey),pointer->width,pointer->height);
                if(!window_.End(false)||!drawn)return Fail("cannot present arrest screen");
                continue;
            }
            if(!outroMovie_.empty()) {
                if(raceSession_)raceSession_->ConsumeInactiveFrameClock();
                if(!movie_.Pump(window_,milliseconds,error))return Fail(error);
                if(TutorialMovieActive())outroEvents_.AdvanceSeconds(outroPackage_,frontendSeconds);
                if(captions_.Active())captions_.Update(movie_.PlaybackSeconds(),resources_.text);
                if(!window_.ApplyPendingVideoSettings() || !window_.Begin())return Fail("cannot begin career movie frame");
                const bool drawn=frame_.Render(window_,outroPackage_,resources_.textures,
                    resources_.text,&movie_,captions_.Active() || TutorialMovieActive());
                if(!window_.End(true) || !drawn)return Fail("cannot present career movie");
                if(!movie_.Finished())continue;
                if(raceSession_ && outroPackage_.Hash()==NativePackageRegistry::NameHash("InGameAnyMovie.fng")){
                    raceSession_->InGameMovieFinished(outroMovie_);
                }
                movie_.Close();
                captions_={};
                const bool careerTutorial=careerPagesActive_ && !raceSession_ &&
                    (outroMovie_=="bounty_tutorial" || outroMovie_=="pursuit_tutorial");
                outroMovie_.clear();
                if(std::exchange(challengeTutorial_,false)){
                    outroEvents_.Clear();
                    challenge_.HandleMessage({kMovieFinished});
                    continue;
                }
                if(careerTutorial){
                    careerPages_.ResumeAfterTutorial(std::exchange(startAfterTutorial_,NativeCareerEntry::None));
                    continue;
                }
                if(!raceSession_) {
                    // A movie replay opened from the Bio page returns to that
                    // same screen with its selected rival (FEAnyMovieScreen).
                    if(careerPagesActive_ && careerPages_.BrowsingBio())continue;
                    if(firstSafehouseMovie_) {
                        firstSafehouseMovie_=false;
                        selectionFlags_=1u;
                        if(!Activate("SafeHouseRivalBio.fng",error))return Fail(error);
                        continue;
                    }
                    std::vector<std::uint8_t> updated;
                    if(profile_.bytes[0x4014]==15 && !(profile_.bytes[0x401b]&0x20u))
                        if(!race::native::ApplyNativeFirstRivalIntroduced(profile_.bytes,updated,error) ||
                           !SaveCareer(updated,error))return Fail(error);
                    selectionFlags_=1u;
                    if(!Activate("SafeHouseReputationOverview.fng",error))return Fail(error);
                    continue;
                }
            }
            if (raceSession_) {
                if(raceSession_->TakeTollboothTutorialRequest()){
                    if(!OpenTutorialMovie("tollbooth_tutorial",1u,error))return Fail(error);
                    auto updated=profile_.bytes;updated[0x401c]|=1u;
                    if(!NativeProfileImage::Sign(updated)||!SaveCareer(updated,error))return Fail(error);
                    continue;
                }
                if(introScene_) {
                    if(!raceSession_->RenderActivityScene(window_,*introScene_,milliseconds,error))return Fail(error);
                    if(introScene_->Finished()) {
                        const auto root=std::filesystem::current_path();
                        race::native::NativeCareerIntroTransition next;
                        if(!race::native::AdvanceNativeCareerIntroNis(root,introActivity_.collectionKey,next,error))return Fail(error);
                        if(next.action!=race::native::NativeCareerIntroAction::Race)return Fail("unsupported activity after career NIS");
                        if(!race::native::PrepareNativeCareerIntroLaunch(root,profile_.bytes,cars_,launch_,error,!race::native::NativeCareerIntroPending(profile_.bytes)))return Fail(error);
                        if(launch_.event.collectionKey!=next.activity.collectionKey)return Fail("unexpected race after career NIS");
                        introScene_.reset();
                        ReleaseDriving();
                        if(!StartDriving(error))return loadingQuitRequested_?0:Fail(error);
                        previous=std::chrono::steady_clock::now();elapsedRemainder={};
                    }
                    continue;
                }
                if(careerFade_) {
                    careerFade_->Advance(FrontendEvents::TimelineStep(frontendSeconds));
                    if(!raceSession_->FrameWithOverlay(window_,milliseconds,error,&*careerFade_))return Fail(error);
                    careerFade_.reset();
                    raceSession_->ScriptedExitFlowReadyForOutro();
                } else if (!raceSession_->FrameWithOverlay(window_,milliseconds,error,globals_.TraxPackage())) return Fail(error);
                if(const auto roaming=raceSession_->TakeFreeRoamTransition()) {
                    launch_=*roaming;
                    rivalRun_=false;pendingRivalOutcome_.reset();rivalRewards_.clear();
                    if(!raceSession_->ApplyProfileOptions(profile_.bytes,0,error,language_.key!=0))return Fail(error);
                }
                if(!raceSession_->PublishOpponentFinishRating(profile_.bytes,error))return Fail(error);
                bool bindingsChanged=false;
                if(!raceSession_->PublishChangedOptions(profile_.bytes,error,&bindingsChanged))return Fail(error);
                if(bindingsChanged&&!window_.ConfigureDrivingInput(raceSession_->ControlProfile()))return Fail("invalid updated race driving bindings");
                std::vector<std::uint8_t> tunedProfile;
                if(!raceSession_->PumpPerformanceTuning(profile_.bytes,tunedProfile,error))return Fail(error);
                // StoreSettings576170 updates the resident customization row and vehicle.
                // Its next ordinary profile save writes that row to the MC02 container.
                if(!tunedProfile.empty())profile_.bytes=std::move(tunedProfile);
                globals_.AdvanceSeconds(frontendSeconds);
                if(!PumpDrivingMusic(error))return Fail(error);
                std::vector<std::uint8_t> smsProfile;
                if(!raceSession_->PumpCareerSms(profile_.bytes,smsProfile,error))return Fail(error);
                if(!smsProfile.empty()&&!SaveCareer(smsProfile,error))return Fail(error);
                unsigned safehouseMarker=0;
                if(raceSession_->TakeFirstSafehouseArrival(safehouseMarker)) {
                    std::string movie;
                    if(!race::native::ReadNativeFirstSafehouseMovie(movie,error))return Fail(error);
                    std::vector<std::uint8_t> updated;
                    if(!race::native::ApplyNativeFirstSafehouseArrival(profile_.bytes,safehouseMarker,updated,error) ||
                       !SaveCareer(updated,error))return Fail(error);
                    ReleaseDriving();
                    firstSafehouseMovie_=true;
                    if(!OpenCareerMovie(movie,"FEAnyMovie.fng",error))return Fail(error);
                    continue;
                }
                if(raceSession_->HasScriptedExit()) {
                    auto script=raceSession_->TakeScriptedExitEvents();
                    if(script.enterPostRace) {
                        std::vector<std::uint8_t> updated;
                        if(!raceSession_->MarkScriptedExitProfile(profile_.bytes,updated,error) ||
                           !SaveCareer(updated,error))return Fail(error);
                        if(script.fade) {
                            // FadeScreenOn 62C9A0 selects the package's immediate black frame.
                            const auto* source=resources_.packages.Materialize("FadeScreen.fng",error);
                            if(!source)return Fail(error);
                            careerFade_=*source;
                            auto* surface=careerFade_->FindHash(0x027ff2dcu);
                            if(!surface || !surface->SelectScript(0x5079c8f8u))
                                return Fail("missing career fade script in FadeScreen.fng");
                            continue;
                        }
                        raceSession_->ScriptedExitFlowReadyForOutro();
                        script=raceSession_->TakeScriptedExitEvents();
                    }
                    if(script.playOutroMovie) {
                        if(!OpenCareerMovie(script.movie,"InGameAnyMovie.fng",error))return Fail(error);
                        continue;
                    }
                    if(script.carLot) {
                        ReleaseDriving();
                        selectionFlags_=0x8001u;
                        if(!Activate("Car_Select.fng",error))return Fail(error);
                        continue;
                    }
                }
                std::vector<std::uint8_t> speedCameraProfile;
                if(!raceSession_->PumpSpeedCameraSave(profile_.bytes,speedCameraProfile,error)||
                   (!speedCameraProfile.empty()&&!SaveCareer(speedCameraProfile,error)))return Fail(error);
                ai::NativePursuitSnapshot pursuit;
                const bool abandonedRace=raceSession_->TakeAbandonedRacePursuit(pursuit);
                if(abandonedRace || raceSession_->TakePursuitOutcome(pursuit)) {
                    // Restricted Quit Race to Free Roam retains the arrest;
                    // the existing free-roam owner commits it exactly once.
                    if(abandonedRace)launch_.mode=race::native::NativeDriveMode::FreeRoam;
                    const auto root=std::filesystem::current_path();
                    const bool evaded=pursuit.phase==ai::NativePursuitPhase::Evaded;
                    std::vector<race::native::NativeCareerMilestone> before,after,awarded;
                    if(evaded&&!race::native::ReadNativeCareerMilestones(root,profile_.bytes,profile_.bytes[0x4014],before,error))return Fail(error);
                    std::vector<std::uint8_t> updated,earned;
                    if(!race::native::ApplyNativePursuitResult(profile_.bytes,launch_.ride.recordKey,pursuit,updated,error) ||
                       !race::native::ApplyNativeCareerMilestoneOutcome(root,updated,launch_.ride.recordKey,pursuit,earned,error))return Fail(error);
                    if(pursuit.phase==ai::NativePursuitPhase::Busted) {
                        // 595E20/58CEF0 owns payment and strikes. Commit this
                        // already-recorded outcome once, after its choice.
                        if(!arrest_.Open(std::filesystem::current_path(),resources_.packages,resources_.text,resources_.textures,
                            earned,launch_.ride.recordKey,pursuit.infractions,language_.key,error))return Fail(error);
                        if(!resources_.textures.Upload(window_.Device(),error))return Fail(error);
                        ReleaseDriving();
                        if(!background_.SelectCar(launch_.ride,error) ||
                           !garage_.Initialize(window_,background_,resources_.textures,error,&launch_.ride))return Fail(error);
                        previewRecord_=launch_.ride.recordKey;
                        // The i686 transition publishes its garage ride before
                        // Infractions.fng. Reuse the career garage's complete
                        // resource/camera setup while the arrest owner takes input.
                        selectionFlags_=1;
                        if(!Activate("Car_Select.fng",error))return Fail(error);
                        continue;
                    }
                    if(evaded) {
                        if(!race::native::ReadNativeCareerMilestones(root,earned,earned[0x4014],after,error))return Fail(error);
                        for(const auto& row:after)if(!row.speedTrap&&row.phase==4) {
                            const auto previous=std::find_if(before.begin(),before.end(),[&](const auto& old){return !old.speedTrap&&old.key==row.key;});
                            if(previous!=before.end()&&previous->phase!=4)awarded.push_back(row);
                        }
                    }
                    if(!SaveCareer(earned,error))return Fail(error);
                    // EShowMilestones641FE0 is presentation of this committed
                    // result. Continuing either screen never applies it again.
                    if(evaded&&!raceSession_->ShowPursuitRewards(pursuit,awarded,after,error))return Fail(error);
                }
                if(raceSession_->TakeChallengePartsAward()){
                    std::vector<std::uint8_t> updated;
                    if(!race::native::ApplyNativeChallengePartsAward(profile_.bytes,updated,error) ||
                       !SaveCareer(updated,error))return Fail(error);
                }
                if(auto completed=raceSession_->TakeCompletion();completed &&
                   (completed->mode==race::native::NativeDriveMode::CareerRace ||
                    completed->mode==race::native::NativeDriveMode::ChallengeSeries)) {
                    const auto root=std::filesystem::current_path();
                    std::vector<std::uint8_t> updated;
                    std::string saveError;
                    if(completed->event.group==16) {
                        race::native::NativeCareerIntroTransition next;
                        if(!race::native::ApplyNativeCareerIntroResult(root,profile_.bytes,*completed,updated,next,saveError) ||
                           (next.profileChanged && !SaveCareer(updated,saveError))) {
                            raceSession_->SaveFailed();
                            LogError("Career intro outcome: %s",saveError.c_str());
                        } else {
                            pendingIntroTransition_=std::move(next);
                        }
                    } else if(rivalRun_ && completed->mode==race::native::NativeDriveMode::CareerRace) {
                        race::native::NativeRivalOutcome next;
                        if(!race::native::ApplyNativeRivalRaceResult(root,profile_.bytes,catalog_,*completed,updated,next,saveError) ||
                           (!next.completed && !SaveCareer(updated,saveError))) {
                            raceSession_->SaveFailed();
                            LogError("Rival challenge result was not saved: %s",saveError.c_str());
                        } else {
                            // Original secondary markers are transient. The final
                            // win and rank are committed after the two picks.
                            if(next.completed)profile_.bytes=std::move(updated);
                            pendingRivalOutcome_=std::move(next);
                            LogInfo("Rival challenge result: %s position %u",completed->event.eventId.c_str(),completed->position);
                        }
                    } else if(!completed->timeExpired && !completed->vehicleFailed && (completed->position==1 || completed->event.type==3)) {
                        const bool applied=completed->mode==race::native::NativeDriveMode::ChallengeSeries
                            ? race::native::ApplyNativeChallengeResult(root,profile_.bytes,*completed,updated,saveError)
                            : race::native::ApplyNativeCareerResult(root,profile_.bytes,*completed,updated,saveError);
                        if(applied &&
                           SaveCareer(updated,saveError)) {
                            LogInfo("Race result saved: event %s, position %u, elapsed %.3f best lap %.3f max speed %.3f average speed %.3f",
                                completed->event.eventId.c_str(),completed->position,completed->elapsedSeconds,completed->bestLapSeconds,
                                completed->topSpeed,completed->averageSpeed);
                        } else {
                            raceSession_->SaveFailed();
                            LogError("Career result was not saved: %s",saveError.c_str());
                        }
                    }
                }
                if(pendingRivalOutcome_ && raceSession_->ReturnRequested()) {
                    const auto next=std::exchange(pendingRivalOutcome_,{});
                    if(next->nextRace) {
                        if(!race::native::PrepareNativeRivalRaceLaunch(std::filesystem::current_path(),profile_.bytes,
                            cars_,catalog_,next->nextRace->eventHash,launch_,error))return Fail(error);
                        if(next->nextRace->type==8){
                            std::vector<std::uint8_t> setup;
                            if(!race::native::PrepareNativeFinalPursuitLaunch(std::filesystem::current_path(),profile_.bytes,
                                launch_,setup,error)||!cars_.Load(std::filesystem::current_path(),setup,error))return Fail(error);
                            profile_.bytes=std::move(setup);
                        }
                        ReleaseDriving();
                        if(!StartDriving(error))return loadingQuitRequested_?0:Fail(error);
                        previous=std::chrono::steady_clock::now();elapsedRemainder={};
                        continue;
                    }
                    ReleaseDriving();rivalRun_=false;
                    if(next->finalPursuit){
                        std::vector<std::uint8_t> ended;
                        if(!race::native::ApplyNativeFinalPursuitEnd(std::filesystem::current_path(),profile_.bytes,catalog_,ended,error)||
                           !SaveCareer(ended,error)||!cars_.Load(std::filesystem::current_path(),profile_.bytes,error))return Fail(error);
                        careerEnding_=true;selectionFlags_=1u;
                        if(!background_.SelectCar(launch_.ride,error)||
                           !garage_.Initialize(window_,background_,resources_.textures,error,&launch_.ride)||
                           !Activate("GameWon.fng",error))return Fail(error);
                        continue;
                    }
                    rivalRewards_=next->rewards;
                    if(!background_.SelectCar(launch_.ride,error) ||
                       !garage_.Initialize(window_,background_,resources_.textures,error,&launch_.ride))return Fail(error);
                    previewRecord_=launch_.ride.recordKey;selectionFlags_=1u;
                    if(!Activate("SafeHouseRivalChallenge.fng",error))return Fail(error);
                    continue;
                }
                if(pendingIntroTransition_ && (raceSession_->ReturnRequested() || raceSession_->NoPostRaceScreen())) {
                    const auto next=std::exchange(pendingIntroTransition_,{});
                    if(next->action==race::native::NativeCareerIntroAction::Race ||
                       next->action==race::native::NativeCareerIntroAction::RetryRace) {
                        const auto root=std::filesystem::current_path();
                        if(!race::native::PrepareNativeCareerIntroLaunch(root,profile_.bytes,cars_,launch_,error,!race::native::NativeCareerIntroPending(profile_.bytes)))return Fail(error);
                        if(launch_.event.collectionKey!=next->activity.collectionKey)return Fail("unexpected next DDay race");
                        ReleaseDriving();
                        if(!StartDriving(error))return loadingQuitRequested_?0:Fail(error);
                        previous=std::chrono::steady_clock::now();elapsedRemainder={};
                        continue;
                    }
                    if(next->action==race::native::NativeCareerIntroAction::Nis) {
                        auto scene=std::make_unique<nis::NativeActivitySceneRenderer>();
                        if(!scene->Load(std::filesystem::current_path(),next->activity,cars_,next->nis,error))return Fail(error);
                        introActivity_=next->activity;
                        introScene_=std::move(scene);
                        previous=std::chrono::steady_clock::now();elapsedRemainder={};
                        continue;
                    }
                    LogInfo("Career intro activity %s awaits scripted exit owner",next->activity.eventId.c_str());
                }
                if (raceSession_->ReturnRequested()) {
                    unsigned safehouseRespawn=0;
                    if(raceSession_->TakeSafehouseArrival(safehouseRespawn)) {
                        std::vector<std::uint8_t> updated;
                        if(!race::native::ApplyNativeSafehouseArrival(profile_.bytes,safehouseRespawn,updated,error)||
                           !SaveCareer(updated,error))return Fail(error);
                    }
                    ReleaseDriving();
                    const bool challenge=launch_.mode==race::native::NativeDriveMode::ChallengeSeries;
                    const bool career = launch_.mode==race::native::NativeDriveMode::CareerRace ||
                                        launch_.mode==race::native::NativeDriveMode::FreeRoam;
                    const bool intro=career && launch_.event.group==16;
                    selectionFlags_ = intro ? 0x100u : career ? 1u : 0u;
                    const auto returnRide=challenge&&challengeReturnRide_?*challengeReturnRide_:launch_.ride;
                    if (!background_.SelectCar(returnRide,error) ||
                        !garage_.Initialize(window_,background_,resources_.textures,error,&returnRide)) return Fail(error);
                    previewRecord_=returnRide.recordKey;
                    if(challenge)challengeReturnRide_.reset();
                    const auto destination=launch_.mode==race::native::NativeDriveMode::CareerRace&&launch_.event.type==8?
                        "MainMenu_Sub.fng":challenge?"ChallengeSeries.fng":!intro && launch_.mode==race::native::NativeDriveMode::CareerRace?
                        "SafeHouseRaceSheet.fng":career?"MainMenu_Sub.fng":"MainMenu.fng";
                    if (!Activate(destination,error)) return Fail(error);
                }
                continue;
            }
            if (quit_.QuitRequested()) return 0;
            if (!quitError_.empty()) return Fail(quitError_);
            quit_.AdvanceSeconds(frontendSeconds);
            if(boot_&&!quit_.Active())if(auto prompt=startup_.TakeNotice())
                if(!quit_.OpenNotice(resources_.packages,resources_.text,*prompt,error))return Fail(error);
            careerDialog_.AdvanceSeconds(frontendSeconds);
            if (quit_.QuitRequested()) return 0;
            if (boot_ && startup_.IsMovie()) {
                if (!movie_.Pump(window_, milliseconds, error)) return Fail(error);
                if (movie_.Finished()) Dispatch({kMovieFinished});
            }
            events_.AdvanceSeconds(*package_,frontendSeconds);
            DrainNotifications();
            if (captions_.Active()) captions_.Update(movie_.PlaybackSeconds(), resources_.text);
            if (ShowGarageBackground())
                backgroundEvents_.AdvanceSeconds(*background_.Overlay(),frontendSeconds);
            for(const auto& event:backgroundEvents_.TakeNotifications()) background_.Notify(event.message);
            PrepareFrontendMusicOwner();
            if (!boot_ && !music_.PumpLicensed(false,settingsScreen_.MusicProfile(profile_.bytes),settingsScreen_.MenuMusicGain(),error))
                return Fail(error);
            if(boot_) {
                const bool title=package_->Name()=="WS_MW_LS_Splash.fng";
                if(title) {
                    if(!music_.PumpTitle(settingsScreen_.MenuMusicGain(),error))return Fail(error);
                } else if(!music_.Pump(false,error))return Fail(error);
            }
            if (const auto* track = music_.TakeStartedTrack()) {
                if (settingsScreen_.MenuMusicGain() > 0.f &&
                    !globals_.PublishTrack({track->title, track->artist, track->album}, false, error))
                    return Fail(error);
                LogInfo("EA Trax playing %s - %s", track->artist.c_str(), track->title.c_str());
            }
            globals_.AdvanceSeconds(frontendSeconds);
            if (scanRequested_) {
                scanRequested_ = false;
                if (!ReadNativeStartupSettings(executableDirectory_, settings_, error)) return Fail(error);
                LogInfo("Frontend storage scan found %u profile containers; no profile loaded", static_cast<unsigned>(settings_.profiles.size()));
                if (NativePackageRegistry::NameHash(package_->Name()) == NativePackageRegistry::NameHash("MC_Main.fng")) {
                    if (!storage_.BindPackage(*package_, settings_, error,&resources_.text)) return Fail(error);
                } else startup_.CompleteStorageScan(settings_.storageReadable);
            }
            if (storage_.Completed() && startup_.StoragePending()) startup_.CompleteStorageScan(true);
            const auto alias=storage_.TakeCreateRequest();
            if(!alias.empty()) {
                const bool created=profile_.Create(std::filesystem::current_path(),executableDirectory_/"saves",
                                                   alias,resources_.text,error,language_.key!=0);
                if(created) {
                    initialCarChecksum_=profile_.version;previewRecord_=0xffffffffu;
                    LogInfo("Created profile %s",profile_.name.c_str());
                } else LogError("Creating profile %s: %s",alias.c_str(),error.c_str());
                    if(created&&!startup_.ApplyProfileCodes(profile_.bytes,error))return Fail(error);
                    if(created&&!settingsScreen_.ReadProfile(profile_.bytes,language_.key!=0,error))return Fail(error);
                    storage_.ProfileLoaded(created);
            }
            const auto requestedProfile = storage_.TakeProfileRequest();
            if(const auto deleted=storage_.TakeDeleteRequest();!deleted.empty()) {
                std::error_code ec;
                const bool removed=std::filesystem::remove(deleted,ec);
                if(removed) {
                    // CompleteDeletedSave 519050 ends the signed-in session
                    // only when the removed alias is the current profile.
                    if(profile_.sourcePath==std::filesystem::absolute(deleted)) {
                        profile_={};previewRecord_=0xffffffffu;
                    }
                    // Remove only an empty alias folder; unrelated files stay.
                    std::error_code ignored;
                    std::filesystem::remove(deleted.parent_path(),ignored);
                } else LogError("Deleting profile %s: %s",deleted.string().c_str(),ec.message().c_str());
                storage_.DeleteCompleted(removed);
                if(!ReadNativeStartupSettings(executableDirectory_,settings_,error))return Fail(error);
            }
            if (!requestedProfile.empty()) {
                if (initialCarChecksum_ == 0 && !ReadNativeInitialCarChecksum(
                        std::filesystem::current_path(), initialCarChecksum_, error)) {
                    return Fail("Cannot load the initial car database: " + error);
                } else {
                    const bool loaded = profile_.Read(requestedProfile, initialCarChecksum_, error);
                    if (loaded) previewRecord_ = 0xffffffffu;
                    if (loaded)
                        LogInfo("Frontend loaded profile %s (%u bytes, initial car checksum %08x)",
                                profile_.name.c_str(), static_cast<unsigned>(profile_.bytes.size()), profile_.version);
                    else LogError("Frontend profile %s: %s", requestedProfile.string().c_str(), error.c_str());
                    if(loaded&&!startup_.ApplyProfileCodes(profile_.bytes,error))return Fail(error);
                    if(loaded&&!settingsScreen_.ReadProfile(profile_.bytes,language_.key!=0,error))return Fail(error);
                    storage_.ProfileLoaded(loaded);
                }
            }
            if (profileManager_) profileMenu_.Update(static_cast<float>(milliseconds) / 1000.0f);
            if (profileManager_ || (settingsActive_ && !settingsScreen_.PageActive())) {
                if(auto* back=package_->FindHash(0xc0a32823u)) {
                    const auto show=[&](auto&& self,NativeObject& object)->void {
                        if(object.flags&0x40u)return;
                        object.flags=(object.flags&~1u)|0x02400000u;
                        for(auto child:object.children)self(self,package_->Objects()[child]);
                    };
                    show(show,*back);
                }
            }
            if (mainMenu_) menu_.Update(static_cast<float>(milliseconds) / 1000.0f);
            if (settingsActive_) {
                if(auto* controls=settingsScreen_.Controls())controls->SetGamepadConnected(window_.HasGamepad());
                settingsScreen_.Update(static_cast<float>(milliseconds) / 1000.0f);
            }
            if (quickEntry_) quickRace_.Update(static_cast<float>(milliseconds) / 1000.0f);
            if (careerPagesActive_) {
                careerPages_.Update(static_cast<float>(milliseconds)/1000.f);
                if(careerPages_.TakeTipsRequest()&&!careerPages_.OpenTips(resources_.packages,error))return Fail(error);
                if (!careerPages_.Error().empty()) return Fail(careerPages_.Error());
            }
            if(optionsActive_)options_.UpdateControls();
            if (trackActive_) {
                const auto* track=track_.SelectedEvent();
                package_->SetTreeVisible(0xc0a32823u,true);
                package_->SetTreeVisible(0x73dcb662u,track && !track->locked);
                package_->SetTreeVisible(0x84bcf2b5u,false);
                track_.Update(static_cast<float>(milliseconds) / 1000.0f);
                if (!track_.Error().empty()) return Fail(track_.Error());
            }
            if (briefingActive_) briefing_.Update(static_cast<float>(milliseconds) / 1000.0f);
            if (carSelectActive_) carSelect_.Update(static_cast<float>(milliseconds) / 1000.0f);
            if(package_->Name()=="Showcase.fng"){
                if(const auto* car=cars_.FindRecord(previewRecord_)){
                    if(auto* logo=package_->FindHash(0x3e01ad1du))logo->resourceHash=car->makerLogo;
                    if(auto* logo=package_->FindHash(0xb05dd708u))logo->resourceHash=car->secondaryLogo;
                }
                package_->SetTreeVisible(0xc0a32823u,true);
            }
            if(customizeActive_){
                customizeMenu_.Update(static_cast<float>(milliseconds)/1000.0f);
                for(auto hash:{0xf2492598u,0x8d1559a4u,0xcffb7033u,0xdc6ee739u})
                    package_->SetTreeVisible(hash,false);
                for(auto hash:{0xc0a32823u,0x4170d94fu,0x18a4384fu})package_->SetTreeVisible(hash,true);
                // CustomizeSubScreen::Refresh shows Max Performance only in
                // ordinary MyCars' performance catalogue, outside career.
                const bool maximum=customizeCategory_==0x802u && (selectionFlags_&0x21u)==0x20u;
                package_->SetTreeVisible(0x8805e665u,maximum);
                if(maximum)if(auto* button=package_->FindHash(0x8805e665u);button&&button->currentScriptHash!=0x5079c8f8u)
                    button->SelectScript(0x5079c8f8u);
            }
            if(paintActive_||paintCartActive_){
                paint_.Update(static_cast<float>(milliseconds)/1000.f);
                if(const auto* car=paint_.TakePreview())
                    if(!background_.SelectCar(*car,error) || !garage_.Initialize(window_,background_,resources_.textures,error,car))return Fail(error);
                if(paint_.TakeCheckoutRequest()) {
                    applyPaint_=true;
                    if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x71d9e710u,error))return Fail(error);
                }
            }
            if(partsActive_) {
                parts_.Update(static_cast<float>(milliseconds)/1000.f);
                if(!parts_.PrepareResources(resources_.textures,window_.Device(),error))return Fail(error);
                if(parts_.TakeStageRequest())paint_.AdoptPendingParts(parts_.PendingCar(),parts_.TitleKey());
                if(const auto* car=parts_.TakePreview())
                    if(!background_.SelectCar(*car,error) || !garage_.Initialize(window_,background_,resources_.textures,error,car))return Fail(error);
            }
            if(gaugeColoursActive_) {
                gaugeColours_.Update(static_cast<float>(milliseconds)/1000.f);
                if(!gaugeColours_.PrepareResources(resources_.textures,window_.Device(),error))return Fail(error);
                if(gaugeColours_.TakeStageRequest()) {
                    gaugeColourCar_=gaugeColours_.PendingCar();
                    paint_.AdoptPendingParts(gaugeColourCar_,0x78980a6bu);
                }
            }
            if(numbersActive_) {
                numbers_.Update(static_cast<float>(milliseconds)/1000.f);
                if(numbers_.TakeStageRequest())paint_.AdoptPendingParts(numbers_.PendingCar(),0x6857e5acu);
                if(const auto* car=numbers_.TakePreview())
                    if(!background_.SelectCar(*car,error) || !garage_.Initialize(window_,background_,resources_.textures,error,car))return Fail(error);
            }
            if(decalsActive_) {
                decals_.Update(static_cast<float>(milliseconds)/1000.f);
                if(!decals_.Error().empty())return Fail(decals_.Error());
                if(decals_.TakeStageRequest())paint_.AdoptPendingParts(decals_.PendingCar(),0x955980bcu);
                if(const auto* car=decals_.TakePreview())
                    if(!background_.SelectCar(*car,error) || !garage_.Initialize(window_,background_,resources_.textures,error,car))return Fail(error);
            }
            if (myCarsActive_) myCars_.Update(static_cast<float>(milliseconds) / 1000.0f);
            if (challengeActive_) {
                challenge_.Update(static_cast<float>(milliseconds)/1000.0f);
                if(!challenge_.Error().empty())return Fail(challenge_.Error());
                if(challenge_.TakeTutorialRequest()){
                    if(!OpenChallengeTutorial(error))return Fail(error);
                    continue;
                }
                if(auto requested=challenge_.TakeLaunchRequest()) {
                    if(requested->type==8&&!race::native::NativePursuitChallenge::SupportsGoal(requested->nameHash)){
                        LogWarn("Challenge %s requires its physical roadblock/spike-strip event owner",requested->eventId.c_str());
                        continue;
                    }
                    if(requested->type==0||requested->type==4||requested->type==8) {
                        if(!cars_.Load(std::filesystem::current_path(),profile_.bytes,error))return Fail(error);
                        const auto* previousRide=cars_.FindRecord(previewRecord_);
                        if(!previousRide)previousRide=cars_.FindRecord(cars_.DefaultRecordKey());
                        if(!previousRide)return Fail("Challenge Series return requires its current garage ride");
                        challengeReturnRide_=*previousRide;
                        if(!PrepareNativeChallengeLaunch(std::filesystem::current_path(),*requested,launch_,error))return Fail(error);
                        launch_.manualTransmission=challenge_.TakeTransmissionSelection();
                        if(!StartDriving(error))return loadingQuitRequested_?0:Fail(error);
                        previous=std::chrono::steady_clock::now();elapsedRemainder={};
                        continue;
                    }
                    LogWarn("Native Challenge Series cannot launch event %s (type %d); selection retained",
                            requested->eventId.c_str(),requested->type);
                }
            }
            const NativePlayerCar* preview = myCarsActive_ ? myCars_.SelectedCar() : carSelectActive_ ? carSelect_.SelectedCar() :
                (briefingActive_ && briefing_.InputLive() ? briefing_.SelectedCar() : nullptr);
            if (preview && preview->recordKey != previewRecord_) {
                const auto previewStarted=std::chrono::steady_clock::now();
                if (!background_.SelectCar(*preview,error) || !garage_.Initialize(window_,background_,resources_.textures,error,preview)) return Fail(error);
                previewRecord_=preview->recordKey;
                if(myCarsActive_)LogInfo("Frontend MyCars preview record %08x: %.3f ms",previewRecord_,
                    std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-previewStarted).count());
                previous=std::chrono::steady_clock::now();
            }
            if(carSelectActive_ && preview)carSelect_.PreviewReady();
            DrainOwnerMessages();
            if (storage_.Active() && !storage_.RequestedPackage().empty() &&
                NativePackageRegistry::NameHash(storage_.RequestedPackage()) != package_->Hash())
                if (!Activate(storage_.RequestedPackage(), error, true)) return Fail(error);
            std::string profileReturnPackage;
            bool startCreatedCareer=false;
            auto transition = boot_ ? startup_.TakeTransition() : settingsActive_ ? settingsScreen_.TakeTransition() : menu_.TakeTransition();
            if(rapSheetActive_)transition=rapSheet_.TakeTransition();
            if (myCarsActive_) {
                transition=myCars_.TakeTransition();
                if(transition.package=="CustomizeMain.fng" && myCars_.Highlighted()){customizeModel_=myCars_.Highlighted()->modelIndex;customizeRecordKey_=myCars_.Highlighted()->recordKey;}
                if(myCars_.TakeDeleteRequest() && myCars_.Highlighted()) {
                    deleteCustomKey_=myCars_.Highlighted()->recordKey;
                    if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x4f68196eu,error))return Fail(error);
                }
                if(transition.package=="Showcase.fng")showcaseCaller_="MyCarsManager.fng";
                if(transition.package=="MainMenu.fng" && customCarsChanged_ && !profile_.sourcePath.empty()) {
                    transition={};saveCustomCars_=true;
                    if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x83f4bb3eu,error,profile_.name))return Fail(error);
                }
            }
            if(paintActive_||paintCartActive_){const auto next=paint_.TakeTransition();if(!next.package.empty()){
                if(next.package=="Showcase.fng")showcaseCaller_=package_->Name();
                garageReturn_=next.package;
            }}
            if(partsActive_){const auto next=parts_.TakeTransition();if(!next.package.empty()){
                if(next.package=="CustomHUDColor.fng")gaugeColourCar_=parts_.PendingCar();
                if(next.package=="ShoppingCart.fng") {
                    if(paint_.HasPendingPaint()){paint_.CartCaller(package_->Name());garageReturn_=next.package;}
                } else if(next.package=="Paint.fng") {
                    paint_.BeginVinyl(parts_.PendingCar(),parts_.Category());garageReturn_=next.package;
                } else {if(next.package=="Showcase.fng")showcaseCaller_=package_->Name();garageReturn_=next.package;}
            }}
            if(gaugeColoursActive_){const auto next=gaugeColours_.TakeTransition();if(!next.package.empty()) {
                if(next.package=="ShoppingCart.fng") {
                    if(paint_.HasPendingPaint()){paint_.CartCaller(package_->Name());garageReturn_=next.package;}
                } else garageReturn_=next.package;
            }}
            if(numbersActive_){const auto next=numbers_.TakeTransition();if(!next.package.empty()){
                if(next.package=="ShoppingCart.fng") {
                    if(paint_.HasPendingPaint()){paint_.CartCaller(package_->Name());garageReturn_=next.package;}
                } else {if(next.package=="Showcase.fng")showcaseCaller_=package_->Name();garageReturn_=next.package;}
            }}
            if(decalsActive_){const auto next=decals_.TakeTransition();if(!next.package.empty()){
                if(next.package=="ShoppingCart.fng") {
                    if(paint_.HasPendingPaint()){paint_.CartCaller(package_->Name());garageReturn_=next.package;}
                } else if(next.package=="Showcase.fng") {
                    showcaseCaller_=package_->Name();garageReturn_=next.package;
                } else {customizeCategory_=decals_.ReturnCategory();garageReturn_="CustomizeGenericTop.fng";}
            }}
            if(!garageReturn_.empty()) {transition.package=garageReturn_;garageReturn_={};}
            if (challengeActive_) transition=challenge_.TakeTransition();
            if (profileManager_) {
                const auto action = profileMenu_.TakeCompletedAction();
                if (action.message == 0x911ab364u) {profileSelected_=0;transition.package = "MainMenu.fng";}
                if (action.message == 0x0c407210u) {
                    profileSelected_=profileMenu_.SelectedIndex();
                    const auto operation=profileMenu_.Options()[profileSelected_].selectionBits;
                    const bool create=operation==1;
                    if(operation==2) {
                        careerPending_=NativeCareerEntry::SaveProfile;
                        if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x83f4bb3eu,error,profile_.name))return Fail(error);
                    } else {
                        if(create)storage_.BeginCreate();
                        if(operation==3)storage_.BeginDelete();
                        storage_.RequestProfileReturn("MC_ProfileManager.fng",create?0x61u:operation==3?0x31u:0x411u,0,true);
                        if (!ReadNativeStartupSettings(executableDirectory_, settings_, error) ||
                            !Activate(create?"MC_Main.fng":"MC_List.fng", error, true)) return Fail(error);
                        continue;
                    }
                }
            }
            if(auto returned=storage_.TakeProfileReturn()) {
                profileReturnPackage=std::move(returned->package);
                selectionFlags_=returned->selectionFlags;
                transition={profileReturnPackage};
                if(creatingCareer_) {creatingCareer_=false;startCreatedCareer=returned->accepted;}
                LogInfo("Frontend profile return: package=%s request=%08x mode=%08x",
                    profileReturnPackage.c_str(),returned->requestFlags,selectionFlags_);
            }
            if (returnToMain_) {
                returnToMain_ = false;
                transition.package = "MainMenu.fng";
            }
            bool safehouseExit=false;
            auto careerEntry = startCreatedCareer?NativeCareerEntry::Race:NativeCareerEntry::None;
            if (careerPagesActive_ || quickEntry_ || trackActive_ || briefingActive_ || carSelectActive_ || optionsActive_) {
                const auto next = careerPagesActive_ ? careerPages_.TakeTransition() : carSelectActive_ ? carSelect_.TakeTransition() : optionsActive_ ? options_.TakeTransition() : trackActive_ ? track_.TakeTransition() : briefingActive_ ? briefing_.TakeTransition() : quickRace_.TakeTransition();
                careerEntry = next.careerEntry;
                if(carSelectActive_ && NativeQuickRaceScreen::SafeHouseMode(selectionFlags_) &&
                   next.package=="MainMenu_Sub.fng") {
                    const auto* chosen=carSelect_.SelectedCar();
                    if(careerEntry==NativeCareerEntry::SelectGarageCar && chosen) {
                        std::memcpy(profile_.bytes.data()+0x4010,&chosen->recordKey,4);
                        if(!NativeProfileImage::Sign(profile_.bytes))return Fail("cannot sign selected career car");
                        careerEntry=NativeCareerEntry::None;
                    }
                    const auto* saved=cars_.FindRecord(Word(profile_.bytes.data()+0x4010));
                    if(!saved)return Fail("selected career car is missing");
                    launch_.ride=*saved;launch_.playerCarKey=saved->physicsKey;
                    if(previewRecord_!=saved->recordKey) {
                        if(!background_.SelectCar(*saved,error) ||
                           !garage_.Initialize(window_,background_,resources_.textures,error,saved))return Fail(error);
                        previewRecord_=saved->recordKey;
                    }
                }
                const bool resumeCareer=quickEntry_ && NativeQuickRaceScreen::CareerMode(selectionFlags_) &&
                    !NativeQuickRaceScreen::SafeHouseMode(selectionFlags_) && next.package=="MainMenu_Sub.fng" &&
                    NativeQuickRaceScreen::SafeHouseMode(next.selectionFlags);
                bool resumeEpic=false;
                if(resumeCareer&&!race::native::NativeFinalPursuitPending(profile_.bytes,resumeEpic,error))return Fail(error);
                if(resumeCareer&&resumeEpic){
                    const auto root=std::filesystem::current_path();
                    if(!cars_.Load(root,profile_.bytes,error)||(catalog_.Events().empty()&&!catalog_.Load(root,error)))return Fail(error);
                    const auto activities=catalog_.Events();
                    const auto epic=std::find_if(activities.begin(),activities.end(),[](const auto& e){return e.eventId=="1.8.1";});
                    race::native::NativeRaceLaunch resumed;std::vector<std::uint8_t> setup;
                    if(epic==activities.end()||
                       !race::native::PrepareNativeRivalRaceLaunch(root,profile_.bytes,cars_,catalog_,epic->eventHash,resumed,error)||
                       !race::native::PrepareNativeFinalPursuitLaunch(root,profile_.bytes,resumed,setup,error)||
                       !cars_.Load(root,setup,error))return Fail(error.empty()?"saved epic activity is unavailable":error);
                    profile_.bytes=std::move(setup);launch_=std::move(resumed);rivalRun_=true;rivalRewards_.clear();
                    if(!StartDriving(error))return loadingQuitRequested_?0:Fail(error);
                    previous=std::chrono::steady_clock::now();elapsedRemainder={};
                    continue;
                }
                // ResumeCareer57F570 retains the independent bin16 DDay flow.
                const bool resumeIntro=resumeCareer&&race::native::NativeCareerIntroPending(profile_.bytes);
                if(resumeIntro) {
                    bool claimed=false;
                    if(!race::native::NativeCareerIntroRaceClaimed(profile_.bytes,claimed,error))return Fail(error);
                    if(claimed) {
                        if(!cars_.Load(std::filesystem::current_path(),profile_.bytes,error))return Fail(error);
                        const auto selected=Word(profile_.bytes.data()+0x4010);
                        const auto owned=std::any_of(cars_.Cars().begin(),cars_.Cars().end(),
                            [selected](const auto& car){return car.recordKey==selected && (car.flags&2u) && !(car.flags&0x40u);});
                        if(owned)careerEntry=NativeCareerEntry::FreeRoam;
                        else {
                            selectionFlags_=0x8001u;
                            if(!Activate("Car_Select.fng",error))return Fail(error);
                            continue;
                        }
                    } else careerEntry=NativeCareerEntry::Race;
                }
                if (next.raceType >= 0) raceFilter_.type = next.raceType;
                if (!resumeIntro && !next.package.empty()) {
                    if(carSelectActive_ && next.package=="Showcase.fng")showcaseCaller_="Car_Select.fng";
                    if(carSelectActive_ && (selectionFlags_&0x20u) && next.package=="CustomizeMain.fng") {
                        if(const auto* car=carSelect_.SelectedCar()) {
                            unsigned created=0;
                            std::vector<std::uint8_t> updated;
                            if(!race::native::ApplyNativeCustomCar(GarageProfile(),*car,created,updated,error))return Fail(error);
                            customizeModel_=car->modelIndex;customizeRecordKey_=created;myCars_.Remember(created);GarageProfile()=std::move(updated);customCarsChanged_=true;
                        }
                    }
                    const bool changeCareerGarage=quickEntry_ &&
                        NativeQuickRaceScreen::CareerMode(selectionFlags_) &&
                        (next.package=="MainMenu_Sub.fng" || next.package=="MainMenu.fng") &&
                        NativeQuickRaceScreen::SafeHouseMode(selectionFlags_)!=
                            NativeQuickRaceScreen::SafeHouseMode(next.selectionFlags);
                    if(changeCareerGarage) {
                        if(!BeginGarageTransition(next.package,next.selectionFlags,error))return Fail(error);
                    } else {
                        selectionFlags_ = next.selectionFlags;
                        transition.package = next.package;
                    }
                }
            } else if (mainMenu_ && !transition.package.empty()) {
                selectionFlags_ = menu_.SelectionBits();
            }
            const auto briefLaunch = briefingActive_ ? briefing_.TakeLaunch() : std::nullopt;
            if(careerEntry==NativeCareerEntry::AdvanceRivalRank) {
                race::native::NativeRivalChallenge challenge;
                std::vector<std::uint8_t> updated;
                const auto root=std::filesystem::current_path();
                const unsigned defeated=careerPages_.Rival();
                if(!race::native::ReadNativeRivalChallenge(root,profile_.bytes,catalog_,defeated,challenge,error) ||
                   !challenge.completed || rivalRewards_.size()!=6 ||
                   !race::native::ApplyNativeEnterCareerBin(root,profile_.bytes,defeated-1,updated,error))
                    return Fail(error.empty()?"rank advance requires the completed rival series and its markers":error);
                profile_.bytes=std::move(updated);
                if(!Activate("SafeHouseMarkers.fng",error))return Fail(error);
                continue;
            }
            if(careerEntry==NativeCareerEntry::PickRivalReward) {
                const auto index=careerPages_.SelectedReward();
                if(index>=rivalRewards_.size())return Fail("rival reward card index is invalid");
                auto& pick=rivalRewards_[index];
                std::vector<std::uint8_t> updated;
                if(!race::native::ApplyNativeRivalReward(std::filesystem::current_path(),profile_.bytes,pick,updated,error))return Fail(error);
                profile_.bytes=std::move(updated);pick.selected=true;
                careerPages_.Update(0);
                continue;
            }
            if(careerEntry==NativeCareerEntry::FinishRivalRewards) {
                if(std::count_if(rivalRewards_.begin(),rivalRewards_.end(),[](const auto& pick){return pick.selected;})!=2)
                    return Fail("rival marker flow requires exactly two chosen cards");
                // RivalCareerFlow5302C0 shows RegionUnlock before the save stage.
                const unsigned defeatedRank=unsigned(profile_.bytes[0x4014])+1;
                if(!careerPages_.RegionUnlock() && (defeatedRank==13 || defeatedRank==9)){
                    if(!Activate("SafeHouseRegionUnlock.fng",error))return Fail(error);
                    continue;
                }
                auto updated=profile_.bytes;
                if(!SaveCareer(updated,error)||!cars_.Load(std::filesystem::current_path(),profile_.bytes,error))return Fail(error);
                rivalRewards_.clear();
                if(!Activate("SafeHouseRivalBio.fng",error))return Fail(error);
                continue;
            }
            if(careerEntry==NativeCareerEntry::PlayFirstRivalMovie) {
                char name[64];
                std::snprintf(name,sizeof name,"blacklist_%02u",careerPages_.Rival());
                if(!OpenCareerMovie(name,"FEAnyMovie.fng",error))return Fail(error);
                continue;
            }
            if(careerEntry==NativeCareerEntry::ConfirmFirstCar || careerEntry==NativeCareerEntry::NotEnoughCash) {
                const bool purchase=careerEntry==NativeCareerEntry::ConfirmFirstCar;
                careerPending_=purchase?NativeCareerEntry::BuyFirstCar:NativeCareerEntry::None;
                if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,
                        purchase?0x74317cbcu:0x40fa955du,error))return Fail(error);
                careerEntry=NativeCareerEntry::None;
            }
            if (careerEntry == NativeCareerEntry::ConfirmFreeRoam || careerEntry == NativeCareerEntry::ConfirmRace || careerEntry==NativeCareerEntry::ConfirmMilestone || careerEntry==NativeCareerEntry::ConfirmBounty) {
                // CResumeFreeRoam::Notify 51FF10: the authored prompt,
                // Yes/No rows and default No precede any driving teardown.
                careerPending_=careerEntry==NativeCareerEntry::ConfirmBounty?NativeCareerEntry::Bounty:
                    careerEntry==NativeCareerEntry::ConfirmMilestone?NativeCareerEntry::Milestone:
                    careerEntry==NativeCareerEntry::ConfirmRace?NativeCareerEntry::Race:NativeCareerEntry::FreeRoam;
                if (!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,
                        careerPending_==NativeCareerEntry::Bounty?0xcd195d0bu:careerPending_==NativeCareerEntry::Milestone?careerPages_.MilestonePrompt():careerPending_==NativeCareerEntry::Race?0x77cf03c5u:0xeb694c0cu,error)) return Fail(error);
                careerEntry = NativeCareerEntry::None;
            }
            if(careerEntry==NativeCareerEntry::ReleaseImpoundedCar) {
                const auto* car=carSelect_.SelectedCar();
                if(!car || !car->impoundState)return Fail("impound dialog requires an impounded career car");
                const bool pay=car->impoundState==4 &&
                    std::bit_cast<std::int32_t>(cars_.Cash())>=std::int64_t(car->ImpoundReleaseQuote());
                impoundRecord_=car->recordKey;
                if(!careerDialog_.OpenImpound(resources_.packages,resources_.text,pay,cars_.ReleaseMarkers()!=0,
                                             car->ImpoundReleaseQuote(),error))return Fail(error);
                careerEntry=NativeCareerEntry::None;
            }
            if(const auto action=careerDialog_.TakeAction()) {
                if(impoundRecord_ && (*action==0xa0fc39f9u || *action==0xe845bc1cu)) {
                    const auto* car=cars_.FindRecord(*impoundRecord_);
                    std::vector<std::uint8_t> updated;
                    if(!car || !ReleaseNativeImpoundedCar(profile_.bytes,*car,*action==0xe845bc1cu,updated,error))return Fail(error);
                    profile_.bytes=std::move(updated);
                    if(!cars_.Load(std::filesystem::current_path(),profile_.bytes,error))return Fail(error);
                    carSelect_.ReloadCatalog(cars_,*impoundRecord_);
                }
                impoundRecord_.reset();
            }
            if (const auto answer=careerDialog_.TakeAnswer()) {
                if(videoOptionsPrompt_){
                    videoOptionsPrompt_=false;settingsScreen_.ResolveVideoConfirmation(*answer);
                }else if(resetRaceOptions_){
                    resetRaceOptions_=false;
                    if(*answer)options_.HandleMessage({0xd05fc3a3u});
                } else if(controlPrompt_){
                    if(auto* controls=settingsScreen_.Controls()){
                        if(controlPrompt_==0x8aef5ae8u && *answer)controls->RestoreDefaults();
                        if(controlPrompt_==0xf98fa043u)controls->ConfirmDeviceSwitch(*answer);
                        if(!settingsScreen_.WriteProfile(profile_.bytes,error))return Fail(error);
                    }
                    controlPrompt_=0;
                } else if(discardPlaylist_) {
                    discardPlaylist_=false;
                    if(*answer)settingsScreen_.ConfirmDiscard();
                } else if(maxPerformanceRequested_) {
                    maxPerformanceRequested_=false;
                    if(*answer) {
                        const auto* car=cars_.FindRecord(customizeRecordKey_);
                        if(!car){error="max performance requires the selected custom car";return Fail(error);}
                        paint_.SetProfile(GarageProfile());
                        if(!paint_.StageMaximumPerformance(std::filesystem::current_path(),*car,error))return Fail(error);
                    }
                } else if(applyPaint_) {
                    applyPaint_=false;
                    if(*answer&&paint_.HasPendingPaint()) {
                        const auto car=paint_.PendingCar();
                        auto updated=GarageProfile();
                        if(car.parts[76]!=paint_.Original().parts[76] &&
                           !race::native::ApplyNativeCustomPaint(GarageProfile(),car.recordKey,car.parts[76],updated,error))return Fail(error);
                        if(paint_.HasPartChanges()) {
                            std::vector<std::uint8_t> fitted;
                            if(!race::native::ApplyNativeCustomParts(std::filesystem::current_path(),updated,
                                car.recordKey,car.parts,fitted,error))return Fail(error);
                            updated=std::move(fitted);
                        }
                        if(paint_.HasPerformanceChanges()) {
                            std::vector<std::uint8_t> tuned;
                            if(!race::native::ApplyNativeCustomPerformance(std::filesystem::current_path(),updated,
                                car.recordKey,car.upgrades,tuned,error))return Fail(error);
                            updated=std::move(tuned);
                        }
                        GarageProfile()=std::move(updated);customCarsChanged_=true;paint_.PaintApplied();
                        transition.package="CustomizeMain.fng";
                    }
                } else if(deleteCustomKey_) {
                    if(*answer) {
                        std::vector<std::uint8_t> updated;
                        if(!race::native::DeleteNativeCustomCar(GarageProfile(),*deleteCustomKey_,updated,error))return Fail(error);
                        GarageProfile()=std::move(updated);customCarsChanged_=true;
                        if(!Activate("MyCarsManager.fng",error))return Fail(error);
                    }
                    deleteCustomKey_.reset();
                } else if(saveCustomCars_) {
                    if(*answer) {auto updated=profile_.bytes;if(!SaveCareer(updated,error))return Fail(error);}
                    saveCustomCars_=false;customCarsChanged_=false;transition.package="MainMenu.fng";
                } else if (*answer) {
                    careerEntry=careerPending_;
                    safehouseExit=careerEntry==NativeCareerEntry::FreeRoam;
                }
                else if(careerPending_==NativeCareerEntry::SaveProfile && profileManager_)
                    if(!Activate("MC_ProfileManager.fng",error))return Fail(error);
                careerPending_=NativeCareerEntry::None;
            }
            if(careerEntry==NativeCareerEntry::SaveProfile) {
                auto updated=profile_.bytes;
                if(!settingsScreen_.WriteProfile(updated,error) || !SaveCareer(updated,error))return Fail(error);
                careerEntry=NativeCareerEntry::None;
                if(profileManager_ && !Activate("MC_ProfileManager.fng",error))return Fail(error);
            }
            if(careerEntry==NativeCareerEntry::ConfirmSaveProfile) {
                careerPending_=NativeCareerEntry::SaveProfile;
                if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x83f4bb3eu,error,profile_.name))return Fail(error);
                careerEntry=NativeCareerEntry::None;
            }
            if(careerEntry==NativeCareerEntry::ConfirmSellCar) {
                const auto* car=carSelect_.SelectedCar();
                if(!car)return Fail("cannot sell an unselected car");
                const auto available=std::count_if(cars_.Cars().begin(),cars_.Cars().end(),[](const auto& entry){
                    return (entry.flags&2u) && entry.hasCareerHeat && entry.impoundState==0;
                });
                const unsigned prompt=car->impoundState?0x80e4f27cu:available<=1?0x9a772bd6u:0xb4a40135u;
                if(prompt==0xb4a40135u)careerPending_=NativeCareerEntry::SellCar;
                if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,prompt,error,
                        FormatNativeCareerAmount(car->price>>1)))return Fail(error);
                careerEntry=NativeCareerEntry::None;
            }
            if(careerEntry==NativeCareerEntry::SellCar) {
                const auto* car=carSelect_.SelectedCar();
                if(!car || !race::native::SellNativeCareerCar(profile_.bytes,*car,error) ||
                   !Activate("Car_Select.fng",error))return Fail(error);
                careerEntry=NativeCareerEntry::None;
            }
            if(careerEntry==NativeCareerEntry::ConfirmNewCareer) {
                careerPending_=NativeCareerEntry::NewCareer;
                if(!careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0xbadd522cu,error))return Fail(error);
                careerEntry=NativeCareerEntry::None;
            }
            if(careerEntry==NativeCareerEntry::NewCareer || careerEntry==NativeCareerEntry::LoadProfile) {
                creatingCareer_=careerEntry==NativeCareerEntry::NewCareer;
                if(creatingCareer_)storage_.BeginCreate();
                storage_.RequestProfileReturn("MainMenu_Sub.fng",creatingCareer_?0x80063u:0x413u,0x100u,true);
                if(!ReadNativeStartupSettings(executableDirectory_,settings_,error) ||
                   !Activate(creatingCareer_?"MC_Main.fng":"MC_List.fng",error,true))return Fail(error);
                continue;
            }
            const bool watchTutorial=careerEntry==NativeCareerEntry::BountyTutorial || careerEntry==NativeCareerEntry::PursuitTutorial;
            const bool startPlacement=careerEntry==NativeCareerEntry::Bounty || careerEntry==NativeCareerEntry::Milestone;
            const bool bounty=careerEntry==NativeCareerEntry::Bounty || careerEntry==NativeCareerEntry::BountyTutorial;
            const unsigned char tutorialBit=bounty?4u:2u;
            if(watchTutorial || (startPlacement && !(profile_.bytes[0x401c]&tutorialBit))){
                if(!OpenTutorialMovie(bounty?"bounty_tutorial":"pursuit_tutorial",tutorialBit,error))return Fail(error);
                // ShowTrackMap records the first automatic viewing before it
                // carries the selected spawn into the world (5EBC80).
                startAfterTutorial_=startPlacement?careerEntry:NativeCareerEntry::None;
                if(!(profile_.bytes[0x401c]&tutorialBit)){
                    auto updated=profile_.bytes;
                    updated[0x401c]|=tutorialBit;
                    if(!NativeProfileImage::Sign(updated)||!SaveCareer(updated,error))return Fail(error);
                }
                continue;
            }
            if (careerEntry != NativeCareerEntry::None) {

                const auto root = std::filesystem::current_path();
                const bool firstPurchase=careerEntry==NativeCareerEntry::BuyFirstCar;
                if(careerEntry==NativeCareerEntry::StartRivalChallenge) {
                    std::vector<std::uint8_t> updated;race::native::NativeQuickRaceEvent first;
                    if(!race::native::PrepareNativeRivalChallenge(root,profile_.bytes,catalog_,careerPages_.Rival(),updated,first,error) ||
                       !SaveCareer(updated,error))return Fail(error);
                    launch_.event=first;rivalRun_=true;rivalRewards_.clear();
                }
                if(firstPurchase) {

                    const auto* car=carSelect_.SelectedCar();
                    if(!car)return Fail("first car selection lost its stock record");
                    std::vector<std::uint8_t> updated;
                    if(!race::native::ApplyNativeFirstCarPurchase(profile_.bytes,*car,updated,error) ||
                       !SaveCareer(updated,error))return Fail(error);
                }
                // CareerMain531EA0 (Yes after CResumeFreeRoam51FF10)
                // selects NextDDay600C30 whenever16.2.1 lacks score2,
                // independently of the saved Blacklist bin.
                bool resumeDDay=false;
                if(safehouseExit){
                    bool claimed=false;
                    if(!race::native::NativeCareerIntroRaceClaimed(profile_.bytes,claimed,error))return Fail(error);
                    resumeDDay=!claimed;
                }
                const auto mode = firstPurchase || careerEntry == NativeCareerEntry::Bounty || (careerEntry == NativeCareerEntry::FreeRoam && !resumeDDay)
                    ? race::native::NativeDriveMode::FreeRoam : race::native::NativeDriveMode::CareerRace;
                if (!cars_.Load(root, profile_.bytes, error) ||
                    (catalog_.Events().empty() && !catalog_.Load(root, error)) ||
                    !(careerEntry==NativeCareerEntry::Milestone ?
                        race::native::PrepareNativeCareerMilestoneLaunch(root,profile_.bytes,cars_,catalog_,careerPages_.SelectedMilestone(),launch_,error) :
                        careerEntry==NativeCareerEntry::StartRivalChallenge ?
                        race::native::PrepareNativeRivalRaceLaunch(root,profile_.bytes,cars_,catalog_,launch_.event.eventHash,launch_,error) :
                        mode==race::native::NativeDriveMode::CareerRace && (resumeDDay||race::native::NativeCareerIntroPending(profile_.bytes)) ?
                        race::native::PrepareNativeCareerIntroLaunch(root,profile_.bytes,cars_,launch_,error,resumeDDay) :
                        race::native::PrepareCareerLaunch(root, profile_.bytes, cars_, catalog_, mode, launch_, error,
                        mode==race::native::NativeDriveMode::CareerRace?launch_.event.eventHash:0,safehouseExit)) || (careerEntry==NativeCareerEntry::Bounty && !careerPages_.ApplyBountySpawn(launch_,error))) {
                    LogError("Career entry unavailable: %s", error.c_str());
                    selectionFlags_=1u;
                    if (!Activate("MainMenu_Sub.fng", error)) return Fail(error);
                    continue;
                }
                if(launch_.event.group==16 && race::native::NativeCareerIntroPending(profile_.bytes) &&
                   !(profile_.bytes[0x401b]&1u)) {
                    std::vector<std::uint8_t> updated;
                    if(!race::native::PrepareNativeCareerIntroProfile(root,profile_.bytes,cars_,profile_.name,updated,error) ||
                       !SaveCareer(updated,error))return Fail(error);
                }
            }
            if (careerEntry != NativeCareerEntry::None || briefLaunch ||
                (carSelectActive_ && transition.package == "PressStart.fng")) {
                if (briefLaunch) launch_ = *briefLaunch;
                if (careerEntry == NativeCareerEntry::None) {
                    launch_.mode = race::native::NativeDriveMode::QuickRace;
                    launch_.spawn.reset();
                    launch_.adaptiveDifficulty = 0;
                }
                if(!StartDriving(error))return loadingQuitRequested_?0:Fail(error);
                if(safehouseExit && launch_.mode==race::native::NativeDriveMode::FreeRoam &&
                   !raceSession_->DismissWorldFade(error))return Fail(error);
                previous = std::chrono::steady_clock::now();
                elapsedRemainder = {};
                continue;
            }
            if (!transition.package.empty()) {
                if (transition.profileRequired) {
                    storage_.RequestProfileReturn(transition.package,transition.flags,selectionFlags_);
                    if(!ReadNativeStartupSettings(executableDirectory_,settings_,error)||
                       !Activate("MC_Main.fng",error,true))return Fail(error);
                } else if (!Activate(transition.package, error)) return Fail(error);
            }
            for (const auto& request : events_.TakePackageRequests()) {
                // Screen owners supply their typed transition. Retain the
                // resource's requests as evidence rather than dropping them.
                LogInfo("FNG package request %x: %s", request.kind, request.package.c_str());
            }
            if(garageFade_)garageFade_->Advance(FrontendEvents::TimelineStep(frontendSeconds));
            if (!window_.ApplyPendingVideoSettings()) return Fail("cannot apply frontend video settings");
            if (ShowGarageBackground() &&
                (!xboxTreatment_.Prepare(window_,std::filesystem::current_path(),resources_.textures,error)||
                 !garage_.PrepareProfileResources(window_,error))) return Fail(error);
            if (!window_.Begin()) return Fail("cannot begin frontend frame");
            bool rendered = true;
            if (ShowGarageBackground()) {
                rendered = garage_.Render(window_, background_, frontendSeconds, error, !myCarsActive_ || myCars_.Highlighted(),package_->Name()=="Showcase.fng");
                if(rendered)rendered=treatment_.RenderMotion(window_,std::filesystem::current_path(),garage_.TreatmentCameraFrame(),true,
                    platform::ReadNativeDepthOfFieldDetail(),error);
                if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360) {
                    const render::NativeXboxMotionView motion{garage_.TreatmentCameraFrame(),true,9,false};
                    rendered = rendered && xboxTreatment_.Render(window_,true,error,motion);
                } else rendered = rendered && treatment_.Render(window_, std::filesystem::current_path(), resources_.textures, true, error);
                rendered = rendered && backgroundFrame_.Render(window_, *background_.Overlay(), resources_.textures, resources_.text);
            }
            if (boot_ && startup_.IsMovie()) {
                rendered = rendered && frame_.Render(window_, *package_, resources_.textures,
                                                     resources_.text, &movie_, captions_.Active());
            } else rendered = rendered && frame_.Render(window_, *package_, resources_.textures, resources_.text);
            if (auto* trax = globals_.TraxPackage())
                rendered = rendered && traxFrame_.Render(window_, *trax, resources_.textures, resources_.text);
            if(auto* tips=careerPages_.TipsPackage())
                rendered=rendered&&tipsFrame_.Render(window_,*tips,resources_.textures,resources_.text);
            if (quit_.Active())
                rendered = rendered && quitFrame_.Render(window_, quit_.Package(), resources_.textures, resources_.text);
            if (careerDialog_.Active())
                rendered = rendered && quitFrame_.Render(window_, careerDialog_.Package(), resources_.textures, resources_.text);
            if(challengeActive_)if(auto* dialog=challenge_.DialogPackage())
                rendered=rendered&&quitFrame_.Render(window_,*dialog,resources_.textures,resources_.text);
            constexpr unsigned pointerKey=0x6b6a294fu; // DrawPointer_56FDB0
            const auto* pointer=resources_.textures.Find(pointerKey);
            if (pointer && !(boot_ && startup_.IsMovie()))
                rendered=rendered && window_.DrawMenuPointer(resources_.textures.Image(pointerKey),pointer->width,pointer->height);
            // This uncontrolled layer also covers the chrome and pointer.
            if(garageFade_)
                rendered=rendered&&garageFadeFrame_.Render(window_,*garageFade_,resources_.textures,resources_.text);
            const bool pillarbox = boot_ && (startup_.IsMovie() || package_->Name()=="WS_MW_LS_Splash.fng");
            const bool presented = window_.End(pillarbox);
            if (!rendered || !presented) return Fail(error.empty() ? "cannot present frontend frame" : error);
            if(garageFade_) {
                auto* surface=garageFade_->FindHash(0x027ff2dcu);
                if(!garageDestination_.empty() && surface->WordAt(12)==255u) {
                    // Present the fully black outgoing frame before replacing
                    // the platform/car. Resource loading must not consume the
                    // incoming screen's camera or fade clock.
                    const auto destination=std::exchange(garageDestination_,{});
                    selectionFlags_=garageDestinationFlags_;
                    if(!Activate(destination,error))return Fail(error);
                    surface->SelectScript(0x014035fbu);
                    previous=std::chrono::steady_clock::now();elapsedRemainder={};
                } else if(garageDestination_.empty() && surface->WordAt(12)==0u)garageFade_.reset();
            }
        }
    }

private:
    bool BeginGarageTransition(std::string_view destination,unsigned flags,std::string& error) {
        // ResumeCareer 57F570 requests type 2; ReturnToGarage restores type 1.
        // PlatformReload 7B40E0 posts FadeScreenOn(kind=0). The black
        // surface is immediate; only its release animates over 300 ticks.
        const auto* source=resources_.packages.Materialize("FadeScreen.fng",error);
        if(!source)return false;
        garageFade_=*source;
        auto* surface=garageFade_->FindHash(0x027ff2dcu);
        if(!surface || !surface->SelectScript(0x014035fbu) || !surface->SelectScript(0x5079c8f8u)) {
            error="missing garage fade script in FadeScreen.fng";return false;
        }
        // Loading artwork is a separate root; only the authored blackout
        // surface belongs to this transition between two live FE garages.
        for(const auto root:garageFade_->Roots()) {
            auto& object=garageFade_->Objects()[root];
            if(object.guid!=surface->guid)garageFade_->SetTreeVisible(object.hash,false);
        }
        garageDestination_=destination;
        garageDestinationFlags_=flags;
        return true;
    }
    bool ShowGarageBackground() const {
        // The boot-time memory-card screens run before the FE garage is shown.
        // SplashScreen::Notify 5A32A0 steps directly to the boot MC owner.
        // Before its scan binds NativeStorageFlow, Active() is still false;
        // that initialization interval belongs to the same black boot scene.
        if (boot_ && (startup_.StoragePending() || storage_.Active())) return false;
        if (!boot_ && storage_.Active()) return true;
        return paintActive_ || paintCartActive_ || partsActive_ || gaugeColoursActive_ || numbersActive_ || decalsActive_ || background_.VisibleFor(package_->Name());
    }
    static int Fail(const std::string& error) { LogError("Native frontend: %s", error.c_str()); return 1; }
    void Notify(MainMenuEvent event) {
        if ((!mainMenu_ || menu_.AllowsSound(event.message)) &&
            (!quickEntry_ || quickRace_.AllowsSound(event.message)) &&
            (!profileManager_ || profileMenu_.AllowsSound(event.message)) &&
            (!customizeActive_ || customizeMenu_.AllowsSound(event.message)) &&
            (!careerPagesActive_ || careerPages_.AllowsSound(event.message)) &&
            (!settingsActive_ || settingsScreen_.AllowsSound(event.message))) frontendSounds_.Message(event.message);
        background_.Notify(event.message);
        if (mainMenu_ && !storage_.Active() && event.message == 0x62799a4cu) {
            if (!quit_.Active()) quit_.Open(resources_.packages, resources_.text, quitError_);
            return;
        }
        if (storage_.Active()) storage_.HandleMessage(event);
        if (boot_) {
            const bool current = package_->Hash() == NativePackageRegistry::NameHash(startup_.CurrentPackage());
            if (event.message != kInitialize || current) startup_.HandleMessage(event);
            if (event.message == kInitialize && current && startup_.StoragePending()) scanRequested_ = true;
        }
        else if (mainMenu_) menu_.HandleMessage(event);
        else if(customizeActive_)customizeMenu_.HandleMessage(event);
        else if(paintActive_||paintCartActive_)paint_.HandleMessage(event);
        else if(partsActive_)parts_.HandleMessage(event);
        else if(gaugeColoursActive_)gaugeColours_.HandleMessage(event);
        else if(numbersActive_)numbers_.HandleMessage(event);
        else if(decalsActive_)decals_.HandleMessage(event);
        else if (myCarsActive_) myCars_.HandleMessage(event);
        else if (challengeActive_) challenge_.HandleMessage(event);
        else if (profileManager_) profileMenu_.HandleMessage(event);
        else if (settingsActive_) {
            settingsScreen_.HandleMessage(event);
            if(settingsScreen_.TakeVideoConfirmationRequest()){
                videoOptionsPrompt_=true;
                if(!careerDialog_.OpenTimedVideo(resources_.packages,resources_.text,false,quitError_))return;
            }
            if(auto track=settingsScreen_.TakePreview();track && !music_.Preview(*track,quitError_))return;
            if(auto* controls=settingsScreen_.Controls()){
                if(controls->TakeDefaultsPrompt())controlPrompt_=0x8aef5ae8u;
                else if(controls->TakeDeviceSwitchPrompt())controlPrompt_=0xf98fa043u;
                if(controlPrompt_ && !careerDialog_.Active() &&
                   !careerDialog_.OpenConfirmation(resources_.packages,resources_.text,controlPrompt_,quitError_))return;
            }
            if(settingsScreen_.DiscardPromptRequested()){
                discardPlaylist_=careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0xe9cb802fu,quitError_);
            }
            if (!settingsScreen_.WriteProfile(profile_.bytes, quitError_)) return;
        }
        else if (quickEntry_) quickRace_.HandleMessage(event);
        else if (careerPagesActive_) careerPages_.HandleMessage(event);
        else if (rapSheetActive_) rapSheet_.HandleMessage(event);
        else if (trackActive_) track_.HandleMessage(event);
        else if (briefingActive_) briefing_.HandleMessage(event);
        else if (optionsActive_) {
            if(event.message==0xc519bfc4u && !careerDialog_.Active())
                resetRaceOptions_=careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x8aef5ae8u,quitError_);
            else options_.HandleMessage(event);
        }
        else if (carSelectActive_) carSelect_.HandleMessage(event);
    }
    std::uint32_t RacePointerControl(std::uint32_t hit) const {
        constexpr unsigned footer[]{0xc0a32823u,0x73dcb662u,0xd6463100u};
        if(optionsActive_ && !options_.ButtonGuid(hit) && !NativeButtonGuid(*package_,hit,footer))return 0;
        for(auto* object=package_->FindGuid(hit);object;) {
            for(const auto& record:object->messages)
                if(record.tag==0x694du && record.bytes.size()>=4 && Word(record.bytes.data())==0x7eabca56u)
                    return object->guid;
            object=object->parent<package_->Objects().size()?&package_->Objects()[object->parent]:nullptr;
        }
        return 0;
    }
    std::uint32_t PointerHit(int x, int y) {
        if(challengeActive_&&challenge_.DialogActive()) {
            constexpr unsigned buttons[]{0xb8a7c6ccu,0xb8a7c6cdu};
            return quitFrame_.HitTest(x,y,[&](auto hit){return NativeButtonGuid(*challenge_.DialogPackage(),hit,buttons)!=0;});
        }
        if(careerPagesActive_&&careerPages_.TipsPackage())
            return tipsFrame_.HitTest(x,y,[&](auto hit){return careerPages_.ButtonGuid(hit)!=0;});
        if (careerDialog_.Active()) {
            constexpr std::uint32_t buttons[]{0xb8a7c6ccu,0xb8a7c6cdu,0xb8a7c6ceu};
            return quitFrame_.HitTest(x,y,[&](auto hit) {
                return NativeButtonGuid(careerDialog_.Package(),hit,buttons)!=0;
            });
        }
        if (quit_.Active()) {
            constexpr std::uint32_t buttons[]{0xb8a7c6ccu, 0xb8a7c6cdu};
            return quitFrame_.HitTest(x, y, [&](auto hit) {
                return NativeButtonGuid(quit_.Package(), hit, buttons) != 0;
            });
        }
        if (storage_.Active())
            return storage_.PointerTarget(frame_.HitTest(x, y, [&](auto hit) {
                return storage_.PointerTarget(hit) != 0;
            }));
        if (settingsActive_ && settingsScreen_.PageActive())
            return frame_.HitTest(x, y, [&](auto hit) { return settingsScreen_.ButtonGuid(hit) != 0; });
        if (myCarsActive_)
            return frame_.HitTest(x, y, [&](auto hit) { return myCars_.ButtonGuid(hit) != 0; });
        if(paintActive_||paintCartActive_)return frame_.HitTest(x,y,[&](auto hit){return paint_.ButtonGuid(hit)!=0;});
        if(partsActive_)return frame_.HitTest(x,y,[&](auto hit){return parts_.ButtonGuid(hit)!=0;});
        if(gaugeColoursActive_)return frame_.HitTest(x,y,[&](auto hit){return gaugeColours_.ButtonGuid(hit)!=0;});
        if(numbersActive_)return frame_.HitTest(x,y,[&](auto hit){return numbers_.ButtonGuid(hit)!=0;});
        if(decalsActive_)return frame_.HitTest(x,y,[&](auto hit){return decals_.ButtonGuid(hit)!=0;});
        if(challengeActive_)return frame_.HitTest(x,y,[&](auto hit){return challenge_.ButtonGuid(hit)!=0;});
        if (careerPagesActive_)
            return frame_.HitTest(x,y,[&](auto hit){return careerPages_.ButtonGuid(hit)!=0;});
        if(rapSheetActive_)
            return frame_.HitTest(x,y,[&](auto hit){return rapSheet_.ButtonGuid(hit)!=0;});
        if(trackActive_ || optionsActive_)
            return frame_.HitTest(x,y,[&](auto hit){return RacePointerControl(hit) || (optionsActive_ && options_.ButtonGuid(hit));});
        if (!mainMenu_ && !profileManager_ && !quickEntry_ && !settingsActive_) return frame_.HitTest(x, y);
        // PickUnderPointer (54E760) tests the catalogue's option images. The
        // highlighted frame, labels and other overlapping art are not buttons.
        const auto options = mainMenu_ ? menu_.Options() : profileManager_ ? profileMenu_.Options() :
            settingsActive_ ? settingsScreen_.Options() : quickRace_.Options();
        return frame_.HitTest(x, y, [&](auto hit) {
            if (profileManager_ || settingsActive_ || quickEntry_) {
                constexpr unsigned back[]{0xc0a32823u};
                if (NativeButtonGuid(*package_,hit,back)) return true;
            }
            if (mainMenu_) {
                constexpr std::uint32_t buttons[]{0xc0a32823u, 0xd6463100u};
                if (NativeButtonGuid(*package_, hit, buttons)) return true;
            }
            return std::any_of(options.begin(), options.end(), [&](const auto& option) {
                return option.objectGuid == hit;
            });
        });
    }
    void PhysicalInput(MainMenuEvent event) {
        // Splash readiness gates its package response and owner transition.
        // Active modal dialogs own their readiness and input independently.
        if (boot_ && !storage_.Active() && !careerDialog_.Active() &&
            !quit_.Active() && !startup_.AllowsInput()) return;
        if (careerDialog_.Active()) {
            careerDialog_.Input(event);
        } else if (quit_.Active()) {
            quit_.Input(event);
        } else if (storage_.Active()) {
            storage_.Input(events_, event);
            DrainNotifications();
            DrainOwnerMessages();
        } else if(rapSheetActive_) {
            rapSheet_.Input(events_,event);
            DrainNotifications();
            DrainOwnerMessages();
        } else if (((myCarsActive_ || (paintActive_ && package_->Name()=="Paint.fng")) &&
                    (event.message==0x9120409eu || event.message==0xb5971bf1u ||
                     event.message==0x911c0a4bu || event.message==0x72619778u)) ||
                   ((partsActive_ || decalsActive_) &&
                    (event.message==0x9120409eu || event.message==0xb5971bf1u))) {
            // These controls relay direction before their authored common/FE
            // sounds. Reject blocked moves before dispatching that response,
            // and let its notification move the owner exactly once.
            const bool canMove=myCarsActive_?myCars_.CanNavigate(event.message):
                partsActive_?parts_.CanNavigate(event.message):
                decalsActive_?decals_.CanNavigate(event.message):paint_.CanNavigate(event.message);
            if(!canMove)return;
            events_.Dispatch(*package_,event);
            DrainNotifications();
            DrainOwnerMessages();
        } else if (((quickEntry_ || profileManager_ || customizeActive_ ||
                     (trackActive_ && track_.AllowsNavigation()) ||
                     (carSelectActive_ && carSelect_.AllowsNavigation(event.message))) &&
                    (event.message == 0x9120409eu || event.message == 0xb5971bf1u)) ||
                   (carSelectActive_ && carSelect_.AllowsNavigation(event.message) &&
                    (event.message == 0x911c0a4bu || event.message == 0x72619778u))) {
            // These nested IconScrollerMenu owners share the authored
            // direction -> owner -> common sound response with MainMenu.
            // Direct Notify consumes only the direction and loses its sound;
            // FilterAction (573810) still suppresses an unchanged scroller
            // selection. Car/track controls use the same authored relay.
            events_.Dispatch(*package_, event);
            DrainNotifications();
            DrainOwnerMessages();
        } else if (mainMenu_) {
            if (event.message == 0x9120409eu || event.message == 0xb5971bf1u) {
                // MainMenu.fng relays the direction once, then its authored
                // 48122792/4AC5E165 sound message (5724D0 common-bank code 2).
                // Notify here as well would move the scroller twice.
                events_.Dispatch(*package_, event);
                DrainNotifications();
                DrainOwnerMessages();
                return;
            }
            if (event.message == 0xc98356bau || event.message == 0x0c407210u) {
                constexpr std::uint32_t buttons[]{0xc0a32823u, 0xd6463100u};
                const auto guid = NativeButtonGuid(*package_, static_cast<std::uint32_t>(event.first), buttons);
                if (event.message == 0xc98356bau && hoveredButton_ != 0 && hoveredButton_ != guid) {
                    events_.SelectAttached(*package_, hoveredButton_);
                    events_.DispatchInput(*package_, {0xb30793c1u});
                }
                if (guid != 0) {
                    events_.SelectAttached(*package_, guid);
                    // PackagePointerEvents delivers the authored pointer
                    // hover/release keys to this group, rather than Return.
                    events_.DispatchInput(*package_, {event.message == 0x0c407210u
                        ? 0x7eabca56u : (hoveredButton_ == guid ? 0xb30d0683u : 0x13f4bd45u)});
                    hoveredButton_ = guid;
                    DrainNotifications();
                    return;
                }
                if (event.message == 0xc98356bau) hoveredButton_ = 0;
            }
            // The scroller consumes the input message itself. Broadcasting
            // it again through the FNG's controls produces a second owner
            // notification, moving two items for one physical key press.
            Notify(event);
            DrainOwnerMessages();
        } else if(paintActive_||paintCartActive_){Notify(event);DrainOwnerMessages();
        } else if(partsActive_){Notify(event);DrainOwnerMessages();
        } else if(gaugeColoursActive_){Notify(event);DrainOwnerMessages();
        } else if(numbersActive_||decalsActive_){
            // The PC digit arrows raise the increment action on physical Up.
            if(numbersActive_ && event.message==0x911c0a4bu)event.message=0x72619778u;
            else if(numbersActive_ && event.message==0x72619778u)event.message=0x911c0a4bu;
            Notify(event);DrainOwnerMessages();
        } else if (((selectionFlags_&0x25u) && package_->Name()=="Showcase.fng") ||
                   ((selectionFlags_&0x20u) && customizeActive_)) {
            constexpr unsigned back[]{0xc0a32823u,0x4170d94fu};
            constexpr unsigned maximum[]{0x8805e665u};
            constexpr unsigned showcase[]{0x18a4384fu},cart[]{0xd6463100u};
            const bool click=event.message==0x0c407210u && event.first!=0;
            const bool maxRequest=event.message==0xc519bfc3u ||
                (event.message==0x0c407210u && NativeButtonGuid(*package_,event.first,maximum));
            if(customizeActive_ && customizeCategory_==0x802u && (selectionFlags_&0x21u)==0x20u && maxRequest) {
                // HandleMessage7BB870: No/Yes, then RefreshUpgradeSelections
                // only on the affirmative 6820E23E reply. Escape keeps the cart.
                maxPerformanceRequested_=careerDialog_.OpenConfirmation(resources_.packages,resources_.text,0x892cb612u,quitError_);
                if(!maxPerformanceRequested_)LogError("Max Performance prompt failed: %s",quitError_.c_str());
            } else if(event.message==0x911ab364u || (event.message==0x0c407210u && NativeButtonGuid(*package_,event.first,back))) {
                if(package_->Name()=="CustomizeGenericTop.fng" && customizeCategory_==0x302u){
                    customizeCategory_=0x803u;
                    garageReturn_="CustomizeCategory.fng";
                } else if(package_->Name()=="CustomizeGenericTop.fng" && customizeCategory_==0x103u){
                    customizeCategory_=0x801u;garageReturn_="CustomizeCategory.fng";
                } else if(package_->Name()=="CustomizeGenericTop.fng" &&
                    (customizeCategory_==0x305u||customizeCategory_==0x503u||customizeCategory_==0x504u)) {
                    const bool region=customizeCategory_!=0x305u;
                    customizeCategory_=region?0x305u:0x803u;
                    garageReturn_=region?"CustomizeGenericTop.fng":"CustomizeCategory.fng";
                } else if(customizeActive_&&paint_.HasPendingPaint()) {
                    paint_.CartCaller(package_->Name());garageReturn_="ShoppingCart.fng";
                } else garageReturn_=package_->Name()=="Showcase.fng"?std::string_view(showcaseCaller_):package_->Name()=="CustomizeCategory.fng"?"CustomizeMain.fng":"MyCarsManager.fng";
            } else if(customizeActive_ && (event.message==0xc519bfbfu || (click && NativeButtonGuid(*package_,event.first,showcase)))) {
                showcaseChoice_=customizeMenu_.Options()[customizeMenu_.SelectedIndex()].selectionBits;
                showcaseCaller_=package_->Name();garageReturn_="Showcase.fng";
            } else if(customizeActive_ && (event.message==0xb5af2461u || (click && NativeButtonGuid(*package_,event.first,cart)))) {
                if(paint_.HasPendingPaint()){paint_.CartCaller(package_->Name());garageReturn_="ShoppingCart.fng";}
            } else if(customizeActive_ && event.message==0x0c407210u){
                // CustomizeMainOption::React 7AA020 switches immediately.
                // These packages do not promise MainMenu's LEAVE/E1 event.
                if(event.first)customizeMenu_.HandleMessage({0xc98356bau,event.first});
                const auto index=customizeMenu_.SelectedIndex();
                if(index<customizeMenu_.Options().size()){
                    const auto action=customizeMenu_.Options()[index].selectionBits;
                    if(customizeCategory_==0x803u && (action==0x301u||action==0x303u))paint_.SetPaintCategory(action);
                    if(customizeCategory_==0x802u && action>=0x201u && action<=0x207u)paint_.SetPerformanceCategory(action);
                    garageReturn_=NativeMenuPaint::Destination(package_->Name(),customizeCategory_,action);
                    if(garageReturn_.empty() && NativeMenuParts::Supports(action)) {
                        partsCategory_=action;garageReturn_=NativeMenuParts::Destination(action);
                    }
                    if(customizeCategory_==0x801u && action==0x103u){
                        customizeCategory_=0x103u;garageReturn_="CustomizeGenericTop.fng";
                    } else if(customizeCategory_==0x103u && action==0x701u){
                        NativeCarPartResolver resolver;std::string error;
                        if(!resolver.Load(std::filesystem::current_path(),error)){LogError("Stock rims unavailable: %s",error.c_str());return;}
                        auto car=paint_.PendingCar();
                        car.parts[66]=static_cast<std::int16_t>(resolver.Resolve(car.modelName,66,0));
                        car.parts[67]=static_cast<std::int16_t>(resolver.Resolve(car.modelName,67,0));
                        paint_.AdoptPendingParts(car,0xf868eb0bu);
                        if(!background_.SelectCar(car,error) || !garage_.Initialize(window_,background_,resources_.textures,error,&car))
                            LogError("Stock rims preview failed: %s",error.c_str());
                    }
                    if(customizeCategory_==0x803u && action==0x305u) {
                        customizeCategory_=0x305u;garageReturn_="CustomizeGenericTop.fng";
                    } else if(customizeCategory_==0x803u && action==0x306u)garageReturn_="Numbers.fng";
                    else if(customizeCategory_==0x305u && action>=0x501u && action<=0x506u) {
                        decalRegion_=decalLocation_=action;
                        if(action==0x503u||action==0x504u){customizeCategory_=action;garageReturn_="CustomizeGenericTop.fng";}
                        else garageReturn_="Decals.fng";
                    } else if((customizeCategory_==0x503u||customizeCategory_==0x504u) && action>=0x601u&&action<=0x606u) {
                        decalLocation_=action;garageReturn_="Decals.fng";
                    }
                    if(package_->Name()=="CustomizeCategory.fng" && customizeCategory_==0x803u && action==0x302u){
                        customizeCategory_=action;
                        garageReturn_="CustomizeGenericTop.fng";
                    } else if(package_->Name()=="CustomizeMain.fng")customizeCategory_=action;
                    frontendSounds_.Message(0x7b6b89d7u);
                }
            } else if(customizeActive_) {Notify(event);DrainOwnerMessages();}
            else Dispatch(event);
        } else if (myCarsActive_) {
            Notify(event);
            DrainOwnerMessages();
        } else if(challengeActive_) {
            // ChallengeSeries.fng relays each grid direction once, then
            // the common-bank sound. Keep modal and leave input with its owner.
            if(challenge_.AllowsNavigation(event.message) &&
               (event.message==0x9120409eu || event.message==0xb5971bf1u ||
                event.message==0x911c0a4bu || event.message==0x72619778u)) {
                events_.Dispatch(*package_,event);
                DrainNotifications();
            } else Notify(event);
            DrainOwnerMessages();
        } else if (careerPagesActive_ && (careerPages_.RivalBio()||careerPages_.RegionUnlock())) {
            if(careerPages_.BrowsingBio())Notify(event);else if(event.message==0x0c407210u)Notify({kStart});
            else events_.DispatchInput(*package_,event);
            DrainNotifications();
        } else if (careerPagesActive_) {
            // Reputation, race-sheet, milestone and bounty packages provide
            // the same direction/sound pair. Tips retain their own input queue.
            if(careerPages_.UsesAuthoredNavigation(event.message) &&
               (event.message==0x9120409eu || event.message==0xb5971bf1u ||
                event.message==0x911c0a4bu || event.message==0x72619778u)) {
                events_.Dispatch(*package_,event);
                DrainNotifications();
            } else Notify(event);
            DrainOwnerMessages();
        } else if (settingsActive_) {
            if (!settingsScreen_.PageActive() &&
                (event.message == 0x9120409eu || event.message == 0xb5971bf1u)) {
                // MainMenu_Sub relays the direction before its common code 2.
                events_.Dispatch(*package_, event);
                DrainNotifications();
                DrainOwnerMessages();
                return;
            }
            // The settings owner consumes physical navigation once. Back on
            // the icon menu also needs the authored leave/completion script.
            constexpr unsigned back[]{0xc0a32823u};
            if (!settingsScreen_.PageActive() && event.message == 0x0c407210u &&
                NativeButtonGuid(*package_, static_cast<unsigned>(event.first), back))
                event = {0x911ab364u};
            if (!settingsScreen_.PageActive() && event.message == 0x911ab364u) Dispatch(event);
            else { Notify(event); DrainOwnerMessages(); }
        } else if ((trackActive_ || optionsActive_) && event.first &&
                   (event.message==0xc98356bau || event.message==0x0c407210u)) {
            // PackagePointerEvents delivers release to the actual PC button.
            // Track_Options arrows also select their own row before stepping.
            if(optionsActive_ && options_.ButtonGuid(event.first))
                options_.HandleMessage({0x9803f6e2u,event.first});
            const auto guid=RacePointerControl(event.first);
            if(guid) {
                const bool entered=events_.AttachedGuid()!=guid;
                if(entered)events_.SelectAttached(*package_,guid);
                events_.DispatchInput(*package_,{event.message==0x0c407210u?0x7eabca56u:
                    entered?0x13f4bd45u:0xb30d0683u});
                DrainNotifications();
            }
            DrainOwnerMessages();
        } else if ((trackActive_ || optionsActive_) && event.message == 0x0c407210u) {
            // UIQRTrackSelect::PublishControls installs the native
            // accept handler on its control. Route its physical Enter here;
            // the real leave script still supplies E1FDE1D1 afterwards.
            event.message = 0x406415e3u;
            Notify(event);
            DrainOwnerMessages();
        } else if ((quickEntry_ || profileManager_) && event.message != 0x911ab364u) {
            constexpr unsigned back[]{0xc0a32823u};
            if (profileManager_ && event.first && NativeButtonGuid(*package_,event.first,back)) {
                if (event.message==0x0c407210u) Dispatch({0x911ab364u});
                return;
            }
            Notify(event);
            DrainOwnerMessages();
        } else if (carSelectActive_ || optionsActive_ ||
                   (trackActive_ && (event.message == 0x9120409eu || event.message == 0xb5971bf1u))) {
            // These owners directly consume navigation. Re-broadcasting an
            // arrow through the FNG may emit the same owner message twice.
            if (optionsActive_ && event.message == 0xc98356bau)
                event.message = 0x9803f6e2u;
            Notify(event);
            DrainOwnerMessages();
        } else if (!boot_ && !profileManager_ && !quickEntry_ && !trackActive_ && !briefingActive_ &&
                   !optionsActive_ && !carSelectActive_ && event.message == 0x911ab364u) {
            // Top-level destinations reached directly from MainMenu return to their caller.
            returnToMain_ = true;
        } else Dispatch(event);
    }
    void Dispatch(MainMenuEvent event) {
        Notify(event);
        events_.Dispatch(*package_, event);
        DrainNotifications();
        DrainOwnerMessages();
    }
    void DrainNotifications() {
        for (auto event : events_.TakeNotifications()) Notify(event);
    }
    void DrainOwnerMessages() {
        // Copy before dispatch: the owner may enqueue another message while
        // consuming a completed storage operation or a real timeline event.
        for (unsigned pass = 0; pass < 32; ++pass) {
            const auto pending = boot_ ? startup_.PendingEvents() :
                                 rapSheetActive_ ? rapSheet_.PendingEvents() :
                                 careerPagesActive_ ? careerPages_.PendingEvents() :
                                 customizeActive_ ? customizeMenu_.PendingEvents() :
                                 (paintActive_||paintCartActive_) ? paint_.PendingEvents() :
                                 partsActive_ ? parts_.PendingEvents() :
                                 gaugeColoursActive_ ? gaugeColours_.PendingEvents() :
                                 numbersActive_ ? numbers_.PendingEvents() :
                                 decalsActive_ ? decals_.PendingEvents() :
                                 myCarsActive_ ? myCars_.PendingEvents() :
                                 challengeActive_ ? challenge_.PendingEvents() :
                                 settingsActive_ ? settingsScreen_.PendingEvents() :
                                 optionsActive_ ? options_.PendingEvents() : carSelectActive_ ? carSelect_.PendingEvents() :
                                 trackActive_ ? track_.PendingEvents() : briefingActive_ ? briefing_.PendingEvents() :
                                 quickEntry_ ? quickRace_.PendingEvents() : profileManager_ ? profileMenu_.PendingEvents() : menu_.PendingEvents();
            const auto storagePending = storage_.PendingEvents();
            if (pending.empty() && storagePending.empty()) {
                storage_.PublishAttachment(events_);
                DrainNotifications();
                return;
            }
            std::vector<MainMenuEvent> batch(pending.begin(), pending.end());
            batch.insert(batch.end(), storagePending.begin(), storagePending.end());
            if (boot_) startup_.ClearEvents();
            else if(rapSheetActive_)rapSheet_.ClearEvents();
            else if (careerPagesActive_) careerPages_.ClearEvents();
            else if(customizeActive_)customizeMenu_.ClearEvents();
            else if(paintActive_||paintCartActive_)paint_.ClearEvents();
            else if(partsActive_)parts_.ClearEvents();
            else if(gaugeColoursActive_)gaugeColours_.ClearEvents();
            else if(numbersActive_)numbers_.ClearEvents();
            else if(decalsActive_)decals_.ClearEvents();
            else if (myCarsActive_) myCars_.ClearEvents();
            else if (challengeActive_) challenge_.ClearEvents();
            else if (settingsActive_) settingsScreen_.ClearEvents();
            else if (quickEntry_) quickRace_.ClearEvents();
            else if (trackActive_) track_.ClearEvents();
            else if (briefingActive_) briefing_.ClearEvents();
            else if (optionsActive_) options_.ClearEvents();
            else if (carSelectActive_) carSelect_.ClearEvents();
            else if (profileManager_) profileMenu_.ClearEvents();
            else menu_.ClearEvents();
            storage_.ClearEvents();
            for(auto event:batch){
                if(event.message==0x1b3909aau && event.first){
                    if(events_.AttachedGuid()!=event.first)events_.SelectAttached(*package_,event.first);
                } else {Notify(event);events_.Dispatch(*package_,event);}
            }
            DrainNotifications();
        }
        LogError("Frontend screen owner exceeded its message limit");
    }
    bool TutorialMovieActive() const {return outroPackage_.Hash()==NativePackageRegistry::NameHash("FEAnyTutorial.fng");}
    bool OpenCareerMovie(const std::string& name,std::string_view packageName,std::string& error) {
        std::filesystem::path path;
        const auto* source=resources_.packages.Materialize(packageName,error);
        if(!source || !LocalizedMoviePath(name,language_,path,error) || !movie_.Open(path,error))return false;
        if(!raceSession_)PrepareFrontendMusicOwner();
        outroPackage_=*source;
        outroMovie_=name;
        outroStarted_=std::chrono::steady_clock::now();
        captions_={};
        const bool tutorial = packageName == "FEAnyTutorial.fng";
        if(tutorial)outroEvents_.Clear();
        if(language_.key!=0 || tutorial) {
            const auto base=path.stem().string().substr(0,name.size());
            captions_.Open(std::filesystem::path("SUBTITLES")/base,outroPackage_,tutorial ? &outroEvents_ : nullptr);
        }
        music_.Stop();
        globals_.StopTrack();
        return true;
    }
    bool OpenTutorialMovie(const std::string& name,unsigned progressBit,std::string& error) {
        if(!OpenCareerMovie(name,"FEAnyTutorial.fng",error))return false;
        // The i686 UseRetailWidescreenAssets hook returns false at every aspect ratio.
        if(auto* object=outroPackage_.FindHash(0x0348ff9fu))object->label=name;
        auto label=name.substr(0,name.rfind("_tutorial"));
        std::transform(label.begin(),label.end(),label.begin(),[](unsigned char c){return std::toupper(c);});
        const unsigned text=NativePackageRegistry::NameHash("TUTORIAL_"+label+"_LABEL");
        for(unsigned hash:{0x5a0ee0d9u,0xf414bf3eu,0x5a0ee0d8u,0x07d2ea5du})
            if(auto* object=outroPackage_.FindHash(hash)){object->textHash=text;object->text.clear();object->flags&=~2u;}
        if(profile_.bytes.size()>0x401c && (profile_.bytes[0x401c]&progressBit))
            outroEvents_.Dispatch(outroPackage_,{0x59291f95u});
        return true;
    }
    bool OpenChallengeTutorial(std::string& error) {
        constexpr std::string_view package="FEAnyTutorial.fng";
        std::filesystem::path path;std::string name;
        if(!MoviePath(package,language_,path,name,error)||!OpenTutorialMovie(name,1u,error))return false;
        challengeTutorial_=true;
        if(profile_.bytes.size()>0x401c && !(profile_.bytes[0x401c]&1u)) {
            profile_.bytes[0x401c]|=1u;
            if(!NativeProfileImage::Sign(profile_.bytes)){error="cannot sign tutorial progress";return false;}
        }
        return true;
    }
    bool SaveCareer(std::vector<std::uint8_t>& updated,std::string& error) {
        std::vector<std::uint8_t> container;
        if(!race::native::CommitNativeCareerResult(profile_.sourcePath,profile_.sourceContainer,
                                                    updated,container,error))return false;
        profile_.bytes=std::move(updated);
        profile_.sourceContainer=std::move(container);
        return true;
    }

    std::optional<race::native::NativeCareerIntroTransition> pendingIntroTransition_;
    std::optional<race::native::NativeRivalOutcome> pendingRivalOutcome_;
    std::vector<race::native::NativeRivalReward> rivalRewards_;
    bool rivalRun_=false;
    bool careerEnding_=false;
    bool loadingQuitRequested_=false;
    bool frontendMusicOwnerPending_=false;
    void PrepareFrontendMusicOwner() {
        if(!frontendMusicOwnerPending_)return;
        music_.InstallOwner();
        frontendMusicOwnerPending_=false;
    }
    void ReleaseDriving() {
        if(raceSession_)garage_.SetSkyPhase(raceSession_->SkyPhase());
        if(raceSession_){music_.Stop();frontendMusicOwnerPending_=true;}
        dispatchSpeech_.CancelDriving();
        raceSession_.reset();
    }
    bool PumpDrivingMusic(std::string& error) {
        if(!raceSession_->PumpMusic(music_,profile_.bytes,error))return false;
        if(const auto* track=music_.TakeStartedTrack()){
            if(!globals_.PublishTrack({track->title,track->artist,track->album},false,error,true))return false;
            LogInfo("Driving EA Trax playing %s - %s",track->artist.c_str(),track->title.c_str());
        } // The authored chyron lifetime survives a licensed -> score transition.
        return true;
    }
    bool StartDriving(std::string& error) {
        window_.UseMenuPointer(false);
        if (!window_.ConfigureDrivingInput(profile_.bytes)) {error="invalid player driving bindings";return false;}
        loadingQuitRequested_=false;
        ReleaseTrackMaps();
        NativeLoadingScreen loading;
        if(!loading.Open(resources_.packages,resources_.textures,resources_.text,window_,profile_.bytes,launch_,cars_,error))return false;
        const auto presentLoading=[&] {
            const bool okay=loading.Frame(window_,resources_.textures,resources_.text,error);
            loadingQuitRequested_=loading.QuitRequested();
            return okay;
        };
        if(!presentLoading())return false;
        music_.Stop();
        globals_.StopTrack();
        garage_.Release();
        if (!raceResourcesLoaded_) {
            if (!LoadRaceScreenResources(resources_.packages,resources_.text,resources_.textures,std::filesystem::current_path(),error) ||
                !resources_.textures.Upload(window_.Device(),error)) return false;
            raceResourcesLoaded_=true;
        }
        if(!presentLoading())return false;
        // Challenge Series keeps its own default FE race-settings record
        // even when a career car is currently displayed in the garage.
        unsigned gaugeCar=launch_.ride.recordKey;
        if(launch_.mode==race::native::NativeDriveMode::ChallengeSeries &&
           !ReadNativeDefaultGaugeCar(std::filesystem::current_path(),cars_,gaugeCar,error))return false;
        launch_.hudCarRecordKey=gaugeCar;
        raceSession_ = std::make_unique<race::native::NativeRaceSession>();
        if (!raceSession_->Start(window_,std::filesystem::current_path(),launch_,cars_,resources_.packages,resources_.text,resources_.textures,error,presentLoading,profile_.name,&dispatchSpeech_)) return false;
        // CarViewRenderer 74E437 and AdvanceSkyPhase 769360 share the FE sky owner.
        raceSession_->SetSkyPhase(garage_.SkyPhase());
        if (!raceSession_->ApplyProfileOptions(profile_.bytes,0,error,language_.key!=0)) return false;
        // BeginInGame preloads first; StartNewGamePlay then activates the
        // ready world owner (4D0D70 -> 4C74F0 -> 4E60A0 -> 4B6550).
        music_.InstallOwner();
        frontendMusicOwnerPending_=false;
        // ShowChyron4F4FC0/SummonChyron595ED0 run in game-flow5 while the
        // World Map tip still waits for Continue. Service the ready free-roam
        // music owner without advancing driving, scenarios or their input.
        const auto serviceReady=[&](float seconds,const NativePackage*& overlay) {
            raceSession_->ConsumeInactiveFrameClock();
            if(launch_.mode!=race::native::NativeDriveMode::FreeRoam)return true;
            globals_.AdvanceSeconds(seconds);
            if(!PumpDrivingMusic(error))return false;
            overlay=globals_.TraxPackage();
            return true;
        };
        if(!loading.Finish(window_,resources_.textures,resources_.text,error,serviceReady)) {
            loadingQuitRequested_=loading.QuitRequested();return false;
        }
        LogInfo("Driving session started: mode %u, event %s, player %s, %u opponents",
            static_cast<unsigned>(launch_.mode), launch_.event.eventId.c_str(),
            launch_.ride.modelName.c_str(), launch_.opponents);
        // basicrace.intromovie sends EPlayRaceMovie before the first NIS or
        // driving tick. InGameAnyMovieScreen 58F180 waits for world loading.
        const auto introMovie=raceSession_->CareerIntroMovie();
        return introMovie.empty() || OpenCareerMovie(introMovie,"InGameAnyMovie.fng",error);
    }

    void ReleaseTrackMaps() {
        if (!trackMapsLoaded_) return;
        resources_.textures.UnloadAfter(beforeTrackMaps_);
        trackMapsLoaded_ = false;
    }
    bool Activate(std::string_view name, std::string& error, bool storagePackage = false) {
        const auto activationStarted=std::chrono::steady_clock::now();
        auto phaseStarted=activationStarted;
        const bool measureActivation=name=="ChallengeSeries.fng" || name=="MyCarsManager.fng";
        const auto phase=[&](const char* label) {
            const auto now=std::chrono::steady_clock::now();
            if(measureActivation)LogInfo("Frontend activation %.*s: %s %.3f ms (total %.3f ms)",
                static_cast<int>(name.size()),name.data(),label,
                std::chrono::duration<double,std::milli>(now-phaseStarted).count(),
                std::chrono::duration<double,std::milli>(now-activationStarted).count());
            phaseStarted=now;
        };
        if(name!="Showcase.fng" && ((paintActive_&&name!="Paint.fng"&&name!="CustomizePerformance.fng")||(paintCartActive_&&name!="ShoppingCart.fng")||partsActive_||gaugeColoursActive_||numbersActive_||decalsActive_)){
            const auto car=paint_.PendingCar();
            if(!background_.SelectCar(car,error) || !garage_.Initialize(window_,background_,resources_.textures,error,&car))return false;
        }
        movie_.Close();
        captions_ = {};
        // A requested storage name can borrow the owner's own string.
        const std::string requestedName(name);
        name = requestedName;
        if(name=="MainMenu_Sub.fng")careerEnding_=false;
        package_ = resources_.packages.Materialize(name, error);
        if (!package_) return false;
        const bool storageScreen = storagePackage || name == "MC_Main.fng";
        // Keep the registry template pristine. The outgoing main menu's LEAVE
        // scripts hide its chrome and its scroller rewrites icon dimensions.
        if (package_->Hash() == NativePackageRegistry::NameHash("MainMenu.fng") ||
            package_->Hash() == NativePackageRegistry::NameHash("MC_ProfileManager.fng") ||
            name=="CustomizeMain.fng" || name=="CustomizeCategory.fng" || name=="CustomizeGenericTop.fng" ||
            name=="CustomizePerformance.fng" || name=="Numbers.fng" || name=="Decals.fng" || name=="CustomHUDColor.fng" ||
            (NativeMenuParts::Supports(partsCategory_) && name==NativeMenuParts::Destination(partsCategory_)) ||
            name=="Paint.fng" || name=="ShoppingCart.fng" || storageScreen || NativeQuickRaceScreen::Matches(name, selectionFlags_) ||
            NativeCareerPages::Matches(name) ||
            NativeRapSheet::Matches(name) ||
            NativeSettingsScreen::Matches(name, selectionFlags_) ||
            package_->Hash() == NativePackageRegistry::NameHash("MyCarsManager.fng") ||
            package_->Hash() == NativePackageRegistry::NameHash("ChallengeSeries.fng") ||
            package_->Hash() == NativePackageRegistry::NameHash("Track_Select.fng") ||
            package_->Hash() == NativePackageRegistry::NameHash("Track_Options.fng") ||
            package_->Hash() == NativePackageRegistry::NameHash("Car_Select.fng") ||
            package_->Hash() == NativePackageRegistry::NameHash("Quick_Race_Brief.fng")) {
            screenInstance_ = *package_;
            package_ = &screenInstance_;
        }
        events_.Clear();
        scanRequested_ = false;
        mainMenu_ = NativePackageRegistry::NameHash(name) == NativePackageRegistry::NameHash("MainMenu.fng");
        if (NativeCareerPages::Matches(name) && !careerPagesActive_) careerPages_.ResetRival();
        careerPagesActive_=NativeCareerPages::Matches(name);
        rapSheetActive_=NativeRapSheet::Matches(name);
        if(rapSheetActive_) {
            if(!cars_.Load(std::filesystem::current_path(),profile_.bytes,error)||
               !rapSheet_.BindPackage(*package_,resources_.text,cars_,profile_.bytes,std::filesystem::current_path(),error))return false;
        }
        customizeActive_=name=="CustomizeMain.fng" || name=="CustomizeCategory.fng" || name=="CustomizeGenericTop.fng";
        paintActive_=name=="Paint.fng" || name=="CustomizePerformance.fng";paintCartActive_=name=="ShoppingCart.fng";
        partsActive_=NativeMenuParts::Supports(partsCategory_) && name==NativeMenuParts::Destination(partsCategory_);
        gaugeColoursActive_=name=="CustomHUDColor.fng";
        numbersActive_=name=="Numbers.fng";decalsActive_=name=="Decals.fng";
        if(paintCartActive_)
            if(!paint_.BindShoppingCart(*package_,resources_.text,error))return false;
        if(paintActive_){
            paint_.SetProfile(GarageProfile());
            if(!cars_.Load(std::filesystem::current_path(),GarageProfile(),error))return false;
            const auto* car=cars_.FindRecord(customizeRecordKey_);
            if(!car){error="body paint requires a selected custom car";return false;}
            if(!paint_.BindPackage(*package_,resources_.text,std::filesystem::current_path(),*car,error,language_.key))return false;
        }
        if(partsActive_) {
            parts_.SetProfile(GarageProfile());
            if(!cars_.Load(std::filesystem::current_path(),GarageProfile(),error))return false;
            const auto* car=cars_.FindRecord(customizeRecordKey_);
            if(!car){error="parts selection requires a custom car";return false;}
            paint_.BeginCar(*car);
            if(!parts_.BindPackage(*package_,resources_.text,std::filesystem::current_path(),paint_.PendingCar(),partsCategory_,error))return false;
        }
        if(gaugeColoursActive_) {
            gaugeColours_.SetProfile(GarageProfile());
            if(!gaugeColours_.BindPackage(*package_,resources_.text,std::filesystem::current_path(),
                gaugeColourCar_,paint_.PendingCar(),error))return false;
        }
        if(numbersActive_||decalsActive_) {
            if(!cars_.Load(std::filesystem::current_path(),GarageProfile(),error))return false;
            const auto* car=cars_.FindRecord(customizeRecordKey_);
            if(!car){error="visual selection requires a custom car";return false;}
            paint_.BeginCar(*car);
            if(numbersActive_) {
                numbers_.SetCash(cars_.Cash());numbers_.SetProfile(GarageProfile());
                if(!numbers_.BindPackage(*package_,resources_.text,std::filesystem::current_path(),paint_.PendingCar(),error,car))return false;
            } else {
                decals_.SetProfile(GarageProfile());
                if(!decals_.BindPackage(*package_,resources_.text,std::filesystem::current_path(),paint_.PendingCar(),decalRegion_,decalLocation_,error))return false;
            }
        }
        if(customizeActive_) {
            const auto* selectedCustom=cars_.FindRecord(customizeRecordKey_);
            if(!selectedCustom){error="customization requires the selected custom car record";return false;}
            paint_.BeginCar(*selectedCustom);
            if(!myCars_.BindCustomization(customizeMenu_,*package_,customizeModel_,customizeCategory_,error,
                selectedCustom?selectedCustom->physicsKey:0))return false;
            if(showcaseChoice_){
                for(const auto& option:customizeMenu_.Options())if(option.selectionBits==*showcaseChoice_)
                    customizeMenu_.HandleMessage({0xc98356bau,option.objectGuid});
                showcaseChoice_.reset();
            } else if(name=="CustomizeMain.fng"&&customizeCategory_==0x803u&&paint_.Original().recordKey==customizeRecordKey_)
                for(const auto& option:customizeMenu_.Options())if(option.selectionBits==0x803u)
                    customizeMenu_.HandleMessage({0xc98356bau,option.objectGuid});
        }
        myCarsActive_ = package_->Hash() == NativePackageRegistry::NameHash("MyCarsManager.fng");
        challengeActive_=package_->Hash()==NativePackageRegistry::NameHash("ChallengeSeries.fng");
        phase("package");
        if(challengeActive_&&!challenge_.BindPackage(*package_,resources_.packages,resources_.text,
            std::filesystem::current_path(),profile_.bytes,error,startup_.EasterEggActive(3)))return false;
        if(challengeActive_)phase("event data");
        if (myCarsActive_) {
            if(profile_.bytes.empty() && guestGarage_.empty()){
                unsigned checksum=0;
                if(!NativeProfileImage::BuildSessionImage(std::filesystem::current_path(),{},resources_.text,
                    language_.key!=0,guestGarage_,checksum,error))return false;
            }
            if (!cars_.Load(std::filesystem::current_path(), GarageProfile(), error) ||
                !myCars_.BindPackage(*package_, cars_, resources_.textures, error)) return false;
            phase("vehicle catalog");
        }
        profileManager_ = package_->Hash() == NativePackageRegistry::NameHash("MC_ProfileManager.fng");
        if (profileManager_) {
            // ProfileSelectionScreen::BuildProfileRows (543300): Create,
            // Load, Save, Delete. RefreshNameGroup disables Save for guests.
            const MainMenuOption choices[]{
                {0x43798644u,0x55423473u,1u}, {0x2287e063u,0x0018ecffu,0u},
                {0x228b7e32u,0x001c8aceu,2u,0,false,profile_.bytes.empty()},
                {0x0d9035ceu,0x56b00632u,3u}};
            if (!profileMenu_.BindCatalogue(*package_, choices, 0, error,profileSelected_)) return false;
        }
        const bool previousSettings = settingsActive_;
        settingsActive_ = NativeSettingsScreen::Matches(name, selectionFlags_);
        if (settingsActive_) {
            if (!previousSettings && !settingsScreen_.ReadProfile(profile_.bytes, language_.key != 0, error)) return false;
            if (!settingsScreen_.BindPackage(*package_, resources_.text, language_, music_, window_.HasGamepad(), profile_.bytes, error,careerEnding_)) return false;
        }
        quickEntry_ = NativeQuickRaceScreen::Matches(name, selectionFlags_);
        trackActive_ = package_->Hash() == NativePackageRegistry::NameHash("Track_Select.fng");
        const bool careerSheet=careerPagesActive_&&(package_->Hash()==NativePackageRegistry::NameHash("SafeHouseRaceSheet.fng") ||
            package_->Hash()==NativePackageRegistry::NameHash("SafeHouseBounty.fng") ||
            package_->Hash()==NativePackageRegistry::NameHash("SafeHouseMilestones.fng"));
        if (!trackActive_&&!careerSheet&&!challengeActive_) ReleaseTrackMaps();
        briefingActive_ = package_->Hash() == NativePackageRegistry::NameHash("Quick_Race_Brief.fng");
        optionsActive_ = package_->Hash() == NativePackageRegistry::NameHash("Track_Options.fng");
        carSelectActive_ = package_->Hash() == NativePackageRegistry::NameHash("Car_Select.fng");
        if (careerPagesActive_ || trackActive_ || briefingActive_) {
            if (catalog_.Events().empty() && !catalog_.Load(std::filesystem::current_path(), error)) return false;
            raceFilter_.burgerKingUnlocked=startup_.EasterEggActive(3);
            raceFilter_.burgerKingDisabled=profile_.bytes.size()>=0x401f&&(Word(profile_.bytes.data()+0x401b)&0x2000u);
            raceFilter_.useProfileScores = !profile_.bytes.empty();
            raceFilter_.collectorsEdition = std::filesystem::exists(std::filesystem::current_path()/"GLOBAL/INGAMEC.BUN");
            scores_.clear();
            if (raceFilter_.useProfileScores && !catalog_.ReadProfileScores(profile_.bytes, scores_, error)) return false;
        }
        if (careerPagesActive_) {
            if(package_->Hash()==NativePackageRegistry::NameHash("SafeHouseRivalBio.fng") &&
               profile_.bytes.size()>0x4014 && profile_.bytes[0x4014]==16) {
                std::vector<std::uint8_t> updated;
                if(!race::native::ApplyNativeEnterBin15(std::filesystem::current_path(),
                        profile_.bytes,updated,error) || !SaveCareer(updated,error))return false;
            }
            if (!rivalsLoaded_) {
                if(!resources_.textures.Load("GLOBAL/RIVALS.BIN",error)||!resources_.textures.Upload(window_.Device(),error))return false;
                rivalsLoaded_=true;
            }
            if(!careerPages_.Bind(*package_,catalog_,scores_,profile_.bytes,launch_,resources_.text,
                    resources_.textures,std::filesystem::current_path(),error))return false;
            if(careerPages_.RivalMarkers()&&!careerPages_.BindRivalRewards(rivalRewards_,error))return false;
        }
        if (trackActive_) {
            NativeRaceOptions storedOptions;
            if (!storedOptions.ReadProfileOptions(profile_.bytes,0,error,language_.key!=0))return false;
            if(NativeQuickRaceScreen::CareerMode(selectionFlags_)) {
                const unsigned tier=profile_.bytes.size()>0x4014?profile_.bytes[0x4014]:16;
                if(!track_.BindCareerPackage(*package_,catalog_,tier,scores_,launch_,selectionFlags_,
                    resources_.text,storedOptions.Settings().metric,error))return false;
            } else if(!track_.BindPackage(*package_,catalog_,raceFilter_,scores_,launch_,selectionFlags_,
                resources_.text,storedOptions.Settings().metric,error))return false;
        }
        if (trackActive_ || careerSheet || challengeActive_) {
            if (!trackMapsLoaded_) {
                // UITrackMapStreamer reserves the archive before the map
                // controller requests and decodes its selected texture key.
                beforeTrackMaps_ = resources_.textures.Textures().size();
                trackMapsLoaded_ = true;
            }
            if(challengeActive_) {
                if(!challenge_.BindMap(resources_.mapFrame,resources_.textures,std::filesystem::current_path(),error))return false;
            } else if (careerSheet) {
                if(!careerPages_.BindMap(resources_.mapFrame,resources_.textures,std::filesystem::current_path(),error))return false;
            } else if (!track_.BindMap(resources_.mapFrame, resources_.textures,
                                std::filesystem::current_path(), error)) return false;
            phase("selected track map read/decode/GPU/geometry");
        }
        if (briefingActive_) {
            if (!cars_.Load(std::filesystem::current_path(), profile_.bytes, error)) return false;
            if (!briefing_.BindPackage(*package_, catalog_, cars_.Rivals(cars_.CareerTier()), resources_.text, raceFilter_, scores_, error)) return false;
        }
        if (optionsActive_ && !options_.BindPackage(*package_, launch_, selectionFlags_, resources_.text, error)) return false;
        if (carSelectActive_) {
            if (!cars_.Load(std::filesystem::current_path(), (selectionFlags_&0x20u)?GarageProfile():profile_.bytes, error)) return false;
            if((selectionFlags_&0x8001u)==1u) {
                const auto* saved=cars_.FindRecord(Word(profile_.bytes.data()+0x4010));
                if(!saved){error="career garage is missing the selected car";return false;}
                launch_.ride=*saved;launch_.playerCarKey=saved->physicsKey;
            }
            unsigned stampKey=0;
            if((selectionFlags_&0x8001u)==1u) {
                std::ifstream stamps(::nfs::platform::BundledAssetPath("manifests/impound-stamps.txt"));
                if(!stamps){error="cannot open impound-stamps.txt";return false;}
                std::filesystem::path archive;
                const unsigned language=language_.key<=13?language_.key:0;
                std::string line;
                while(std::getline(stamps,line)) {
                    std::istringstream row(line);std::string kind,name;row>>kind;
                    if(kind.empty()||kind[0]=='#')continue;
                    if(kind=="archive") {
                        if(!(row>>name)){error="invalid impound stamp archive";return false;}
                        archive=name;
                    } else if(kind=="stamp") {
                        unsigned locale;
                        if(!(row>>locale>>name)){error="invalid impound stamp locale";return false;}
                        if(locale==language)stampKey=NativePackageRegistry::NameHash(name);
                    } else {error="unknown impound stamp manifest entry";return false;}
                }
                if(archive.empty()||!stampKey){error="missing impound stamp binding";return false;}
                // Announce_7AD640 requests one localized resource. A missing
                // CHI image stays missing; it must not select an English stamp.
                if(!resources_.textures.Find(stampKey) &&
                   !resources_.textures.LoadMatching(archive,std::span(&stampKey,1),error))return false;
                if(resources_.textures.Find(stampKey) &&
                   !resources_.textures.EnsureImage(window_.Device(),stampKey,error))return false;
            }
            if (!carSelect_.BindPackage(*package_, cars_, launch_, selectionFlags_, resources_.text, resources_.textures, error,stampKey)) return false;
        }
        if (quickEntry_ && !quickRace_.BindPackage(*package_, false, selectionFlags_, error,
                profile_.bytes.size()>=0x401f?Word(profile_.bytes.data()+0x401b):0u,!profile_.bytes.empty(),settings_.storageReadable)) return false;
        if(profileManager_) {
            // ProfileSelectionScreen::PublishProfileName (5431F9) shows the
            // complete NAME_GROUP only while this session holds an alias.
            if(auto* group=package_->FindHash(NativePackageRegistry::NameHash("NAME_GROUP"))) {
                const auto publish=[&](auto&& self,NativeObject& object)->void {
                    if(profile_.bytes.empty()) object.flags|=1u;
                    else object.flags&=~1u;
                    for(auto index:object.children)self(self,package_->Objects()[index]);
                };
                publish(publish,*group);
            }
        }
        const bool careerName=quickEntry_ && NativeQuickRaceScreen::CareerMode(selectionFlags_) &&
            !NativeQuickRaceScreen::SafeHouseMode(selectionFlags_);
        if((careerName || profileManager_) && !profile_.bytes.empty()) {
            if(careerName)
                if(auto* plate=package_->FindHash(0xc87422f7u))plate->SelectScript(0x001ca7c0u);
            if(auto* label=package_->FindHash(0xeb406fecu)) {
                unsigned short encoded[64]{};resources_.text.Widen(profile_.name.c_str(),encoded);
                label->text.assign(encoded,std::find(std::begin(encoded),std::end(encoded),0));
                label->textHash=0;label->flags=(label->flags&~1u)|0x02400002u;
            }
        }
        if (quickEntry_ && NativeQuickRaceScreen::SafeHouseMode(selectionFlags_)) {
            // CareerMainScreen::BuildMenu (532220) selects PLAYER_MASTER's
            // SHOW script before publishing the totals. The serialized profile
            // stores Profile+0xB4 at 4015.
            auto* master=package_->FindHash(NativePackageRegistry::NameHash("PLAYER_MASTER"));
            if(!master || !master->SelectScript(NativePackageRegistry::NameHash("SHOW"))) {
                error="Safe House is missing the totals SHOW script";
                return false;
            }
            if (profile_.bytes.size() < 0x4019) {
                error = "Safe House cash requires a complete profile";
                return false;
            }
            unsigned bounty,completion;
            if (!ReadNativeCareerBounty(profile_.bytes, bounty, error) ||
                !ReadNativeCareerCompletion(std::filesystem::current_path(),profile_.bytes,completion,error)) return false;
            for (const auto& entry : {std::pair{"CASH_DATA", Word(profile_.bytes.data() + 0x4015)},
                                      std::pair{"BOUNTY_DATA", bounty},std::pair{"CAREER_DATA",completion}}) {
                auto* root = package_->FindHash(NativePackageRegistry::NameHash(entry.first));
                if (!root) {
                    error = "Safe House is missing a totals object";
                    return false;
                }
                const bool percent=std::string_view(entry.first)=="CAREER_DATA";
                const auto value = percent ? std::to_string(entry.second)+
                    (language_.key==7||language_.key==13||language_.key==1||language_.key==2||language_.key==6?" %":"%") :
                    FormatNativeCareerAmount(entry.second);
                const auto publish = [&](auto&& self, NativeObject& object) -> void {
                    if (object.kind == 2) {
                        object.text.assign(value.begin(), value.end());
                        object.textHash = 0;
                        object.flags |= 0x00400002u;
                    } else if (object.kind == 5) {
                        for (const auto index : object.children)
                            if (index < package_->Objects().size()) self(self, package_->Objects()[index]);
                    }
                };
                publish(publish, *root);
            }
        }
        if (boot_ && !storagePackage && !startup_.BindPackage(*package_, error)) return false;
        if (storagePackage && !storage_.BindPackage(*package_, settings_, error,&resources_.text)) return false;
        // CareerSettings::ResumeCareer 57F570 changes the garage to the
        // installed Safe House; CareerMain::ReturnToGarage restores type 1.
        const unsigned garageType=carSelectActive_ && selectionFlags_==0x8001u ? 5u : NativeQuickRaceScreen::SafeHouseMode(selectionFlags_) &&
            (quickEntry_ || trackActive_ || careerPagesActive_ || carSelectActive_ || name=="Showcase.fng") ? 2u : 1u;
        if (background_.GarageType()!=garageType) {
            const NativePlayerCarRide* ride=launch_.ride.modelName.empty()?nullptr:&launch_.ride;
            if(garageType==2){
                if(profile_.bytes.size()<0x4014){error="Safe House vehicle requires a complete career profile";return false;}
                if(!cars_.Load(std::filesystem::current_path(),profile_.bytes,error))
                    return false;
                ride=cars_.FindRecord(Word(profile_.bytes.data()+0x4010));
                if(!ride){error="saved Safe House vehicle is absent from the garage";return false;}
            }
            if (!background_.SetGarageType(garageType,error,selectionFlags_) ||
                (ride && !background_.SelectCar(*ride,error)) ||
                !resources_.Load(background_.PlatformPath(),error) ||
                !resources_.textures.Upload(window_.Device(),error) ||
                !garage_.Initialize(window_,background_,resources_.textures,error,ride)) return false;
            if(ride)previewRecord_=ride->recordKey;
        }
        // The original parts/category owner pushes ShoppingCart over itself
        // (7B7080/1720B124). It preserves the caller's garage camera.
        if (name!="ShoppingCart.fng"&&!background_.SelectScreen(name,error,mainMenu_ || boot_ ? 0u : selectionFlags_))return false;
        if (mainMenu_) {
            // BootFlowManager::ReleaseBootPresentation (before MainMenu)
            // queues GarageMainScreen::QueueReturnEvent, 7A2940.
            if(boot_) background_.Notify(0x18883f75u);
            boot_ = false;
            MainMenuContext context;
            context.networkEnabled = NetworkMenuEnabled();
            context.storageEnabled = settings_.storageReadable;
            context.signedIn = !profile_.bytes.empty();
            context.statisticsAvailable = context.signedIn;
            if (!menu_.BuildOptions(*package_, context, error)) return false;
            if (context.signedIn) {
                if(!menu_.RefreshProfile(std::filesystem::current_path(),profile_.bytes,language_.key,error))return false;
                // RefreshProfile calls FormatPackageText(0xB514E2D8).
                // That object is a group in MainMenu.fng; the original
                // formatter visits its descendant strings (52536C).
                auto* nameRoot = package_->FindHash(0xb514e2d8u);
                if (!nameRoot || (nameRoot->kind != 2 && nameRoot->kind != 5)) {
                    error = "main menu is missing its profile name object";
                    return false;
                }
                unsigned short encoded[0x40]{};
                resources_.text.Widen(profile_.name.c_str(), encoded);
                std::u16string text;
                for (const auto unit : encoded) {
                    if (unit == 0) break;
                    text.push_back(unit);
                }
                bool published = false;
                const auto publishName = [&](auto&& self, NativeObject& object) -> void {
                    if (object.kind == 2) {
                        object.text = text;
                        object.textHash = 0;
                        object.flags |= 0x00400002u;
                        published = true;
                    } else if (object.kind == 5) {
                        for (const auto index : object.children)
                            if (index < package_->Objects().size()) self(self, package_->Objects()[index]);
                    }
                };
                publishName(publishName, *nameRoot);
                if (!published) {
                    error = "main menu profile name group has no string descendants";
                    return false;
                }
            }
            if (!globals_.BindMainMenuButtons(*package_, error)) return false;
        }
        globals_.SetMovieActive(boot_ && startup_.IsMovie());
        if (boot_ && startup_.IsMovie()) {
            std::filesystem::path path;
            std::string base;
            if (!MoviePath(name, language_, path, base, error) || !movie_.Open(path, error)) return false;
            const auto kind = NativePackageRegistry::NameHash(name) == NativePackageRegistry::NameHash("LS_EAlogo.fng")
                ? video::StartupMovieKind::EaLogo
                : (NativePackageRegistry::NameHash(name) == NativePackageRegistry::NameHash("LS_PSA.fng")
                    ? video::StartupMovieKind::PublicServiceAnnouncement : video::StartupMovieKind::Attract);
            const auto metadata = video::MetadataForStartupMovie(kind);
            movieSkippable_ = metadata.skippable;
            startup_.SetMovieSkippable(movieSkippable_);
            if (metadata.subtitles && language_.key != 0)
                captions_.Open(std::filesystem::path("SUBTITLES") / base, *package_);
        }
        phase("screen/garage state");
        if(!raceSession_)PrepareFrontendMusicOwner();
        LogInfo("Frontend activated %.*s (%u objects)", static_cast<int>(name.size()), name.data(), static_cast<unsigned>(package_->Objects().size()));
        // The selected FNG's entry timeline emits the initialized event.
        // Publishing a package does not synthesize screen/movie completion.
        if (careerPagesActive_ && careerPages_.RivalBio())
            events_.Dispatch(*package_,{careerPages_.BrowsingBio()?0xaf922178u:0x0b21a45fu});
        if(careerPagesActive_ && package_->Hash()==NativePackageRegistry::NameHash("SafeHouseReputationOverview.fng")){
            // RapSheetMain::RefreshChallenge, 52EE50.
            events_.Dispatch(*package_,{careerPages_.ChallengeStateEvent()});
        }
        if(careerPagesActive_&&careerPages_.RivalChallenge()) {

            events_.Dispatch(*package_,{0xaf922178u});
            for(const auto message:careerPages_.ChallengeRowEvents())events_.Dispatch(*package_,{message});
            if(!rivalRewards_.empty())events_.Dispatch(*package_,{0x34297cb0u});
        }
        if (careerPagesActive_) {
            // RapSheetRivalStreamer::CompleteTextures (51F520) starts each
            // layer's FNG animation when its texture becomes resident.
            constexpr std::pair<unsigned, unsigned> readyMessages[]{
                {0xc1f62308u, 0xc0942e85u},
                {0xf5a2a087u, 0x8c9d4547u},
                {0x2cbe1dd0u, 0xd22b95d0u},
            };
            for (const auto& [widget, message] : readyMessages) {
                const auto* object = package_->FindHash(widget);
                if (object && resources_.textures.Find(object->resourceHash))
                    events_.Dispatch(*package_, {message});
            }
        }
        DrainOwnerMessages();
        if (storageScreen || rapSheetActive_ || (quickEntry_ && NativeQuickRaceScreen::CareerMode(selectionFlags_))) {
            // PackageWasLoaded (525520) advances the loaded FE package
            // with zero elapsed time. Dispatch its INITIAL events before the
            // first presentation, so the loaded screen cannot flash its template
            // before the entry timeline hides the panel.
            events_.Advance(*package_, 0);
            DrainNotifications();
        }
        return true;
    }

    // Reverse destruction releases movie/texture GPU handles before Window.
    platform::frontend::Window window_;
    Resources resources_;
    NativeFrontendBackground background_;
    NativeGarageRenderer garage_;
    render::NativePcVisualTreatment treatment_;
    render::NativeXboxVisualTreatment xboxTreatment_;
    NativeGlobalLayers globals_;
    audio::NativeMenuMusic music_;
    audio::NativeFrontendSound frontendSounds_;
    audio::NativePoliceDispatch dispatchSpeech_;
    video::NativeMoviePlayer movie_;
    NativeMovieCaptions captions_;
    FrontendFrame frame_;
    FrontendFrame backgroundFrame_;
    FrontendFrame traxFrame_;
    FrontendFrame quitFrame_;
    FrontendFrame tipsFrame_;
    FrontendFrame garageFadeFrame_;
    FrontendEvents events_;
    FrontendEvents backgroundEvents_;
    NativeStartupFlow startup_;
    NativeStartupSettings settings_;
    NativeStorageFlow storage_;
    NativeProfileImage profile_;
    MainMenuScreen menu_;
    MainMenuScreen profileMenu_;
    NativeSettingsScreen settingsScreen_;
    NativeMyCarsScreen myCars_;
    NativeChallengeSeriesScreen challenge_;
    std::optional<NativePlayerCarRide> challengeReturnRide_;
    bool challengeActive_=false;
    NativeQuickRaceScreen quickRace_;
    NativeCareerPages careerPages_;
    NativeRapSheet rapSheet_;
    bool rapSheetActive_=false;
    NativeQuickRaceTrackScreen track_;
    NativeQuickRaceBriefing briefing_;
    NativeQuickRaceOptionsScreen options_;
    NativeCarSelectScreen carSelect_;
    NativePlayerCarCatalog cars_;
    race::native::NativeQuickRaceCatalog catalog_;
    race::native::NativeQuickRaceFilter raceFilter_;
    race::native::NativeRaceLaunch launch_;
    std::vector<race::native::NativeRaceScore> scores_;
    bool trackActive_ = false, briefingActive_ = false;
    bool trackMapsLoaded_ = false;
    bool raceResourcesLoaded_ = false;
    std::size_t beforeTrackMaps_ = 0;
    bool optionsActive_ = false, carSelectActive_ = false;
    bool quickEntry_ = false;
    bool careerPagesActive_=false,rivalsLoaded_=false;
    bool profileManager_ = false, returnToMain_ = false;
    std::size_t profileSelected_=0;
    bool creatingCareer_=false;
    bool settingsActive_ = false;
    MainMenuScreen customizeMenu_;
    bool customizeActive_=false,paintActive_=false,paintCartActive_=false,applyPaint_=false;
    bool videoOptionsPrompt_=false;
    bool resetRaceOptions_=false;
    bool maxPerformanceRequested_=false;
    NativeMenuParts parts_;
    NativeMenuGaugeColours gaugeColours_;
    NativePlayerCar gaugeColourCar_;
    bool gaugeColoursActive_=false;
    bool partsActive_=false;
    unsigned partsCategory_=0;
    NativeMenuNumbers numbers_;
    NativeMenuDecals decals_;
    bool numbersActive_=false,decalsActive_=false;
    unsigned decalRegion_=0x501u,decalLocation_=0x501u;
    NativeMenuPaint paint_;
    unsigned customizeModel_=0,customizeCategory_=0,customizeRecordKey_=0xffffffffu;
    std::vector<std::uint8_t> guestGarage_;
    std::vector<std::uint8_t>& GarageProfile(){return profile_.bytes.empty()?guestGarage_:profile_.bytes;}
    unsigned controlPrompt_=0;
    bool discardPlaylist_=false;
    bool myCarsActive_ = false,customCarsChanged_=false,saveCustomCars_=false;
    std::string showcaseCaller_="MyCarsManager.fng";
    std::optional<unsigned> showcaseChoice_;
    std::optional<unsigned> deleteCustomKey_;
    std::string_view garageReturn_;
    std::uint32_t selectionFlags_ = 0;
    NativeQuitDialog quit_;
    NativeQuitDialog careerDialog_;
    NativePostPursuitScreen arrest_;
    std::string outroMovie_;
    std::chrono::steady_clock::time_point outroStarted_;
    bool firstSafehouseMovie_=false;
    NativeCareerEntry startAfterTutorial_=NativeCareerEntry::None;
    std::optional<NativePackage> careerFade_;
    std::optional<NativePackage> garageFade_;
    std::string garageDestination_;
    unsigned garageDestinationFlags_=0;
    NativePackage outroPackage_;
    FrontendEvents outroEvents_;
    bool challengeTutorial_=false;
    NativeCareerEntry careerPending_=NativeCareerEntry::None;
    std::optional<unsigned> impoundRecord_;
    std::string quitError_;
    std::uint32_t hoveredButton_ = 0;
    std::uint32_t previewRecord_ = 0;
    NativeLanguageSelection language_;
    std::filesystem::path executableDirectory_;
    NativePackage* package_ = nullptr;
    NativePackage screenInstance_;
    std::unique_ptr<race::native::NativeRaceSession> raceSession_;
    std::unique_ptr<nis::NativeActivitySceneRenderer> introScene_;
    race::native::NativeQuickRaceEvent introActivity_;
    std::uint32_t initialCarChecksum_ = 0;
    bool boot_ = true, mainMenu_ = false, movieSkippable_ = false, scanRequested_ = false;
};
} // namespace

int RunFrontend() { return Session().Run(); }

} // namespace nfs::frontend::native
