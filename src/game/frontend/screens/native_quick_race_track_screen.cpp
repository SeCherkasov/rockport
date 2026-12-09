#include "game/frontend/screens/native_quick_race_track_screen.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/memory/formatting/game_format.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <utility>

namespace nfs::frontend::native {
namespace {
constexpr std::array<std::uint32_t, 6> kModeNames{
    0xb94fd70eu, 0x034fa2c1u, 0x6f547e4cu, 0x4930f5fcu, 0xa15e4505u, 0xee1edc76u};
constexpr std::array<std::uint32_t, 6> kModeIcons{
    0x2521e5ebu, 0xe9638d3eu, 0xaaab31e9u, 0x3a015595u, 0x1a091045u, 0x66c9a7b6u};
constexpr std::array<std::uint32_t, 6> kTitles{
    0xc2d85652u, 0x3de80a85u, 0x136c5c90u, 0xd6d65640u, 0xe3afadc9u, 0x3070453au};
constexpr std::array<std::uint32_t, 4> kRegions{
    0xa6850651u, 0xa5c20e7du, 0x8663faefu, 0x632dd19bu};

template<class Apply>
void VisitText(NativePackage& package, NativeObject& object, const Apply& apply) {
    if (object.kind == 2) apply(object);
    else if (object.kind == 5)
        for (const auto index : object.children)
            if (index < package.Objects().size()) VisitText(package, package.Objects()[index], apply);
}
void SetHash(NativePackage& package, std::uint32_t objectHash, std::uint32_t textHash) {
    for (auto& root : package.Objects()) if (root.hash == objectHash)
        VisitText(package, root, [=](NativeObject& object) {
            object.text.clear(); object.textHash = textHash; object.flags &= ~2u;
        });
}
void SetText(NativePackage& package, std::uint32_t objectHash, std::string_view value,
             const NativeTextResources& resources) {
    const std::string input(value);
    std::vector<unsigned short> encoded(input.size() + 1);
    resources.Widen(input.c_str(), encoded);
    std::u16string wide;
    for (auto unit : encoded) { if (unit == 0) break; wide.push_back(unit); }
    for (auto& root : package.Objects()) if (root.hash == objectHash)
        VisitText(package, root, [&](NativeObject& object) {
            object.text = wide; object.textHash = 0xffffffffu;
            object.flags = (object.flags & ~2u) | 0x00400000u;
        });
}
void SetVisible(NativePackage& package, NativeObject& object, bool visible) {
    object.flags |= 0x02400000u;
    if (visible) object.flags &= ~1u; else object.flags |= 1u;
    if (object.kind == 5)
        for (const auto index : object.children)
            if (index < package.Objects().size()) SetVisible(package, package.Objects()[index], visible);
}
void SetVisible(NativePackage& package, std::uint32_t hash, bool visible) {
    for (auto& object : package.Objects()) if (object.hash == hash)
        SetVisible(package, object, visible);
}
std::string Format(const char* format, std::span<const memory::GameFormatArgument> values) {
    char buffer[256]{};
    memory::GameFormatArguments arguments(values.data());
    memory::GameFormatSink sink{buffer, sizeof buffer - 1, 0, {}, 0};
    memory::FormatGameText(sink, format, arguments,
        memory::GameFormattingEnvironment([](const void* pointer) { return pointer != nullptr; }));
    return buffer;
}
}

bool NativeQuickRaceTrackScreen::BindPackage(NativePackage& package,
        const race::native::NativeQuickRaceCatalog& catalog,
        race::native::NativeQuickRaceFilter filter,
        std::span<const race::native::NativeRaceScore> scores,
        race::native::NativeRaceLaunch& launch, std::uint32_t selectionFlags,
        const NativeTextResources& text, bool metric, std::string& error) {
    if (package.Hash() != NativePackageRegistry::NameHash("Track_Select.fng") ||
        filter.type < 0 || filter.type >= 6 || filter.region < 0 || filter.region >= 4) {
        error = "invalid Quick Race track-selection package or filter";
        return false;
    }
    // These fields are the real track/region control roots queried by 7BF510.
    if (!package.FindHash(0x82cf6fadu) || !package.FindHash(0x2c077a9cu)) {
        error = "Track_Select.fng is missing its track/region controls";
        return false;
    }
    package_ = &package; catalog_ = &catalog; text_ = &text; launch_ = &launch;
    career_=false;
    timeCaption_=0;
    if(auto* caption=package.FindHash(0x28462c64u))
        VisitText(package,*caption,[&](const NativeObject& object){if(!timeCaption_)timeCaption_=object.textHash;});
    filter_ = filter; scores_.assign(scores.begin(), scores.end());
    selectionFlags_ = selectionFlags; metric_ = metric;
    accepting_ = false; transition_ = {}; events_.clear();
    mapReady_ = false; mapError_.clear();
    Rebuild();
    Publish();
    error.clear();
    return true;
}
bool NativeQuickRaceTrackScreen::BindCareerPackage(NativePackage& package,
        const race::native::NativeQuickRaceCatalog& catalog,unsigned tier,
        std::span<const race::native::NativeRaceScore> scores,
        race::native::NativeRaceLaunch& launch,std::uint32_t selectionFlags,
        const NativeTextResources& text,bool metric,std::string& error) {
    race::native::NativeQuickRaceFilter filter;
    filter.region=3;
    if(!BindPackage(package,catalog,filter,scores,launch,selectionFlags,text,metric,error))return false;
    career_=true;careerTier_=tier;
    Rebuild();Publish();
    // A career list spans race modes; its availability comes from the
    // blacklist bin, independently of the Quick Race region selector.
    SetVisible(package,0x2c077a9cu,false);
    SetVisible(package,0x78008599u,false);
    SetVisible(package,0x4510987fu,false);
    return true;
}

bool NativeQuickRaceTrackScreen::BindMap(const NativeTrackMapFrame& frame,
        render::TextureArchive& textures, const std::filesystem::path& root,
        std::string& error) {
    if (!package_ || !map_.Bind(*package_, frame, textures, root, error) ||
        !map_.Select(SelectedEvent(), error)) return false;
    mapReady_ = true;
    return true;
}

const race::native::NativeQuickRaceEvent* NativeQuickRaceTrackScreen::SelectedEvent() const {
    return selected_ < tracks_.size() ? &tracks_[selected_] : nullptr;
}

void NativeQuickRaceTrackScreen::Rebuild() {
    tracks_ = career_?catalog_->SelectCareer(careerTier_,scores_):catalog_->Select(filter_, scores_);
    selected_ = 0;
    // 7BA5C0 restores the event recorded by the per-mode frontend settings.
    for (std::size_t i = 0; i < tracks_.size(); ++i)
        if (tracks_[i].eventHash == launch_->event.eventHash) { selected_ = i; break; }
}

void NativeQuickRaceTrackScreen::Step(int direction) {
    if (tracks_.empty()) return;
    if (direction < 0) selected_ = selected_ == 0 ? tracks_.size() - 1 : selected_ - 1;
    else selected_ = (selected_ + 1) % tracks_.size();
    Publish();
}

void NativeQuickRaceTrackScreen::Publish() {
    auto& package = *package_;
    const auto* selected = SelectedEvent();
    const auto type = static_cast<std::size_t>(career_ && selected?selected->type:filter_.type);
    SetHash(package, 0xb71b576du, career_?0x9ba78ba2u:kTitles[type]);
    SetHash(package, 0xb5154998u, kModeNames[type]);
    SetHash(package, 0x78008599u, kRegions[filter_.region]);
    SetHash(package, 0x4510987fu, kRegions[filter_.region]);
    SetText(package, 0x6f25a248u, tracks_.empty() ? "0" : std::to_string(selected_ + 1), *text_);
    SetText(package, 0xb2037bdcu, std::to_string(tracks_.size()), *text_);
    if (mapReady_) map_.Select(selected, mapError_);
    // PublishRival (7AB010) calls MarkSubtree to HIDE these groups.
    SetVisible(package, 0x6b67d70bu, !selected || selected->locked);
    SetVisible(package, 0x73dcb662u, selected && !selected->locked);
    SetVisible(package, 0xbbf970cdu, selected == nullptr);
    if (!selected) {
        SetText(package, 0x5e7b09c9u, "---", *text_);
        SetText(package, 0x0dfb7a2eu, "---", *text_);
        SetHash(package, 0xb5154999u, 0x472aa00au);
        SetHash(package, 0xb515499cu, 0x472aa00au);
        SetHash(package, 0x68215623u, 0xf9c0519au);
        return;
    }
    // EventTextKey_56E560 joins TRACKNAME_ and EventID, replacing dots.
    std::string name = "TRACKNAME_" + selected->eventId;
    std::replace(name.begin(), name.end(), '.', '_');
    const auto nameHash = NativePackageRegistry::NameHash(name);
    if (text_->LookupExact(nameHash)) {
        SetHash(package, 0x5e7b09c9u, nameHash);
        SetHash(package, 0x0dfb7a2eu, nameHash);
    } else {
        SetText(package, 0x5e7b09c9u, selected->eventId, *text_);
        SetText(package, 0x0dfb7a2eu, selected->eventId, *text_);
    }
    const auto unitHash = metric_ ? 0x8569a26au : 0x867dcfd9u;
    const char* unit = text_->Lookup(unitHash);
    // 7AB171's original displayed distance unit conversion.
    const double distance = static_cast<double>(selected->lengthMeters) /
                            (metric_ ? 1000.0 : 1609.3399658203125);
    const memory::GameFormatArgument distanceArgs[]{memory::GameFormatArgument::Number(distance),
                                                   memory::GameFormatArgument::Pointer(unit)};
    SetText(package, 0xb5154999u, Format("%$0.1f %s", distanceArgs), *text_);
    if (auto* icon = package.FindHash(0x08007b4cu)) icon->resourceHash = kModeIcons[type];
    if (type <= 4) {
        int ticks = math::WithPrecision([&]<class Real>() {
            const auto product = math::RoundCalculation<Real>(math::Calculation(selected->scoreValue) * 4000.0f);
            return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(product + 0.5f));
        });
        char elapsed[48];
        ::nfs::frontend::FormatElapsedTimeText(ticks, elapsed, 0);
        SetText(package, 0xb515499cu, elapsed, *text_);
        if(type==1 || type==3)SetHash(package,0x28462c64u,0xc5b5a177u);
        else if(timeCaption_)SetHash(package,0x28462c64u,timeCaption_);
    } else {
        float speed = selected->scoreValue;
        if (!metric_) speed = math::WithPrecision([&]<class Real>() {
            const auto meters = math::RoundCalculation<Real>(math::Calculation(speed) * 0.27778f);
            return math::StoreCalculation32(math::RoundCalculation<Real>(meters * 2.23699f));
        });
        const char* speedUnit = text_->Lookup(metric_ ? 0x8569a25fu : 0x8569ab44u);
        const memory::GameFormatArgument speedArgs[]{memory::GameFormatArgument::Number(speed),
                                                    memory::GameFormatArgument::Pointer(speedUnit)};
        SetHash(package, 0x28462c64u, 0x0512e823u);
        SetText(package, 0xb515499cu, Format("%$0.0f %s", speedArgs), *text_);
    }
    if (selected->locked) {
        char key[48];
        std::snprintf(key, sizeof key, "blacklist_rival_%02d_aka", selected->group);
        const char* rival = text_->Lookup(NativePackageRegistry::NameHash(key));
        const char* format = text_->Lookup(0xbd563be5u);
        if (format && rival) {
            const memory::GameFormatArgument lockedArgs[]{memory::GameFormatArgument::Pointer(rival),
                memory::GameFormatArgument::Word(static_cast<unsigned>(selected->group))};
            SetText(package, 0x68215623u, Format(format, lockedArgs), *text_);
        }
    }
}

bool NativeQuickRaceTrackScreen::HandleMessage(MainMenuEvent event) {
    if (!package_) return false;
    if (accepting_) {
        if (event.message != 0xe1fde1d1u) return false;
        accepting_ = false;
        transition_ = career_?NativeQuickRaceTransition{"",selectionFlags_,1,-1,NativeCareerEntry::Race}:
            NativeQuickRaceTransition{"Track_Options.fng", selectionFlags_, 1, filter_.type};
        return true;
    }
    switch (event.message) {
    case 0x406415e3u: {
        const auto* selected = SelectedEvent();
        if (!selected || selected->locked) return false;
        launch_->event = *selected;
        accepting_ = true;
        events_.push_back({0x2e76edfbu});
        return true;
    }
    case 0x911ab364u:
        launch_->event = {};
        transition_ = {"MainMenu_Sub.fng", selectionFlags_, 1, career_?-1:filter_.type};
        return true;
    case 0x9120409eu: Step(-1); return true;
    case 0xb5971bf1u: Step(1); return true;
    case 0x5073ef13u:
    case 0xd9feec59u:
        if(career_)return false;
        filter_.region = (filter_.region + (event.message == 0x5073ef13u ? 3 : 1)) % 4;
        Rebuild(); Publish(); return true;
    default: return false;
    }
}

NativeQuickRaceTransition NativeQuickRaceTrackScreen::TakeTransition() {
    return std::exchange(transition_, {});
}

} // namespace nfs::frontend::native
